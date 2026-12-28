// After Spectrogram.cpp of Dragonfly Reverb,
// copyright (c) 2019 Michael Willis, Rob van den Berg.

#include "Graph.h"

#include "Model.h"
#include "Reverb.h"

#include "AbstractDSP.hpp"
extern "C" {
#include "kiss_fft/kiss_fftr.h"
}

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

static const int kRate = 40960;
static const int kWindow = 8192;
static const float kFirstTime = 0.2;
static const float kLastTime = 8;
static const float kLowest = 100;
static const float kHighest = 16000;

Graph::Graph()
	:
	fDsp(Reverb::Plain(kRate)),
	fTransform(kiss_fftr_alloc(kWindow, 0, nullptr, nullptr)),
	fSilence(kWindow),
	fWindow(kWindow),
	fSound((int)(kRate * kLastTime) + 2 * kWindow)
{
	// The same noise every time, so that only the settings change the picture.
	std::minstd_rand random(1);
	std::uniform_real_distribution<float> any(-1, 1);
	for (std::vector<float>& noise : fNoise) {
		noise.resize(kWindow);
		for (float& sample : noise)
			sample = any(random);
	}
	for (int i = 0; i < kWindow; i++) {
		const float wave = sinf(M_PI * i / (kWindow - 1));
		fWindow[i] = wave * wave;
	}
}

Graph::~Graph()
{
	kiss_fftr_free(fTransform);
}

void
Graph::SetSize(int width, int height)
{
	fWidth = std::max(1, width);
	fHeight = std::max(1, height);
	fPixels.assign(fWidth * fHeight, 0);
	fColumn = 0;
}

void
Graph::SetValues(const float* values)
{
	for (int i = 0; i < paramCount; i++)
		fDsp->setParameterValue(i, i == paramDry ? 0 : values[i]);
	fDsp->mute();
	fPlayed = 0;
	fColumn = 0;
}

float
Graph::PlaceOfTime(float seconds)
{
	return logf(seconds / kFirstTime) / logf(kLastTime / kFirstTime);
}

float
Graph::PlaceOfPitch(float hertz)
{
	return logf(hertz / kLowest) / logf(kHighest / kLowest);
}

bool
Graph::Work(int64_t microseconds)
{
	if (fColumn >= fWidth)
		return false;
	const auto end = std::chrono::steady_clock::now()
		+ std::chrono::microseconds(microseconds);
	const int before = fColumn;
	while (fColumn < fWidth && std::chrono::steady_clock::now() < end) {
		const float time = kFirstTime
			* powf(kLastTime / kFirstTime, (float)fColumn / fWidth);
		if (fPlayed < (int)(time * kRate) + kWindow)
			Play();
		else
			Column();
	}
	return fColumn != before;
}

void
Graph::Play()
{
	const bool first = fPlayed == 0;
	const float* in[2] = { first ? fNoise[0].data() : fSilence.data(),
		first ? fNoise[1].data() : fSilence.data() };
	float right[kWindow];
	float* out[2] = { fSound.data() + fPlayed, right };
	fDsp->run(in, out, kWindow);
	fPlayed += kWindow;
}

void
Graph::Column()
{
	const float time = kFirstTime
		* powf(kLastTime / kFirstTime, (float)fColumn / fWidth);
	const float* sound = fSound.data() + (int)(time * kRate);
	kiss_fft_scalar in[kWindow];
	kiss_fft_cpx out[kWindow / 2 + 1];
	for (int i = 0; i < kWindow; i++)
		in[i] = sound[i] * fWindow[i];
	kiss_fftr(fTransform, in, out);
	for (int y = 0; y < fHeight; y++) {
		const float pitch = kLowest
			* powf(kHighest / kLowest, (float)y / fHeight);
		const kiss_fft_cpx& bin = out[(int)(pitch * kWindow / kRate) + 1];
		const float loud = std::min(fabsf(bin.r), 8.0f);
		fPixels[(fHeight - 1 - y) * fWidth + fColumn] = (uint8_t)(loud * 30);
	}
	fColumn++;
}
