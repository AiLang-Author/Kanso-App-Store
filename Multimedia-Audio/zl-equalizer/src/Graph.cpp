#include "Graph.h"

#include "dsp/analyzer/analyzer_base/analyzer_sender_base.hpp"
#include "dsp/analyzer/fft_analyzer/fft_analyzer_receiver.hpp"
#include "dsp/analyzer/fft_analyzer/spectrum_decayer.hpp"
#include "dsp/analyzer/fft_analyzer/spectrum_smoother.hpp"
#include "dsp/analyzer/fft_analyzer/spectrum_tilter.hpp"
#include "dsp/filter/ideal_filter/ideal.hpp"

#include <algorithm>
#include <array>
#include <cmath>

using Sender = zldsp::analyzer::AnalyzerSenderBase<double, 3>;

static const size_t kOrders[] = { 1, 2, 4, 6, 8, 12, 16 };

double
Highest(double rate)
{
	return rate >= 40000 && rate < 50000 ? 30000 : std::max(rate / 2, 1000.0);
}

double
FrequencyAt(double part, double rate)
{
	return kLowest * std::exp(part * std::log(Highest(rate) / kLowest));
}

double
PartAt(double frequency, double rate)
{
	return std::log(frequency / kLowest) / std::log(Highest(rate) / kLowest);
}

struct Curves::Math {
	double								rate = 0;
	zldsp::filter::Ideal<float, 16>		filter;
	std::array<float, kPoints>			turn;		// radians for each sample
};

Curves::Curves()
	:
	fMath(new Math)
{
	SetRate(48000);
}

Curves::~Curves() = default;

void
Curves::SetRate(double rate)
{
	if (rate == fMath->rate)
		return;
	fMath->rate = rate;
	fMath->filter.prepare(rate);
	for (int i = 0; i < kPoints; i++)
		fMath->turn[i] = (float)(2 * M_PI / rate
			* FrequencyAt((double)i / (kPoints - 1), rate));
}

void
Curves::Band(int type, int order, double frequency, double gain, double q, float* out)
{
	fMath->filter.forceUpdate({ (zldsp::filter::FilterType)type, kOrders[order],
		std::min(frequency, Highest(fMath->rate)), gain, q });
	std::array<float, kPoints> level;
	fMath->filter.updateMagnitudeSquare(fMath->turn, level);
	for (int i = 0; i < kPoints; i++)
		out[i] = 10 * std::log10(std::max(level[i], 1e-12f));
}

const LookChoice&
AboutLook(int which)
{
	static const LookChoice kLooks[kLookCount] = {
		{ "Input", { "Off", "On" }, 1 },
		{ "Output", { "Off", "On" }, 1 },
		{ "Side-chain", { "Off", "On" }, 0 },
		{ "Channels", { "Stereo", "Left", "Right", "Mid", "Side" }, 0 },
		{ "Speed", { "Very fast", "Fast", "Medium", "Slow", "Very slow" }, 2 },
		{ "Tilt", { "0 dB/oct", "1.5 dB/oct", "3 dB/oct", "4.5 dB/oct", "6 dB/oct" },
			3 },
		{ "Smoothing", { "1/24 octave", "1/12 octave", "1/6 octave", "1/3 octave",
			"1 octave" }, 1 },
		{ "Top", { "6 dB", "0 dB", "-6 dB", "-12 dB", "-18 dB", "-24 dB", "-36 dB" },
			1 },
		{ "Range", { "60 dB", "72 dB", "96 dB" }, 0 },
		{ "Freeze", { "Off", "On" }, 0 },
		{ "Curve range", { "±6 dB", "±12 dB", "±30 dB" }, 1 },
	};
	return kLooks[which];
}

double
CurveRange(int choice)
{
	static const double kRanges[] = { 6, 12, 30 };
	return kRanges[choice];
}

double
SpectrumTop(int choice)
{
	static const double kTops[] = { 6, 0, -6, -12, -18, -24, -36 };
	return kTops[choice];
}

double
SpectrumRange(int choice)
{
	static const double kDepths[] = { -60, -72, -96 };
	return kDepths[choice];
}

struct Spectrum::Math {
	double											rate = 0;
	double											perSecond = 0;
	int												look[kLookCount];
	zldsp::analyzer::FFTAnalyzerProcessor			transform;
	std::array<zldsp::analyzer::FFTAnalyzerReceiver, kSources> receivers {
		zldsp::analyzer::FFTAnalyzerReceiver(transform),
		zldsp::analyzer::FFTAnalyzerReceiver(transform),
		zldsp::analyzer::FFTAnalyzerReceiver(transform) };
	zldsp::analyzer::SpectrumSmoother				smoother;
	zldsp::analyzer::SpectrumTilter					tilter;
	std::array<zldsp::analyzer::SpectrumDecayer, kSources> decayers;
	zldsp::vector::aligned_vector<float>			bins;
};

