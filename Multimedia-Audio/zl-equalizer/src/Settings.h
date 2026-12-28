// The settings in the order of upstream's list, which has their names and ranges.
// Ten for the whole equalizer, then the same 25 for each band. The place in the list
// is the number in songs.

#pragma once

#include <string>
#include <vector>

enum {
	kStructure, kExternalSide, kBypass, kOutGain, kGainScale, kAutoGain,
	kStaticGain, kPhaseFlip, kLookahead, kOutStereo,
	kGlobalCount
};

enum {
	kStatus, kType, kOrder, kPlace, kFreq, kGain, kTargetGain, kQ, kDynamic, kLearn,
	kDynamicBypass, kRelative, kSwap, kLink, kThreshold, kKnee, kAttack, kRelease,
	kRmsLength, kRmsMix, kSmooth, kSideType, kSideOrder, kSideFreq, kSideQ,
	kPerBand
};

static const int kBandCount = 24;
static const int kSettingCount = kGlobalCount + kBandCount * kPerBand;

enum { kOff, kSkipped, kOn };		// of kStatus
enum {
	kPeak, kLowShelf, kLowPass, kHighShelf, kHighPass, kNotch, kBandPass, kTiltShelf,
	kFlatTilt, kAllPass, kFlatGain, kTypeCount
};
enum { kBoth, kLeft, kRight, kMid, kSide };		// of kPlace and kOutStereo
enum { kMinimum, kStateVariable, kParallel, kMatched, kMixed, kZeroPhase };
enum { kSideBandPass, kSideLowPass, kSideHighPass, kSideAll };

static inline int Of(int band, int setting)
{
	return kGlobalCount + band * kPerBand + setting;
}
static inline int BandOf(int id) { return (id - kGlobalCount) / kPerBand; }
static inline int InBand(int id) { return (id - kGlobalCount) % kPerBand; }

struct Setting {
	std::string					key;		// upstream's name for it, "freq0"
	std::string					name;
	const char*					unit;
	int							digits;
	std::vector<std::string>	choices;	// none for a number
	double						least;
	double						most;
	double						normal;
};

const Setting& About(int id);
// From 0 to 1, which hosts and songs use, and back.
double Normalized(int id, double plain);
double Plain(int id, double normalized);
// "1000 Hz", "Low Shelf"
std::string ValueText(int id, double plain);

// Which kinds of filter have a gain, may change it by loudness, and have a width.
bool HasGain(int type);
bool HasQ(int type);
