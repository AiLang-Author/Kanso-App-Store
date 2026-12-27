// The sound of ChowCentaur.
//
// The circuit, its component values and the trained networks are from
// ChowCentaur, Copyright (c) 2020, jatinchowdhury18, BSD 3-Clause (LICENSE).
// This version for Kanso needs no JUCE: the wave digital filters come from
// chowdsp_wdf, the other filters and the oversampling are written out here.
//
// Resistors are in ohms, capacitors in farads and signals in volts. R5, C4 and so
// on are the names in the schematic. All of it is worked out in double, but for
// the networks, which were trained in float.

#pragma once

#include <chowdsp_wdf/chowdsp_wdf.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <optional>

namespace centaur {

namespace wdft = chowdsp::wdft;

// A filter of first order made from its analog coefficients.
class OnePole {
public:
	void Reset() { fZ = 0; }

	// (b0 s + b1) / (a0 s + a1), with s = k (z - 1) / (z + 1).
	void Set(double b0, double b1, double a0, double a1, double k)
	{
		double norm = 1 / (a0 * k + a1);
		fA1 = (a1 - a0 * k) * norm;
		fB0 = (b0 * k + b1) * norm;
		fB1 = (b1 - b0 * k) * norm;
	}

	// The same for the tone stage, which comes out with its pole outside the
	// unit circle. It is moved to the inside, as upstream does.
	void SetFlipped(double b0, double b1, double a0, double a1, double k)
	{
		double norm = 1 / (a1 - a0 * k);
		fA1 = (a0 * k + a1) * norm;
		fB0 = (b0 * k + b1) * norm;
		fB1 = (b1 - b0 * k) * norm;
	}

	double Next(double x)
	{
		double y = fZ + fB0 * x;
		fZ = fB1 * x - fA1 * y;
		return y;
	}

private:
	double fB0 = 1;
	double fB1 = 0;
	double fA1 = 0;
	double fZ = 0;
};

class TwoPole {
public:
	void Reset() { fZ1 = fZ2 = 0; }

	// (b0 s^2 + b1 s + b2) / (a0 s^2 + a1 s + a2), the same way.
	void Set(const double* b, const double* a, double k)
	{
		double k2 = k * k;
		double norm = 1 / (a[0] * k2 + a[1] * k + a[2]);
		fA1 = 2 * (a[2] - a[0] * k2) * norm;
		fA2 = (a[0] * k2 - a[1] * k + a[2]) * norm;
		fB0 = (b[0] * k2 + b[1] * k + b[2]) * norm;
		fB1 = 2 * (b[2] - b[0] * k2) * norm;
		fB2 = (b[0] * k2 - b[1] * k + b[2]) * norm;
	}

	double Next(double x)
	{
		double y = fZ1 + fB0 * x;
		fZ1 = fZ2 + fB1 * x - fA1 * y;
		fZ2 = fB2 * x - fA2 * y;
		return y;
	}

private:
	double fB0 = 1;
	double fB1 = 0;
	double fB2 = 0;
	double fA1 = 0;
	double fA2 = 0;
	double fZ1 = 0;
	double fZ2 = 0;
};

// Two chains of all-passes that together cut a signal at half its band
// (Valenzuela and Constantinides, 1983).
class HalfBand {
public:
	// width: of the transition, as a part of the doubled rate.
	void Design(double width, double rejection)
	{
		double k = std::pow(std::tan((1 - 2 * width) * M_PI / 4), 2);
		double root = std::pow(1 - k * k, 0.25);
		double e = 0.5 * (1 - root) / (1 + root);
		double e4 = e * e * e * e;
		double q = e * (1 + e4 * (2 + e4 * (15 + 150 * e4)));
		double power = std::pow(10.0, -rejection / 10);
		double ratio = power / (1 - power);
		int order = (int)std::ceil(std::log(ratio * ratio / 16) / std::log(q));
		order = std::max(order | 1, 3);

		fCount = std::min((order - 1) / 2, (int)kMost);
		for (int i = 0; i < fCount; i++) {
			double angle = (i + 1) * M_PI / order;
			double over = 0;
			double under = 0.5;
			for (int m = 0; m < 6; m++) {
				double sign = (m & 1) != 0 ? -1 : 1;
				over += sign * std::pow(q, m * (m + 1))
					* std::sin((2 * m + 1) * angle);
				if (m > 0)
					under += sign * std::pow(q, m * m) * std::cos(2 * m * angle);
			}
			double w = std::pow(q, 0.25) * over / under;
			w *= w;
			double r = std::sqrt((1 - w * k) * (1 - w / k)) / (1 + w);
			fPole[i] = (1 - r) / (1 + r);
		}
		Reset();
	}

