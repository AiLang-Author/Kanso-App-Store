#include "Parts.h"

namespace tape {

// width: of the step, as a part of the double rate. rejection: in dB.
void
Doubler::Chain::Design(double width, double rejection)
{
	const double k = std::pow(std::tan((1 - 2 * width) * M_PI / 4), 2);
	const double root = std::pow(1 - k * k, 0.25);
	const double e = 0.5 * (1 - root) / (1 + root);
	const double e4 = e * e * e * e;
	const double q = e * (1 + e4 * (2 + e4 * (15 + 150 * e4)));
	const double power = std::pow(10.0, -rejection / 10);
	const double ratio = power / (1 - power);
	int order = (int)std::ceil(std::log(ratio * ratio / 16) / std::log(q));
	order = std::max(order | 1, 3);

	count = std::min((order - 1) / 2, (int)kMost);
	latency = 0.5;
	for (int i = 0; i < count; i++) {
		const double angle = (i + 1) * M_PI / order;
		double over = 0;
		double under = 0.5;
		for (int m = 0; m < 8; m++) {
			const double sign = (m & 1) != 0 ? -1 : 1;
			over += sign * std::pow(q, m * (m + 1)) * std::sin((2 * m + 1) * angle);
			if (m > 0)
				under += sign * std::pow(q, m * m) * std::cos(2 * m * angle);
		}
		double w = std::pow(q, 0.25) * over / under;
		w *= w;
		const double r = std::sqrt((1 - w * k) * (1 - w / k)) / (1 + w);
		pole[i] = (1 - r) / (1 + r);
		latency += (1 - pole[i]) / (1 + pole[i]);
	}
}

// The uneven taps to one side of the middle, before scaling.
static std::vector<double>
HalfBandTaps(int n, double kp)
{
	const double k2 = kp * kp;
	std::vector<double> alpha(n + 1);
	alpha[n] = 1 / std::pow(1 - k2, n);
	if (n > 0)
		alpha[n - 1] = -(2 * n * k2 + 1) * alpha[n];
	if (n > 1)
		alpha[n - 2] = -(4 * n + 1 + (n - 1) * (2 * n - 1) * k2) / (2.0 * n)
				* alpha[n - 1]
			- (2 * n + 1) * ((n + 1) * k2 + 1) / (2.0 * n) * alpha[n];
	for (int k = n; k >= 3; k--) {
		const double c1 = 3 * (n * (n + 2) - k * (k - 2)) + 2 * k - 3
			+ 2 * (k - 2) * (2 * k - 3) * k2;
		const double c2 = 3 * (n * (n + 2) - (k - 1) * (k + 1)) + 2 * (2 * k - 1)
			+ 2 * k * (2 * k - 1) * k2;
		const double c3 = n * (n + 2) - (k - 1) * (k + 1);
		const double c4 = n * (n + 2) - (k - 3) * (k - 1);
		alpha[k - 3] = -(c1 * alpha[k - 2] + c2 * alpha[k - 1] + c3 * alpha[k]) / c4;
	}
	for (int k = 0; k <= n; k++)
		alpha[k] *= 0.5 / (2 * k + 1);
	return alpha;
}

void
Doubler::Taps::Design(double width, double rejection)
{
	const double edge = (0.5 - width) * M_PI;
	const int n = (int)std::lround(std::ceil((-rejection - 18.18840664 * edge
		+ 33.64775300) / (18.54155181 * edge - 29.13196871)));
	const double kp = (n * edge - 1.57111377 * n + 0.00665857)
		/ (-1.01927560 * n + 0.37221484);
	const double a = (0.01525753 * n + 0.03682344 + 9.24760314 / n) * kp
		+ 1.01701407 + 0.73512298 / n;
	const double b = (0.00233667 * n - 1.35418408 + 5.75145813 / n) * kp
		+ 1.02999650 - 0.72759508 / n;
	std::vector<double> side = HalfBandTaps(n, kp);
	const std::vector<double> less = HalfBandTaps(n - 1, kp);
	for (int k = 0; k <= n; k++)
		side[k] = a * side[k] + (k < n ? b * less[k] : 0);

	// What it lets through at a pitch, without the middle tap.
	auto level = [&](double angle) {
		double sum = 0;
		for (int k = 0; k <= n; k++)
			sum += 2 * side[k] * std::cos((2 * k + 1) * angle);
		return std::fabs(sum);
	};
	double scale = 2 * level(M_PI);
	if (n % 2 != 0) {
		const double w = std::sqrt(kp * kp + (1 - kp * kp)
			* std::pow(std::cos(M_PI / (2.0 * n + 1)), 2));
		if (w <= 1)
			scale = -2 * level(std::acos(-w));
	}

	size = 2 * n + 2;
	tap.resize(size / 2);
	for (int k = 0; k <= n; k++)
		tap[n - k] = side[k] / scale;
	past.assign(size * 2, Pair());
	at = 0;
	latency = 2 * n + 1;
}

void
Doubler::Init(int stage, bool linear)
{
	const double up = stage == 0 ? 0.05 : 0.10;
	const double down = stage == 0 ? 0.06 : 0.12;
	fLinear = linear;
	if (linear) {
		fTapsUp.Design(up, 90 - 10 * stage);
		fTapsDown.Design(down, 75 - 10 * stage);
		fOdd.assign(fTapsDown.size / 2, Pair());
		fLatency = fTapsUp.latency + fTapsDown.latency;
	} else {
		fChainUp.Design(up, 90 - 10 * stage);
		fChainDown.Design(down, 75 - 10 * stage);
		fLatency = fChainUp.latency + fChainDown.latency;
	}
	Reset();
}

void
Doubler::Reset()
{
	fChainUp.Reset();
	fChainDown.Reset();
	fLate = Pair();
	fTapsUp.Reset();
	fTapsDown.Reset();
	std::fill(fOdd.begin(), fOdd.end(), Pair());
	fOddAt = 0;
}

void
Doubler::Up(const Pair* in, Pair* out, int count)
{
	for (int i = 0; i < count; i++) {
		if (fLinear) {
			fTapsUp.Put(in[i]);
			out[2 * i] = 2 * fTapsUp.Sum();
			out[2 * i + 1] = fTapsUp.Middle();
		} else {
			out[2 * i] = fChainUp.Next(0, in[i]);
			out[2 * i + 1] = fChainUp.Next(1, in[i]);
		}
	}
}

void
Doubler::Down(const Pair* in, Pair* out, int count)
{
	for (int i = 0; i < count; i++) {
		if (fLinear) {
			fTapsDown.Put(in[2 * i]);
			out[i] = fTapsDown.Sum() + 0.5 * fOdd[fOddAt];
			fOdd[fOddAt] = in[2 * i + 1];
			fOddAt = fOddAt + 1 == (int)fOdd.size() ? 0 : fOddAt + 1;
		} else {
			out[i] = 0.5 * (fChainDown.Next(0, in[2 * i]) + fLate);
			fLate = fChainDown.Next(1, in[2 * i + 1]);
		}
	}
}

}	// namespace tape
