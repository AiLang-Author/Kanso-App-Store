// Between the host and upstream's engine, in place of its PluginProcessor and the
// classes that listen to JUCE's settings there.

#include "Equalizer.h"

#include "zlp/controller.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>

static_assert((int)zldsp::filter::kPeak == kPeak
	&& (int)zldsp::filter::kFlatGain == kFlatGain);

struct Equalizer::Engine : juce::AudioProcessor {
	Engine() : controller(*this) {}

	void setLatencySamples(int samples) override { latency = samples; }

	std::atomic<int>			latency { 0 };
	std::vector<double>			main[2];
	std::vector<double>			side[2];
	zlp::Controller				controller;
};

Equalizer::Equalizer()
	:
	fEngine(new Engine)
{
	for (int i = 0; i < kSettingCount; i++)
		fPlain[i] = About(i).normal;
	for (int i = 0; i < kSettingCount; i++)
		Set(i, fPlain[i]);
}

Equalizer::~Equalizer() = default;

void
Equalizer::Init(double rate, int block)
{
	fRate = rate;
	fBlock = std::max(block, 1);
	for (int i = 0; i < 2; i++) {
		fEngine->main[i].assign(fBlock, 0);
		fEngine->side[i].assign(fBlock, 0);
	}
	fEngine->controller.prepare(rate, fBlock);

	// Until its gains are where they belong. A band that learns its threshold would
	// learn from this silence, so then it is only enough for the delay to be known.
	bool learning = false;
	for (int i = 0; i < kBandCount; i++)
		learning |= fPlain[Of(i, kLearn)] > 0.5 && fPlain[Of(i, kDynamic)] > 0.5;
	const std::vector<float> silence(fBlock);
	std::vector<float> nothing(fBlock);
	const float* in = silence.data();
	float* out = nothing.data();
	for (int left = learning ? 1 : (int)(0.6 * rate); left > 0; left -= fBlock)
		Process(&in, 1, nullptr, 0, &out, 1, fBlock);
}

int
Equalizer::Latency() const
{
	return fEngine->latency;
}

void
Equalizer::Set(int id, double plain)
{
	if (id < 0 || id >= kSettingCount)
		return;
	fPlain[id] = plain;
	zlp::Controller& engine = fEngine->controller;
	const int choice = (int)std::lround(plain);
	const bool on = plain > 0.5;

	if (id < kGlobalCount) {
		switch (id) {
			case kStructure:
				engine.setFilterStructure((zlp::FilterStructure)choice);
				break;
			case kOutGain:
				engine.setMakeupGain(plain);
				break;
			case kGainScale:
				for (int i = 0; i < kBandCount; i++) {
					Set(Of(i, kGain), fPlain[Of(i, kGain)]);
					Set(Of(i, kTargetGain), fPlain[Of(i, kTargetGain)]);
				}
				break;
			case kAutoGain:
				engine.setAGCON(on);
				break;
			case kStaticGain:
				engine.setSGCON(on);
				break;
			case kPhaseFlip:
				engine.setPhaseFlipON(on);
				break;
			case kLookahead:
				engine.setDelay(plain * 0.001);
				break;
			case kOutStereo:
				engine.setOutputStereo((zlp::FilterStereo)choice);
				break;
		}
		return;
	}

	const size_t band = BandOf(id);
	auto& filter = engine.getEmptyFilters()[band];
	auto& side = engine.getSideEmptyFilters()[band];
	const double scale = fPlain[kGainScale] / 100;
	switch (InBand(id)) {
		case kStatus:
			engine.setFilterStatus(band, (zlp::FilterStatus)choice);
			return;
		case kPlace:
			engine.setLRMS(band, (zlp::FilterStereo)choice);
			return;
		case kDynamic:
			engine.setDynamicON(band, on);
			return;
		case kLearn:
			engine.setDynamicLearn(band, on);
			return;
		case kDynamicBypass:
			engine.setDynamicBypass(band, on);
			return;
		case kRelative:
			engine.setDynamicRelative(band, on);
			return;
		case kSwap:
			engine.setDynamicSwap(band, on);
			return;
		case kThreshold:
			engine.setDynamicThreshold(band, plain);
			return;
		case kKnee:
			engine.setDynamicKnee(band, plain);
			return;
		case kAttack:
			engine.setDynamicAttack(band, plain);
			return;
		case kRelease:
			engine.setDynamicRelease(band, plain);
			return;
		case kRmsLength:
			engine.setDynamicRMSLength(band, plain * 0.001);
			return;
		case kRmsMix:
			engine.setDynamicRMSMix(band, plain * 0.01);
			return;
		case kSmooth:
			engine.setDynamicSmooth(band, plain * 0.01);
			return;

		case kType:
			filter.setFilterType((zldsp::filter::FilterType)choice);
			break;
		case kOrder:
			filter.setOrder(zlp::POrder::kOrderArray[choice]);
			break;
		case kFreq:
			filter.setFreq(plain);
			break;
		case kGain:
			filter.setGain(std::clamp(plain * scale, -30.0, 30.0));
			break;
		case kQ:
			filter.setQ(plain);
			break;

		case kTargetGain:
			side.setGain(std::clamp(plain * scale, -30.0, 30.0));
			break;
		case kSideOrder:
			side.setOrder(zlp::PSideOrder::kOrderArray[choice]);
			break;
	}
	switch (InBand(id)) {
		case kType:
		case kFreq:
		case kQ:
		case kLink:
		case kSideType:
		case kSideFreq:
		case kSideQ:
			Linked((int)band);
			break;
	}
	engine.getEmptyUpdateFlags()[band].signal();
	engine.getSideEmptyUpdateFlags()[band].signal();
	engine.getUpdateFlag().signal();
}