	void Reset()
	{
		std::memset(fIn, 0, sizeof(fIn));
		std::memset(fOut, 0, sizeof(fOut));
	}

	void Up(double x, double& first, double& second)
	{
		first = Chain(0, x);
		second = Chain(1, x);
	}

	double Down(double first, double second)
	{
		double now = Chain(0, first);
		double sum = 0.5 * (now + fLate);
		fLate = Chain(1, second);
		return sum;
	}

private:
	enum { kMost = 12 };

	double Chain(int first, double x)
	{
		for (int i = first; i < fCount; i += 2) {
			double y = fPole[i] * (x - fOut[i]) + fIn[i];
			fIn[i] = x;
			fOut[i] = y;
			x = y;
		}
		return x;
	}

	int fCount = 0;
	double fPole[kMost] = {};
	double fIn[kMost] = {};
	double fOut[kMost] = {};
	double fLate = 0;
};

// w + ln w = x, for x from about 0 up. The quick way of the library is part of
// the sound of ChowCentaur, but it is rough for small x, and quiet notes get a
// distortion from that. Upstream has a table there, here it is worked out.
inline double
Omega(double x)
{
	if (x > 0.5)
		return chowdsp::Omega::omega4(x);
	double w = 0.567143 + 0.3619 * x;
	for (int i = 0; i < 2; i++) {
		double r = x - w - std::log(w);
		double p = 1 + w;
		double u = 2 * p * (p + 2.0 / 3 * r);
		w *= 1 + r / p * (u - r) / (u - 2 * r);
	}
	return w;
}

// Two diodes back to back, as the root of a tree.
template <typename Next>
class DiodePair final : public wdft::RootWDF {
public:
	DiodePair(double saturation, double thermal, Next& next)
		:
		fSaturation(saturation),
		fThermal(thermal),
		fNext(next)
	{
		next.connectToParent(this);
		calcImpedance();
	}

	void calcImpedance() override
	{
		fDrop = fNext.wdf.R * fSaturation;
		fOffset = std::log(fDrop / fThermal) + fDrop / fThermal;
	}

	double Reflect(double a) const
	{
		double sign = a > 0 ? 1 : a < 0 ? -1 : 0;
		return a + 2 * sign
			* (fDrop - fThermal * Omega(fOffset + sign * a / fThermal));
	}

private:
	const double fSaturation;
	const double fThermal;
	double fDrop = 0;
	double fOffset = 0;
	Next& fNext;
};

typedef wdft::ResistorT<double> Resistor;
typedef wdft::CapacitorT<double> Capacitor;
typedef wdft::ResistiveVoltageSourceT<double> Source;
template <typename A, typename B> using Series = wdft::WDFSeriesT<double, A, B>;
template <typename A, typename B> using Parallel = wdft::WDFParallelT<double, A, B>;
template <typename A> using Inverter = wdft::PolarityInverterT<double, A>;
template <typename A> using Ideal = wdft::IdealVoltageSourceT<double, A>;

class PreAmp {
public:
	explicit PreAmp(double rate)
		:
		C3(0.1e-6, rate),
		C5(68e-9, rate),
		C16(1e-6, rate)
	{
	}

	void SetGain(double gain)
	{
		Vbias.setResistanceValue(std::max(gain * 100e3, 1e-3));
	}

