// The parts the stages of the tape are made of. Both channels go through together,
// as the two halves of a Pair.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tape {

typedef double Pair __attribute__((vector_size(16)));
typedef long long PairMask __attribute__((vector_size(16)));

static inline Pair Both(double x) { return Pair { x, x }; }

static inline Pair
Magnitude(Pair x)
{
	return (Pair)((PairMask)x & PairMask { INT64_MAX, INT64_MAX });
}

// Goes to its goal in a straight line, in a fixed number of samples.
template <typename T>
class Line {
public:
	void SetLength(int length) { fLength = std::max(1, length); }
	void Jump(T value) { fNow = fGoal = value; fLeft = 0; }

	void Aim(T goal)
	{
		if (Same(goal, fGoal))
			return;
		fGoal = goal;
		fLeft = fLength;
		fStep = (fGoal - fNow) / (T)(T() + fLength);
	}

	T Next()
	{
		if (fLeft == 0)
			return fGoal;
		fNow = --fLeft == 0 ? fGoal : fNow + fStep;
		return fNow;
	}

	bool Moving() const { return fLeft > 0; }
	T Now() const { return fNow; }
	T Goal() const { return fGoal; }

private:
	static bool Same(double a, double b) { return a == b; }
	static bool Same(Pair a, Pair b) { return a[0] == b[0] && a[1] == b[1]; }

	T	fNow = T();
	T	fGoal = T();
	T	fStep = T();
	int	fLeft = 0;
	int	fLength = 1;
};

// The same in equal ratios, for frequencies and gains. Never for 0.
class Curve {
public:
	void SetLength(int length) { fLength = std::max(1, length); }
	void Jump(double value) { fNow = fGoal = value; fLeft = 0; }

	void Aim(double goal)
	{
		if (goal == fGoal)
			return;
		fGoal = goal;
		fLeft = fLength;
		fStep = std::exp(std::log(fGoal / fNow) / fLength);
	}

	double Next()
	{
		if (fLeft == 0)
			return fGoal;
		fNow = --fLeft == 0 ? fGoal : fNow * fStep;
		return fNow;
	}

	bool Moving() const { return fLeft > 0; }
	double Now() const { return fNow; }
	double Goal() const { return fGoal; }

private:
	double	fNow = 1;
	double	fGoal = 1;
	double	fStep = 1;
	int		fLeft = 0;
	int		fLength = 1;
};

// A filter of first order.
class OnePole {
public:
	void Reset() { fZ = Pair(); }
	void Set(Pair b0, Pair b1, Pair a1) { fB0 = b0; fB1 = b1; fA1 = a1; }

	Pair Next(Pair x)
	{
		const Pair y = fZ + fB0 * x;
		fZ = fB1 * x - fA1 * y;
		return y;
	}

private:
	Pair	fB0 = Both(1);
	Pair	fB1 = Pair();
	Pair	fA1 = Pair();
	Pair	fZ = Pair();
};

class TwoPole {
public:
	void Reset() { fZ1 = fZ2 = Pair(); }

	void Set(double b0, double b1, double b2, double a0, double a1, double a2)
	{
		fB0 = b0 / a0;
		fB1 = b1 / a0;
		fB2 = b2 / a0;
		fA1 = a1 / a0;
		fA2 = a2 / a0;
	}

	Pair Next(Pair x)
	{
		const Pair y = fZ1 + fB0 * x;
		fZ1 = fZ2 + fB1 * x - fA1 * y;
		fZ2 = fB2 * x - fA2 * y;
		return y;
	}

private:
	double	fB0 = 1;
	double	fB1 = 0;
	double	fB2 = 0;
	double	fA1 = 0;
	double	fA2 = 0;
	Pair	fZ1 = Pair();
	Pair	fZ2 = Pair();
};

// Takes out what is below `cut` Hz: a Butterworth filter of fourth order.
class RumbleCut {
public:
	void Init(double rate, double cut)
	{
		const double c = 1 / std::tan(M_PI * cut / rate);
		const double c2 = c * c;
		for (int i = 0; i < 2; i++) {
			const double damp = 2 * c * std::sin(M_PI * (2 * i + 1) / 8);
			fPart[i].Set(c2, -2 * c2, c2, c2 + damp + 1, 2 * (1 - c2),
				c2 - damp + 1);
			fPart[i].Reset();
		}
	}

	void Reset() { fPart[0].Reset(); fPart[1].Reset(); }
	Pair Next(Pair x) { return fPart[1].Next(fPart[0].Next(x)); }

private:
	TwoPole	fPart[2];
};

// Splits at a pitch in two that add up again (Linkwitz and Riley, fourth order).
class Splitter {
public:
	void Reset() { for (Pair& z : fZ) z = Pair(); }

	void Set(double part)	// of the rate
	{
		fG = std::tan(M_PI * part);
		fH = 1 / (1 + kR * fG + fG * fG);
	}