// What a band listens to follows the band itself while they are linked. Upstream turns
// the settings of the host for that, which gets in the way of automation.
void
Equalizer::Linked(int band)
{
	int kind = (int)std::lround(fPlain[Of(band, kSideType)]);
	double freq = fPlain[Of(band, kSideFreq)];
	double q = fPlain[Of(band, kSideQ)];
	const int type = (int)std::lround(fPlain[Of(band, kType)]);
	if (fPlain[Of(band, kLink)] > 0.5 && HasGain(type)) {
		kind = type == kPeak ? kSideBandPass : type == kLowShelf ? kSideLowPass
			: type == kHighShelf ? kSideHighPass : kSideAll;
		freq = fPlain[Of(band, kFreq)];
		if (type == kPeak)
			q = fPlain[Of(band, kQ)];
	}
	static const zldsp::filter::FilterType kKinds[] = { zldsp::filter::kBandPass,
		zldsp::filter::kLowPass, zldsp::filter::kHighPass, zldsp::filter::kFlatGain };
	auto& side = fEngine->controller.getSideEmptyFilters()[band];
	side.setFilterType(kKinds[kind]);
	side.setFreq(freq);
	side.setQ(q);
}

void
Equalizer::Process(const float* const* in, int ins, const float* const* side,
	int sides, float* const* out, int outs, int count)
{
	const bool external = fPlain[kExternalSide] > 0.5 && side != nullptr && sides > 0;
	for (int from = 0; from < count; from += fBlock) {
		const int size = std::min(fBlock, count - from);
		std::array<double*, 2> main;
		std::array<double*, 2> listen;
		for (int i = 0; i < 2; i++) {
			main[i] = fEngine->main[i].data();
			listen[i] = fEngine->side[i].data();
			const float* source = in[std::min(i, ins - 1)] + from;
			// One bad sample would stay in the filters for good.
			for (int k = 0; k < size; k++)
				main[i][k] = std::isfinite(source[k]) ? source[k] : 0;
			if (external) {
				source = side[std::min(i, sides - 1)] + from;
				for (int k = 0; k < size; k++)
					listen[i][k] = std::isfinite(source[k]) ? source[k] : 0;
			} else
				std::copy_n(main[i], size, listen[i]);
		}
		if (fPlain[kBypass] > 0.5)
			fEngine->controller.process<true>(main, listen, size);
		else
			fEngine->controller.process<false>(main, listen, size);
		for (int i = 0; i < std::min(outs, 2); i++)
			std::copy_n(main[i], size, out[i] + from);
	}
}

void
Equalizer::Watch(bool on)
{
	fEngine->controller.setEditorON(on);
}

double
Equalizer::Rate() const
{
	return fRate;
}

double
Equalizer::GainNow(int band) const
{
	return fEngine->controller.getCurrentGain(band);
}

double
Equalizer::SideLoudness(int band) const
{
	return fEngine->controller.getSideLoudness(band);
}

double
Equalizer::LearnedThreshold(int band) const
{
	return fEngine->controller.getLearnedThreshold(band);
}

double
Equalizer::LearnedKnee(int band) const
{
	return fEngine->controller.getLearnedKnee(band);
}

double
Equalizer::OutputGain() const
{
	return fEngine->controller.getDisplayedGain();
}

void
Equalizer::Solo(int band, bool side)
{
	fEngine->controller.setSoloWholeIdx(band < 0 ? 2 * kBandCount
		: band + (side ? kBandCount : 0));
}

void*
Equalizer::Samples()
{
	return &fEngine->controller.getAnalyzerSender();
}