	double Next(double x, double& side)
	{
		Vin.setVoltage(x);
		Vin.incident(I1.reflected());
		double y = wdft::voltage<double>(Vbias) + wdft::voltage<double>(R6);
		I1.incident(Vin.reflected());
		side = wdft::current<double>(Vbias2);
		return y;
	}

private:
	Capacitor C3;
	Capacitor C5;
	Capacitor C16;
	Resistor R6 { 10e3 };
	Resistor R7 { 1.5e3 };
	Source Vbias2 { 15e3 };
	Source Vbias { 50e3 };
	Parallel<Capacitor, Resistor> P1 { C5, R6 };
	Series<decltype(P1), Source> S1 { P1, Vbias };
	Parallel<Source, Capacitor> P2 { Vbias2, C16 };
	Series<decltype(P2), Resistor> S2 { P2, R7 };
	Parallel<decltype(S1), decltype(S2)> P3 { S1, S2 };
	Series<decltype(P3), Capacitor> S3 { P3, C3 };
	Inverter<decltype(S3)> I1 { S3 };
	Ideal<decltype(I1)> Vin { I1 };
};

class Clipper {
public:
	explicit Clipper(double rate)
		:
		C9(1e-6, rate),
		C10(1e-6, rate)
	{
	}

	double Next(double x)
	{
		Vin.setVoltage(x);
		P1.incident(D23.Reflect(P1.reflected()));
		return wdft::current<double>(C10);
	}

private:
	Source Vin;
	Capacitor C9;
	Resistor R13 { 1e3 };
	Capacitor C10;
	Source Vbias { 47e3 };
	Inverter<Source> I1 { Vin };
	Series<decltype(I1), Capacitor> S1 { I1, C9 };
	Series<decltype(S1), Resistor> S2 { S1, R13 };
	Series<Capacitor, Source> S3 { C10, Vbias };
	Parallel<decltype(S2), decltype(S3)> P1 { S2, S3 };
	DiodePair<decltype(P1)> D23 { 15e-6, 0.02585, P1 };
};

class CleanPath {
public:
	explicit CleanPath(double rate)
		:
		C4(68e-9, rate),
		C6(390e-9, rate),
		C11(2.2e-9, rate),
		C12(27e-9, rate)
	{
	}

	void SetGain(double gain)
	{
		RVTop.setResistanceValue(std::max(gain * 100e3, 1.0));
		RVBot.setResistanceValue(std::max((1 - gain) * 100e3, 1.0));
	}

	double Next(double x)
	{
		Vin.setVoltage(x);
		Vin.incident(I1.reflected());
		I1.incident(Vin.reflected());
		return wdft::current<double>(R16);
	}

private:
	Resistor R5 { 5.1e3 };
	Resistor R8 { 1.5e3 };
	Resistor R9 { 1e3 };
	Resistor RVTop { 50e3 };
	Resistor RVBot { 50e3 };
	Resistor R15 { 22e3 };
	Resistor R16 { 47e3 };
	Resistor R17 { 27e3 };
	Resistor R18 { 12e3 };
	Source Vbias;
	Capacitor C4;
	Capacitor C6;
	Capacitor C11;
	Capacitor C12;
	Series<Capacitor, Resistor> S1 { C12, R18 };
	Parallel<decltype(S1), Resistor> P1 { S1, R17 };
	Series<Capacitor, Resistor> S2 { C11, R15 };
	Series<decltype(S2), Resistor> S3 { S2, R16 };
	Parallel<decltype(S3), decltype(P1)> P2 { S3, P1 };
	Parallel<decltype(P2), Resistor> P3 { P2, RVBot };
	Series<decltype(P3), Resistor> S4 { P3, RVTop };
	Series<Capacitor, Resistor> S5 { C6, R9 };
	Parallel<decltype(S4), decltype(S5)> P4 { S4, S5 };
	Parallel<decltype(P4), Resistor> P5 { P4, R8 };
	Series<decltype(P5), Source> S6 { P5, Vbias };
	Parallel<Resistor, Capacitor> P6 { R5, C4 };
	Series<decltype(P6), decltype(S6)> S7 { P6, S6 };
	Inverter<decltype(S7)> I1 { S7 };
	Ideal<decltype(I1)> Vin { I1 };
};

// The gain stage as a circuit.
class Circuit {
public:
	explicit Circuit(double rate)
		:
		fRate(rate),
		fPreAmp(rate),
		fClipper(2 * rate),
		fClean(rate)
	{
		fUp.Design(0.05, 90);
		fDown.Design(0.06, 75);
		// The summing amplifier.
		fSum.Set(0, 392e3, 820e-12 * 392e3, 1, 2 * rate);
	}

