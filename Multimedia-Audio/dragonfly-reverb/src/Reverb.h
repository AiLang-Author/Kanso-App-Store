#pragma once

#include <memory>

class AbstractDSP;

// Upstream's engine, made safe for a host that turns knobs while it plays. Values
// are the plain ones of PARAMS.
class Reverb {
public:
	Reverb();
	~Reverb();

	// Allocates. Not for the audio thread.
	void Init(double rate, const float* values);
	// out may be the same memory as in.
	void Process(const float* const in[2], float* const out[2], int frames,
		const float* values);

	// For the graph in the window: the reverb alone, with nothing smoothed.
	static std::unique_ptr<AbstractDSP> Plain(double rate);

private:
	void Take(const float* values);
	void Give(int id, float value);

	std::unique_ptr<AbstractDSP>	fDsp;
	std::unique_ptr<float[]>		fNow;
	std::unique_ptr<float[]>		fTarget;
	std::unique_ptr<float[]>		fStep;
	double							fRate = 0;
	// How open the way out of the engine and the way into it are.
	float							fOut = 1;
	float							fIn = 1;
	float							fFadeStep = 0;
	int								fGlideFrames = 0;
	int								fGlideLeft = 0;
};
