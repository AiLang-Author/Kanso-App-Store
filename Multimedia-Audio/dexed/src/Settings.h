// The settings. The first 145 are the bytes of a DX7 voice in the order of its own
// format, where operator 6 comes first. The place in the list is the number in songs.

#pragma once

#include <string>
#include <vector>

// In each operator.
enum {
	kRate1, kRate2, kRate3, kRate4, kLevel1, kLevel2, kLevel3, kLevel4, kBreakPoint,
	kLeftDepth, kRightDepth, kLeftCurve, kRightCurve, kRateScaling, kAmpSens,
	kVelocity, kOutLevel, kFixed, kCoarse, kFine, kDetune,
	kPerOperator
};

static const int kOperators = 6;

enum {
	kPitchRate1 = kOperators * kPerOperator, kPitchRate2, kPitchRate3, kPitchRate4,
	kPitchLevel1, kPitchLevel2, kPitchLevel3, kPitchLevel4,
	kAlgorithm, kFeedback, kKeySync,
	kLfoSpeed, kLfoDelay, kLfoPitch, kLfoAmp, kLfoSync, kLfoWave, kPitchSens,
	kTranspose,
	kVoiceBytes,

	kOperatorOn = kVoiceBytes,		// six, operator 1 first
	kOutput = kOperatorOn + kOperators, kCutoff, kResonance, kTune, kMono, kPortamento,
	kGlissando, kEngine, kBendUp, kBendDown, kBendStep,
	kWheelRange, kWheelPitch, kWheelAmp, kWheelBias,
	kFootRange, kFootPitch, kFootAmp, kFootBias,
	kBreathRange, kBreathPitch, kBreathAmp, kBreathBias,
	kTouchRange, kTouchPitch, kTouchAmp, kTouchBias,
	kOctaves, kSoftVelocity, kMpe, kMpeRange,
	kSettingCount
};

enum { kModern, kMarkOne, kOpl };	// of kEngine

// The number of a setting of an operator, 1 to 6.
static inline int Of(int op, int setting)
{
	return (kOperators - op) * kPerOperator + setting;
}
static inline bool InOperator(int id) { return id < kPitchRate1; }
static inline int OperatorOf(int id) { return kOperators - id / kPerOperator; }

struct Setting {
	std::string					name;
	double						least;
	double						most;
	double						normal;
	bool						smooth;		// not only whole numbers
	std::vector<std::string>	choices;	// none for a number
};

const Setting& About(int id);
// From 0 to 1, which hosts and songs use, and back.
double Normalized(int id, double plain);
double Plain(int id, double normalized);
// "C3", "+7", "Triangle"
std::string ValueText(int id, double plain);
bool ReadValue(int id, const char* text, double& plain);

std::string NoteName(int key);
