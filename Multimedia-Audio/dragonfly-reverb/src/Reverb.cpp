// The headers of freeverb3 need C++14, so only this file and upstream's own see
// them.

#include "Reverb.h"

#include "Model.h"

#include "DSP.hpp"
// freeverb3 has a macro of this name.
#undef isfinite

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>

// Dragonfly takes its settings once per block, which clicks. Here they move in steps
// of this many frames over kGlideSeconds.
static const int kStepFrames = 8;
static const int kBlockFrames = 256;
static const double kGlideSeconds = 0.02;
// A change that makes the engine drop what is in its delays: the reverb fades out for
// this long, and then it and what goes into it fade in.
static const double kFadeSeconds = 0.01;
// Far above any real signal, and far below where the filters overflow.
static const float kLoudest = 100;

static bool
IsSudden(int id)
{
	return std::find(std::begin(kSudden), std::end(kSudden), id)
		!= std::end(kSudden);
}

static float
Clean(float sample)
{
	// A feedback engine never gets rid of a sample that is not a number.
	return std::isfinite(sample)
		? std::max(-kLoudest, std::min(kLoudest, sample)) : 0;
}

// Close to half the sample rate the filters are not stable. This changes nothing at
// 44100 Hz and up.
static float
Safe(int id, float value, double rate)
{
	return strcmp(PARAMS[id].unit, "Hz") == 0
		? std::min(value, (float)(0.45 * rate)) : value;
}

Reverb::Reverb()
	:
	fNow(new float[paramCount]),
	fTarget(new float[paramCount]),
	fStep(new float[paramCount])
{
}

Reverb::~Reverb()
{
}

std::unique_ptr<AbstractDSP>
Reverb::Plain(double rate)
{
	return std::unique_ptr<AbstractDSP>(new DragonflyReverbDSP(rate));
}

void
Reverb::Init(double rate, const float* values)
{
	fRate = rate;
	fDsp = Plain(rate);
	fOut = fIn = 1;
	fFadeStep = 1 / std::max(1.0, kFadeSeconds * rate / kStepFrames);
	fGlideFrames = std::max(1, (int)(kGlideSeconds * rate / kStepFrames));
	fGlideLeft = 0;
	for (int i = 0; i < paramCount; i++) {
		fNow[i] = fTarget[i] = values[i];
		fStep[i] = 0;
		Give(i, fNow[i]);
	}
	// The engine takes its settings when it runs. This way it allocates here.
	fDsp->run(nullptr, nullptr, 0);
}

// The dry sound is added here and not in the engine, whose input fades.
void
Reverb::Give(int id, float value)
{
	fDsp->setParameterValue(id, id == paramDry ? 0 : Safe(id, value, fRate));
}

void
Reverb::Take(const float* values)
{
	bool glide = false;
	bool sudden = false;
	for (int i = 0; i < paramCount; i++) {
		if (IsSudden(i))
			sudden |= values[i] != fNow[i];
		else
			glide |= values[i] != fTarget[i];
	}

	if (glide) {
		fGlideLeft = fGlideFrames;
		for (int i = 0; i < paramCount; i++) {
			if (IsSudden(i))
				continue;
			fTarget[i] = values[i];
			fStep[i] = (values[i] - fNow[i]) / fGlideFrames;
		}
	}
	if (fGlideLeft > 0) {
		fGlideLeft--;
		for (int i = 0; i < paramCount; i++) {
			if (fStep[i] == 0)
				continue;
			fNow[i] = fGlideLeft > 0 ? fNow[i] + fStep[i] : fTarget[i];
			Give(i, fNow[i]);
			if (fGlideLeft == 0)
				fStep[i] = 0;
		}
	}

	if (sudden && fOut <= 0) {
		for (int id : kSudden) {
			fNow[id] = values[id];
			Give(id, fNow[id]);
		}
		fDsp->run(nullptr, nullptr, 0);
		// Leaves the last of the old sound in the output filters, so the way out
		// opens slowly too.
		fDsp->mute();
		fIn = 0;
	} else if (sudden)
		fOut = std::max(0.0f, fOut - fFadeStep);
	else
		fOut = std::min(1.0f, fOut + fFadeStep);
	for (int id : kWet)
		Give(id, fNow[id] * fOut);
}

void
Reverb::Process(const float* const in[2], float* const out[2], int frames,
	const float* values)
{
	float dry[2][kBlockFrames];
	float wet[2][kBlockFrames];
	for (int at = 0; at < frames;) {
		const float dryBefore = fNow[paramDry] / 100;
		Take(values);
		const float dryStep = (fNow[paramDry] / 100 - dryBefore) / kStepFrames;
		const bool moving = fGlideLeft > 0 || fOut < 1 || fIn < 1 || dryStep != 0;
		const int count = std::min(frames - at,
			moving ? kStepFrames : kBlockFrames);
		const float inStep = std::min(fFadeStep, 1 - fIn) / kStepFrames;
		for (int ch = 0; ch < 2; ch++) {
			for (int i = 0; i < count; i++) {
				dry[ch][i] = Clean(in[ch][at + i]);
				wet[ch][i] = dry[ch][i] * (fIn + inStep * i);
			}
		}
		fIn = std::min(1.0f, fIn + inStep * kStepFrames);

		const float* from[2] = { wet[0], wet[1] };
		float* to[2] = { out[0] + at, out[1] + at };
		fDsp->run(from, to, count);
		for (int ch = 0; ch < 2; ch++)
			for (int i = 0; i < count; i++)
				to[ch][i] += dry[ch][i] * (dryBefore + dryStep * (i + 1));
		at += count;
	}
}