	void Next(Pair x, Pair& low, Pair& high)
	{
		const Pair high1 = (x - (kR + fG) * fZ[0] - fZ[1]) * fH;
		const Pair band1 = fG * high1 + fZ[0];
		fZ[0] = fG * high1 + band1;
		const Pair low1 = fG * band1 + fZ[1];
		fZ[1] = fG * band1 + low1;
		const Pair high2 = (low1 - (kR + fG) * fZ[2] - fZ[3]) * fH;
		const Pair band2 = fG * high2 + fZ[2];
		fZ[2] = fG * high2 + band2;
		low = fG * band2 + fZ[3];
		fZ[3] = fG * band2 + low;
		high = low1 - kR * band1 + high1 - low;
	}

private:
	static constexpr double kR = M_SQRT2;

	double	fG = 0;
	double	fH = 1;
	Pair	fZ[4] = {};
};

// A delay in whole samples.
class Delay {
public:
	void Init(int most)
	{
		int size = 1;
		while (size <= most)
			size *= 2;
		fLine.assign(size, Pair());
		fAt = 0;
	}
	void Reset() { std::fill(fLine.begin(), fLine.end(), Pair()); }

	void Put(Pair x)
	{
		fAt = (fAt + 1) & (fLine.size() - 1);
		fLine[fAt] = x;
	}
	Pair Get(int late) const { return fLine[(fAt - late) & (fLine.size() - 1)]; }
	Pair Next(Pair x, int late) { Put(x); return Get(late); }

	// Between samples, by a curve of third order through the four around it.
	double Get(double late, int side) const
	{
		int whole = (int)late;
		double part = late - whole;
		if (whole >= 1) {
			part++;
			whole--;
		}
		const double d1 = part - 1;
		const double d2 = part - 2;
		const double d3 = part - 3;
		return Get(whole)[side] * (-d1 * d2 * d3 / 6)
			+ part * (Get(whole + 1)[side] * (d2 * d3 / 2)
				- Get(whole + 2)[side] * (d1 * d3 / 2)
				+ Get(whole + 3)[side] * (d1 * d2 / 6));
	}
	int Most() const { return (int)fLine.size() - 4; }

private:
	std::vector<Pair>	fLine;
	size_t				fAt = 0;
};

// A delay of 0.618 to 1.618 samples that lets all pitches through alike.
class PartDelay {
public:
	void Reset() { fX = fY = Pair(); }
	void Set(double late) { fA = (1 - late) / (1 + late); }

	Pair Next(Pair x)
	{
		fY = fX + fA * (x - fY);
		fX = x;
		return fY;
	}

private:
	double	fA = 0;
	Pair	fX = Pair();
	Pair	fY = Pair();
};

// Doubles the rate and halves it again, with as many of these after each other as
// it takes. As the oversampling of JUCE, that upstream uses: all-passes for the
// least delay (Valenzuela and Constantinides, 1983), or a filter with the same
// delay for all pitches (Zahradnik and Vlcek, 2004).
class Doubler {
public:
	// stage: 0 is next to the plain rate, and filters the most.
	void Init(int stage, bool linear);
	void Reset();
	double Latency() const { return fLatency; }	// up and down, at the double rate

	void Up(const Pair* in, Pair* out, int count);
	void Down(const Pair* in, Pair* out, int count);

private:
	struct Chain {
		enum { kMost = 12 };

		void Design(double width, double rejection);
		void Reset() { for (Pair& z : z) z = Pair(); }
		Pair Next(int first, Pair x)
		{
			for (int i = first; i < count; i += 2) {
				const Pair y = pole[i] * x + z[i];
				z[i] = x - pole[i] * y;
				x = y;
			}
			return x;
		}

		int		count = 0;
		double	pole[kMost];
		Pair	z[kMost] = {};
		double	latency = 0;
	};

	// Every other tap but the middle one is 0, and both sides are the same.
	struct Taps {
		void Design(double width, double rejection);
		void Reset() { std::fill(past.begin(), past.end(), Pair()); at = 0; }
		void Put(Pair x)
		{
			at = at == 0 ? size - 1 : at - 1;
			past[at] = past[at + size] = x;
		}
		Pair Sum() const
		{
			const Pair* p = &past[at];
			Pair sum = Pair();
			for (int i = 0; i < size / 2; i++)
				sum += tap[i] * (p[i] + p[size - 1 - i]);
			return sum;
		}
		Pair Middle() const { return past[at + size / 2 - 1]; }

		std::vector<double>	tap;
		std::vector<Pair>	past;
		int					size = 0;
		int					at = 0;
		double				latency = 0;
	};

	bool				fLinear = false;
	Chain				fChainUp;
	Chain				fChainDown;
	Pair				fLate = Pair();
	Taps				fTapsUp;
	Taps				fTapsDown;
	std::vector<Pair>	fOdd;
	int					fOddAt = 0;
	double				fLatency = 0;
};

}	// namespace tape