	void SetGain(double gain)
	{
		fPreAmp.SetGain(gain);
		fClean.SetGain(gain);

		const double c7 = 82e-9;
		const double c8 = 390e-12;
		const double r11 = 15e3;
		const double r12 = 422e3;
		double r10 = (1 - gain) * 100e3 + 2e3;
		double a[3] = { c7 * c8 * r10 * r11 * r12,
			c7 * r10 * r11 + c8 * r12 * (r10 + r11), r10 + r11 };
		double b[3] = { a[0], c7 * r11 * r12 + a[1], r12 + a[2] };
		fAmp.Set(b, a, 2 * fRate);
	}

	double Next(double x)
	{
		double side;
		double y = fAmp.Next(fPreAmp.Next(x, side));
		double first;
		double second;
		fUp.Up(std::clamp(y, -4.5, 4.5), first, second);
		first = fClipper.Next(first);
		second = fClipper.Next(second);
		y = fDown.Down(first, second) + side + fClean.Next(x);
		return std::clamp(fSum.Next(y), -13.1, 11.7);
	}

private:
	double fRate;
	PreAmp fPreAmp;
	TwoPole fAmp;
	HalfBand fUp;
	Clipper fClipper;
	HalfBand fDown;
	CleanPath fClean;
	OnePole fSum;
};

// One trained network: a gated recurrent unit of 8 and a sum of its outputs.
struct Weights {
	float kernel[24];
	float recurrent[8 * 24];
	float bias[2 * 24];
	float dense[8];
	float offset;
};

class Network {
public:
	void Init(const Weights* weights)
	{
		// By output, so that a row can be added up in one go.
		for (int to = 0; to < 24; to++)
			for (int from = 0; from < 8; from++)
				fRecurrent[from][to] = weights->recurrent[from * 24 + to];
		fWeights = weights;
		std::memset(fState, 0, sizeof(fState));
		for (int i = 0; i < 2048; i++)
			Next(0);
		std::memcpy(fRest, fState, sizeof(fState));
	}

	void Reset() { std::memcpy(fState, fRest, sizeof(fState)); }

	float Next(float x)
	{
		const Weights& w = *fWeights;
		float sum[24] = {};
		for (int from = 0; from < 8; from++)
			for (int to = 0; to < 24; to++)
				sum[to] += fState[from] * fRecurrent[from][to];
		float out = w.offset;
		for (int i = 0; i < 8; i++) {
			float z = Sigmoid(sum[i] + w.kernel[i] * x + w.bias[i]
				+ w.bias[24 + i]);
			float r = Sigmoid(sum[8 + i] + w.kernel[8 + i] * x + w.bias[8 + i]
				+ w.bias[32 + i]);
			float h = std::tanh(r * (sum[16 + i] + w.bias[40 + i])
				+ w.bias[16 + i] + w.kernel[16 + i] * x);
			fState[i] = (1 - z) * h + z * fState[i];
			out += fState[i] * w.dense[i];
		}
		return out;
	}

private:
	static float Sigmoid(float x) { return 1 / (1 + std::exp(-x)); }

