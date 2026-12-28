// Not to be compiled with -ffast-math: Raised() needs its sums as they are.

#include "Magnet.h"

namespace tape {

// Between H and M in the tape.
static const double kAlpha = 1.6e-3;
// Of the rule that makes a rate of change from two samples.
static const double kLean = 0.75;
// The networks learned at this rate, and with changes made smaller by this.
static const double kLearnedRate = 96000;
static const double kLearnedScale = 1 / 6e4;

// e^x - 1, for x from 0 to 80. Exact for small x too.
static inline Pair
Raised(Pair x)
{
	const double kRound = 6755399441055744.0;	// 1.5 * 2^52
	const Pair shifted = x * M_LOG2E + kRound;
	const Pair whole = shifted - kRound;
	const Pair r = (x - whole * 0.693147180369123816490)
		- whole * 1.90821492927058770002e-10;
	// The series to r^13 / 13!, in an order that keeps the processor busy.
	const Pair r2 = r * r;
	const Pair r4 = r2 * r2;
	const Pair a = (r * (1.0 / 6) + 0.5) + r2 * (r * (1.0 / 120) + 1.0 / 24);
	const Pair b = (r * (1.0 / 5040) + 1.0 / 720)
		+ r2 * (r * (1.0 / 362880) + 1.0 / 40320);
	const Pair c = (r * (1.0 / 39916800) + 1.0 / 3628800)
		+ r2 * (r * (1.0 / 6227020800) + 1.0 / 479001600);
	const Pair sum = r + r2 * (a + r4 * (b + r4 * c));
	const Pair two = (Pair)(((PairMask)shifted + 1023) << 52);
	return two * sum + (two - 1);
}

static inline Pair
Tanh(Pair x)
{
	const Pair size = Magnitude(x);
	const Pair up = Raised(2 * (size < 20 ? size : Both(20)));
	const Pair y = up / (up + 2);
	return x < 0 ? -y : y;
}

void
Magnet::SetRate(double rate)
{
	fT = 1 / rate;
}

void
Magnet::Set(double drive, double width, double saturation, bool v1)
{
	fMs = 0.5 + 1.5 * (1 - saturation);
	fC = std::sqrt(std::max(0.0, 1 - width)) - 0.01;
	fK = 0.47875;
	fA = fMs / (0.01 + 6 * drive);
	fMost = 20;
	if (v1) {
		fMs *= 50000;
		fC = 0.17;
		fK = 27e3;
		fA = fMs / (0.01 + 40 * drive);
		fMost = 100000;
	}
	const int row = (int)((float)width * (kNetworkWidths - 1));
	const int column = (int)((float)saturation * (kNetworkSaturations - 1));
	fNetwork = &kNetworks[std::clamp(row, 0, kNetworkWidths - 1)]
		[std::clamp(column, 0, kNetworkSaturations - 1)];
}

// dM/dt
inline Pair
Magnet::Change(Pair m, Pair h, Pair hd)
{
	fQ = (h + m * kAlpha) * (1 / fA);
	const Pair size = Magnitude(fQ);
	fSmall = size < 0.001;
	fOverQ = 1 / fQ;
	const Pair up = Raised(2 * (size < 40 ? size : Both(40)));
	fCoth = (up + 2) / up;
	fCoth = fQ < 0 ? -fCoth : fCoth;

	// The curve of Langevin and its slope.
	const Pair curve = fSmall ? fQ / 3 : fCoth - fOverQ;
	fSlope = fSmall ? Both(1.0 / 3) : fOverQ * fOverQ - fCoth * fCoth + 1;

	fLack = curve * fMs - m;
	const PairMask rising = hd >= 0;
	const PairMask follows = (rising & (fLack > 0)) | (~rising & (fLack < 0));
	fActive = follows ? Both(1 - fC) : Both(0);
	const double pin = (1 - fC) * fK;
	fOverF1 = 1 / ((rising ? Both(pin) : Both(-pin)) - kAlpha * fLack);
	const double steep = fC * fMs / fA;
	fOverF3 = 1 / (1 - fSlope * (kAlpha * steep));
	return hd * (fActive * fLack * fOverF1 + fSlope * steep) * fOverF3;
}

// How dM/dt goes with M, right after Change().
inline Pair
Magnet::ChangeOfChange(Pair hd, Pair change) const
{
	const Pair bend = fSmall ? fQ * (-2.0 / 15)
		: 2 * fCoth * (fCoth * fCoth - 1) - 2 * fOverQ * fOverQ * fOverQ;
	const double steep = fMs / fA;
	const Pair lack = fSlope * (kAlpha * steep) - 1;
	const Pair f1 = fActive * (lack * fOverF1
		+ fLack * kAlpha * lack * fOverF1 * fOverF1);
	const Pair f2 = bend * (kAlpha * fC * steep / fA);
	const Pair f3 = f2 * -kAlpha;
	return (hd * (f1 + f2) - change * f3) * fOverF3;
}

inline Pair
Magnet::Learned(Pair h, Pair hd) const
{
	const double scale = 0.7071 / fA;
	const Pair in[5] = { h * scale, hd * (kLearnedScale * scale), fH * scale,
		fHd * (kLearnedScale * scale), fM };
	const Network& net = *fNetwork;
	Pair first[4];
	for (int i = 0; i < 4; i++) {
		first[i] = Both(net.inBias[i]);
		for (int k = 0; k < 5; k++)
			first[i] += in[k] * net.in[k][i];
		first[i] = Tanh(first[i]);
	}
	Pair sum = Both(net.outBias);
	for (int i = 0; i < 4; i++) {
		Pair second = Both(net.betweenBias[i]);
		for (int k = 0; k < 4; k++)
			second += first[k] * net.between[k][i];
		sum += Tanh(second) * net.out[i];
	}
	return fM + sum * (kLearnedRate * fT);
}

template <int mode>
Pair
Magnet::Next(Pair h)
{
	Pair hd = (h - fH) * ((1 + kLean) / fT) - kLean * fHd;
	Pair m;
	if constexpr (mode == kSTN) {
		m = Learned(h, hd);
	} else if constexpr (mode == kNR4 || mode == kNR8) {
		const double step = fT / 1.9;
		const Pair before = Change(fM, fH, fHd);
		m = fM;
		for (int i = 0; i < (mode == kNR4 ? 4 : 8); i++) {
			const Pair change = Change(m, h, hd);
			m -= (m - fM - step * (change + before))
				/ (1 - step * ChangeOfChange(hd, change));
		}
	} else {
		const Pair halfH = (h + fH) * 0.5;
		const Pair halfHd = (hd + fHd) * 0.5;
		const Pair k1 = Change(fM, fH, fHd) * fT;
		const Pair k2 = Change(fM + k1 * 0.5, halfH, halfHd) * fT;
		if constexpr (mode == kRK2) {
			m = fM + k2;
		} else {
			const Pair k3 = Change(fM + k2 * 0.5, halfH, halfHd) * fT;
			const Pair k4 = Change(fM + k3, h, hd) * fT;
			m = fM + (k1 + 2 * k2 + 2 * k3 + k4) / 6;
		}
	}

	// It can lose its way with much drive. This also is false for what is not a
	// number.
	const PairMask good = (m <= fMost) & (m >= -fMost);
	m = good ? m : Both(0);
	hd = good ? hd : Both(0);
	fM = m;
	fH = h;
	fHd = hd;
	return m;
}

template Pair Magnet::Next<kRK2>(Pair);
template Pair Magnet::Next<kRK4>(Pair);
template Pair Magnet::Next<kNR4>(Pair);
template Pair Magnet::Next<kNR8>(Pair);
template Pair Magnet::Next<kSTN>(Pair);

}	// namespace tape
