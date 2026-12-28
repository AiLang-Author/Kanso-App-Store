// What the window draws: the curve of a band, and the spectrum of what goes through.
// Both are upstream's math, worked out at the same kPoints notes from low to high.

#pragma once

#include "Equalizer.h"

#include <memory>
#include <vector>

static const int kPoints = 480;
static const double kLowest = 10;		// Hz, at the left edge

// The frequency at the right edge.
double Highest(double rate);
double FrequencyAt(double part, double rate);	// part: 0 at the left, 1 at the right
double PartAt(double frequency, double rate);

class Curves {
public:
	Curves();
	~Curves();

	void SetRate(double rate);
	// In dB. order is the choice, not the number.
	void Band(int type, int order, double frequency, double gain, double q, float* out);

private:
	struct Math;
	std::unique_ptr<Math>	fMath;
};

// How the spectrum looks. Belongs to the window, so it is no setting of the sound.
enum {
	kShowPre, kShowPost, kShowSide, kSpectrumPlace, kSpeed, kTilt, kSmoothing, kTop,
	kRange, kFreeze, kCurveRange,
	kLookCount
};

struct LookChoice {
	const char*					name;
	std::vector<const char*>	choices;
	int							normal;
};
const LookChoice& AboutLook(int which);
double CurveRange(int choice);		// dB from the middle to the top
double SpectrumTop(int choice);		// dB
double SpectrumRange(int choice);	// dB, below 0

class Spectrum {
public:
	enum { kPre, kPost, kSideChain, kSources };

	Spectrum();
	~Spectrum();

	// Takes the new samples. perSecond is how often this is called. False when there
	// was nothing new.
	bool Update(Equalizer& from, const int* look, double perSecond);
	const float* Level(int source) const { return fLevel[source].data(); }	// dB

private:
	struct Math;
	std::unique_ptr<Math>	fMath;
	std::vector<float>		fLevel[kSources];
};