	const Weights* fWeights = NULL;
	float fRecurrent[8][24];
	float fState[8];
	float fRest[8];
};

#include "Models.h"
static const int kModelCount = sizeof(kModels) / sizeof(kModels[0]);

struct Settings {
	double gain = 0.5;
	double treble = 0.5;
	double level = 0.5;
	bool neural = false;
	bool mono = false;
	bool bypass = false;
};

// Goes to its goal in a straight line.
class Glide {
public:
	void Init(double value, double step)
	{
		fValue = fGoal = value;
		fMost = step;
	}
	void SetGoal(double goal) { fGoal = goal; }
	bool Resting() const { return fValue == fGoal; }
	double Value() const { return fValue; }
	double Next()
	{
		fValue += std::clamp(fGoal - fValue, -fMost, fMost);
		return fValue;
	}

private:
	double fValue = 0;
	double fGoal = 0;
	double fMost = 1;
};

// One channel, all but the switch for bypass.
class Channel {
public:
	void Init(double rate)
	{
		fRate = rate;
		for (int i = 0; i < kModelCount; i++)
			fNetwork[i].Init(&kModels[i]);
		Reset();
	}

	void Reset()
	{
		fCircuit.emplace(fRate);
		for (int i = 0; i < kModelCount; i++)
			fNetwork[i].Reset();
		fIn.Reset();
		fTone.Reset();
		fOut.Reset();
		// The input buffer.
		fIn.Set(0.1e-6 * 1e6, 0, 0.1e-6 * (1e4 + 1e6), 1, 2 * fRate);
		fGain = fTreble = fLevel = -1;
		fModel = -1;

		// A high-pass at 35 Hz against DC.
		double w = 2 * M_PI * 35;
		double a[3] = { 1, M_SQRT2 * w, w * w };
		double b[3] = { 1, 0, 0 };
		fDc.Set(b, a, w / std::tan(w / (2 * fRate)));
		fDc.Reset();
	}

	void Set(double gain, double treble, double level)
	{
		if (gain != fGain) {
			fCircuit->SetGain(gain);
			fGain = gain;
		}
		int model = std::clamp((int)(kModelCount * gain), 0, kModelCount - 1);
		if (fModel < 0)
			fModel = fOldModel = model;
		// One change at a time. The next is seen when this one is over.
		else if (fModel != model && fModelMix >= 1) {
			fOldModel = fModel;
			fModel = model;
			fModelMix = 0;
		}
		if (treble != fTreble) {
			const double pot = 10e3;
			const double c = 3.9e-9;
			const double g1 = 1 / 100e3;
			const double g2 = 1 / (1.8e3 + (1 - treble) * pot);
			const double g3 = 1 / (4.7e3 + treble * pot);
			const double g4 = 1 / 100e3;
			const double wc = g1 / c;
			fTone.SetFlipped(c * (g1 + g2), g1 * (g2 + g3), c * (g3 - g4),
				-g4 * (g2 + g3), wc / std::tan(wc / (2 * fRate)));
			fTreble = treble;
		}
		if (level != fLevel) {
			const double top = 560 + (1 - level) * 10e3;
			const double bottom = level * 10e3 + 1;
			fOut.Set(4.7e-6 * bottom, 0, 4.7e-6 * (top + bottom), 1, 2 * fRate);
			fLevel = level;
		}
	}