Spectrum::Spectrum()
	:
	fMath(new Math)
{
	std::fill_n(fMath->look, (int)kLookCount, -1);
	for (std::vector<float>& level : fLevel)
		level.assign(kPoints, -200);
}

Spectrum::~Spectrum() = default;

bool
Spectrum::Update(Equalizer& from, const int* look, double perSecond)
{
	Math& math = *fMath;
	Sender& sender = *static_cast<Sender*>(from.Samples());
	// The sound may be starting over just now.
	if (!sender.getLock().try_lock())
		return false;
	const double rate = sender.getSampleRate();
	const bool fresh = rate != math.rate;
	if (fresh) {
		// As upstream: 4096 samples up to 50 kHz, and longer above.
		int order = 12;
		for (double limit = 50000; rate > limit && order < 15; limit *= 2)
			order++;
		math.rate = rate;
		math.transform.prepare(order);
		const size_t size = math.transform.getFFTSize();
		for (auto& receiver : math.receivers)
			receiver.prepare(2);
		math.smoother.prepare(size);
		math.tilter.prepare(size);
		for (auto& decayer : math.decayers)
			decayer.prepare(size);
		math.bins.resize(size / 2 + 1);
	}
	auto& fifo = sender.getAbstractFIFO();
	int ready = fifo.getNumReady();
	const bool some = ready > 0;
	const int size = (int)math.transform.getFFTSize();
	if (ready > size) {
		(void)fifo.prepareToRead(ready - size);
		fifo.finishRead(ready - size);
		ready = size;
	}
	const auto range = fifo.prepareToRead(ready);
	for (int i = 0; i < kSources; i++) {
		math.receivers[i].setON(true);
		math.receivers[i].pull(range, sender.getSampleFIFOs()[i]);
	}
	fifo.finishRead(ready);
	sender.getLock().unlock();

	auto changed = [&](int which) { return fresh || look[which] != math.look[which]; };
	if (changed(kTilt))
		math.tilter.setTiltSlope(rate, 1.5 * look[kTilt]);
	if (changed(kSmoothing)) {
		static const double kOctaves[] = { 1. / 24, 1. / 12, 1. / 6, 1. / 3, 1 };
		math.smoother.setSmoothOCT(kOctaves[look[kSmoothing]]);
	}
	if (changed(kSpeed) || changed(kTop) || changed(kRange)
		|| perSecond != math.perSecond) {
		static const double kSpeeds[] = { 4, 2, 1, 0.5, 0.25 };
		for (auto& decayer : math.decayers)
			decayer.setDecaySpeed((float)perSecond,
				(float)(SpectrumTop(look[kTop]) + SpectrumRange(look[kRange])),
				(float)(0.15 / kSpeeds[look[kSpeed]]));
	}
	math.perSecond = perSecond;
	std::copy_n(look, (int)kLookCount, math.look);

	const double wide = rate / size;		// Hz from bin to bin
	const int last = size / 2;
	for (int i = 0; i < kSources; i++) {
		if (!look[kShowPre + i])
			continue;
		math.receivers[i].forward(math.transform,
			(zldsp::analyzer::StereoType)look[kSpectrumPlace], math.bins);
		math.smoother.smooth(math.bins);
		zldsp::vector::sqr_mag_to_db(math.bins.data(), math.bins.size());
		math.tilter.tilt(math.bins);
		math.decayers[i].decay(math.bins, look[kFreeze] != 0);
		// Round between the bins, which are far apart in the low notes.
		for (int k = 0; k < kPoints; k++) {
			const double at = FrequencyAt((double)k / (kPoints - 1), rate) / wide;
			if (at >= last) {
				fLevel[i][k] = -200;
				continue;
			}
			const int bin = (int)at;
			const float t = (float)(at - bin);
			auto level = [&](int which) {
				return math.bins[std::clamp(which, 1, last)];
			};
			const float a = level(bin - 1), b = level(bin), c = level(bin + 1),
				d = level(bin + 2);
			const float value = b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d
				+ t * (3 * (b - c) + d - a)));
			fLevel[i][k] = std::isfinite(value) ? value : -200;
		}
	}
	return some;
}
