// The sound: upstream's engine with the settings of a host. The window looks into it
// from its own thread, for the spectrum and how far the dynamic bands moved.

#pragma once

#include "Settings.h"

#include <memory>

class Equalizer {
public:
	Equalizer();
	~Equalizer();

	// Not while Process runs. `block` is the longest piece Process will get.
	void Init(double rate, int block);
	void Set(int id, double plain);
	// Main and side have 1 or 2 channels. No side listens to the main input.
	void Process(const float* const* in, int ins, const float* const* side, int sides,
		float* const* out, int outs, int count);
	int Latency() const;		// samples

	// For the window.
	void Watch(bool on);
	double Rate() const;
	double GainNow(int band) const;		// dB, with what the dynamics do
	double SideLoudness(int band) const;	// dB
	double LearnedThreshold(int band) const;
	double LearnedKnee(int band) const;
	double OutputGain() const;			// the factor in use
	void Solo(int band, bool side);		// -1 for none
	// Upstream's sender of samples, for the spectrum.
	void* Samples();

private:
	struct Engine;

	void Linked(int band);

	std::unique_ptr<Engine>	fEngine;
	double					fPlain[kSettingCount];
	double					fRate = 48000;
	int						fBlock = 0;
};