	// neural: 0 is the circuit, 1 the network, in between while it changes.
	double Next(double x, double neural)
	{
		x = std::clamp(fIn.Next(0.5 * x), -4.5, 4.5);
		double y = 0;
		if (neural < 1)
			y = (1 - neural) * fCircuit->Next(x);
		if (neural > 0) {
			double net = fNetwork[fModel].Next((float)x);
			if (fModelMix < 1) {
				double old = fNetwork[fOldModel].Next((float)x);
				net = old + (net - old) * fModelMix;
				fModelMix += 1 / (0.01 * fRate);
			}
			y += neural * net;
		} else
			fModelMix = 1;
		y = std::clamp(-fTone.Next(y), -13.1, 11.7);
		return fDc.Next(fOut.Next(y));
	}

private:
	double fRate = 44100;
	std::optional<Circuit> fCircuit;
	Network fNetwork[kModelCount];
	OnePole fIn;
	OnePole fTone;
	OnePole fOut;
	TwoPole fDc;
	double fGain = -1;
	double fTreble = -1;
	double fLevel = -1;
	int fModel = -1;
	int fOldModel = 0;
	double fModelMix = 1;
};

class Pedal {
public:
	// Settings do not glide from what they were before.
	void Init(double rate, const Settings& settings)
	{
		double step = 1 / (0.05 * rate);
		fGain.Init(settings.gain, step);
		fTreble.Init(settings.treble, step);
		fLevel.Init(settings.level, step);
		fNeural.Init(settings.neural ? 1 : 0, 1 / (0.02 * rate));
		fDry.Init(settings.bypass ? 1 : 0, 1 / (0.01 * rate));
		fMonoStep = 1 / (0.02 * rate);
		fMono.Init(settings.mono ? 1 : 0, fMonoStep);
		fSettleTime = (int)(0.25 * rate);
		fSettle = 0;
		for (int ch = 0; ch < 2; ch++)
			fChannel[ch].Init(rate);
	}

	// in and out may be the same. Both have as many channels.
	void Process(const float* const* in, float* const* out, int channels,
		int count, const Settings& settings)
	{
		fGain.SetGoal(settings.gain);
		fTreble.SetGoal(settings.treble);
		fLevel.SetGoal(settings.level);
		fNeural.SetGoal(settings.neural ? 1 : 0);
		fDry.SetGoal(settings.bypass ? 1 : 0);

		if (fDry.Value() >= 1 && settings.bypass) {
			for (int ch = 0; ch < channels; ch++)
				if (out[ch] != in[ch])
					std::memcpy(out[ch], in[ch], sizeof(float) * count);
			fAsleep = true;
			return;
		}
		if (fAsleep) {
			for (int ch = 0; ch < 2; ch++)
				fChannel[ch].Reset();
			fAsleep = false;
			fMono.Init(settings.mono ? 1 : 0, fMonoStep);
			fSettle = 0;
		}
		// In mono only one channel works. To come back, the other one first
		// hears the same for a while, so that nothing jumps.
		if (fMono.Value() >= 1 && !settings.mono) {
			if (fSettle == 0) {
				fChannel[1].Reset();
				fSettle = fSettleTime;
			}
		} else {
			fMono.SetGoal(settings.mono ? 1 : 0);
			fSettle = 0;
		}
		for (int at = 0; at < count; at++) {
			if (fSettle > 0 && --fSettle == 0)
				fMono.SetGoal(0);
			double mono = fMono.Next();
			int used = mono >= 1 && fSettle == 0 ? 1 : channels;
			double gain = fGain.Next();
			double treble = fTreble.Next();
			double level = fLevel.Next();
			for (int ch = 0; ch < used; ch++)
				fChannel[ch].Set(gain, treble, level);
			double neural = fNeural.Next();
			double dry = fDry.Next();

			double x[2] = { Clean(in[0][at]),
				channels > 1 ? Clean(in[1][at]) : 0 };
			double middle = 0.5 * (x[0] + x[1]);
			double wet[2];
			for (int ch = 0; ch < used; ch++)
				wet[ch] = fChannel[ch].Next(channels > 1
					? x[ch] + (middle - x[ch]) * mono : x[ch], neural);
			if (channels > 1 && mono >= 1)
				wet[1] = wet[0];
			for (int ch = 0; ch < channels; ch++)
				out[ch][at] = (float)(wet[ch] + (x[ch] - wet[ch]) * dry);
		}
	}

private:
	// A bad sample from the host would stay in the filters for seconds.
	static double Clean(float x) { return std::fabs(x) <= 100 ? x : 0; }

	Channel fChannel[2];
	Glide fGain;
	Glide fTreble;
	Glide fLevel;
	Glide fNeural;
	Glide fDry;
	Glide fMono;
	double fMonoStep = 1;
	int fSettleTime = 1;
	int fSettle = 0;
	bool fAsleep = false;
};

} // namespace centaur
