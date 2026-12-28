// The settings of CHOW Tape: the same ones and ranges as upstream. The first values
// are those of its Default preset, which it opens with.

#pragma once

#include <cmath>

enum {
	kInGain, kOutGain, kDryWet,
	kFilterOn, kLowCut, kHighCut, kCutMakeup,
	kToneOn, kBass, kTreble, kToneFreq,
	kCompOn, kCompAmount, kAttack, kRelease,
	kTapeOn, kDrive, kSaturation, kBias, kMode,
	kOsFactor, kOsMode, kRenderFactor, kRenderMode, kRenderSame,
	kLossOn, kSpeed, kSpacing, kThickness, kGap, kAzimuth,
	kFlutterOn, kFlutterRate, kFlutterDepth,
	kWowRate, kWowDepth, kWowVariance, kWowDrift,
	kTenth, kDegradeOn, kDegradeDepth, kDegradeAmount, kDegradeVariance,
	kDegradeEnvelope,
	kChewOn, kChewDepth, kChewFreq, kChewVariance,
	kMidSide, kBalance, kBalanceMakeup,
	kMixGroup,
	// The place in this list is the number in songs: new ones only go here.
	kSettingCount
};

enum { kRK2, kRK4, kNR4, kNR8, kSTN, kV1 };
enum { kMinimumPhase, kLinearPhase };

struct Setting {
	const char*	key;		// upstream's name, as in its presets
	const char*	name;
	const char*	unit;
	float		least;
	float		most;
	float		middle;		// what a knob in the middle means, 0: halfway
	float		normal;
	int			choices;	// 0 for a knob, 2 for a switch
	int			digits;		// after the point
};

static const Setting kSettings[kSettingCount] = {
	{ "ingain", "Input Gain", "dB", -30, 6, 0, 0, 0, 2 },
	{ "outgain", "Output Gain", "dB", -30, 30, 0, 0, 0, 2 },
	{ "drywet", "Dry/Wet", "%", 0, 1, 0, 1, 0, 0 },
	{ "ifilt_onoff", "Input Filters On/Off", "", 0, 1, 0, 0, 2, 0 },
	{ "ifilt_low", "Input Low Cut", "Hz", 20, 2000, 250, 20, 0, 0 },
	{ "ifilt_high", "Input High Cut", "Hz", 2000, 22000, 10000, 22000, 0, 0 },
	{ "ifilt_makeup", "Input Cut Makeup", "", 0, 1, 0, 0, 2, 0 },
	{ "tone_onoff", "Tone On/Off", "", 0, 1, 0, 1, 2, 0 },
	{ "h_bass", "Tone Bass", "", -1, 1, 0, 0, 0, 2 },
	{ "h_treble", "Tone Treble", "", -1, 1, 0, 0, 0, 2 },
	{ "h_tfreq", "Tone Transition Frequency", "Hz", 100, 4000, 500, 500, 0, 0 },
	{ "comp_onoff", "Compression On/Off", "", 0, 1, 0, 0, 2, 0 },
	{ "comp_amt", "Compression Amount", "dB", 0, 9, 3, 0, 0, 2 },
	{ "comp_attack", "Compression Attack", "ms", 0.1, 50, 10, 5, 0, 1 },
	{ "comp_release", "Compression Release", "ms", 10, 1000, 100, 200, 0, 0 },
	{ "hyst_onoff", "Tape On/Off", "", 0, 1, 0, 1, 2, 0 },
	{ "drive", "Tape Drive", "", 0, 1, 0, 0.5, 0, 2 },
	{ "sat", "Tape Saturation", "", 0, 1, 0, 0.5, 0, 2 },
	{ "width", "Tape Bias", "", 0, 1, 0, 0.5, 0, 2 },
	{ "mode", "Tape Mode", "", 0, 5, 0, 2, 6, 0 },
	{ "os_factor", "Oversampling Factor", "", 0, 4, 0, 1, 5, 0 },
	{ "os_mode", "Oversampling Mode", "", 0, 1, 0, 0, 2, 0 },
	{ "os_render_factor", "Oversampling Factor (render)", "", 0, 4, 0, 1, 5, 0 },
	{ "os_render_mode", "Oversampling Mode (render)", "", 0, 1, 0, 0, 2, 0 },
	{ "os_render_like_realtime", "Oversampling (render like real-time)", "",
		0, 1, 0, 1, 2, 0 },
	{ "loss_onoff", "Loss On/Off", "", 0, 1, 0, 1, 2, 0 },
	{ "speed", "Tape Speed", "ips", 1, 50, 15, 15, 0, 2 },
	{ "spacing", "Tape Spacing", "µm", 0.1, 20, 10, 0.1, 0, 2 },
	{ "thick", "Tape Thickness", "µm", 0.1, 50, 15, 0.1, 0, 2 },
	{ "gap", "Playhead Gap", "µm", 1, 50, 10, 1, 0, 2 },
	{ "azimuth", "Azimuth", "°", -75, 75, 0, 0, 0, 1 },
	{ "flutter_onoff", "Wow/Flutter On/Off", "", 0, 1, 0, 1, 2, 0 },
	{ "rate", "Flutter Rate", "", 0, 1, 0, 0.3, 0, 2 },
	{ "depth", "Flutter Depth", "", 0, 1, 0, 0, 0, 2 },
	{ "wow_rate", "Wow Rate", "", 0, 1, 0, 0.25, 0, 2 },
	{ "wow_depth", "Wow Depth", "", 0, 1, 0, 0, 0, 2 },
	{ "wow_var", "Wow Variance", "", 0, 1, 0, 0, 0, 2 },
	{ "wow_drift", "Wow Drift", "", 0, 1, 0, 0, 0, 2 },
	{ "deg_point1x", "Degrade 0.1x", "", 0, 1, 0, 0, 2, 0 },
	{ "deg_onoff", "Degrade On/Off", "", 0, 1, 0, 0, 2, 0 },
	{ "deg_depth", "Degrade Depth", "", 0, 1, 0, 0, 0, 2 },
	{ "deg_amt", "Degrade Amount", "", 0, 1, 0, 0, 0, 2 },
	{ "deg_var", "Degrade Variance", "", 0, 1, 0, 0, 0, 2 },
	{ "deg_env", "Degrade Envelope", "", 0, 1, 0, 0, 0, 2 },
	{ "chew_onoff", "Chew On/Off", "", 0, 1, 0, 0, 2, 0 },
	{ "chew_depth", "Chew Depth", "", 0, 1, 0, 0, 0, 2 },
	{ "chew_freq", "Chew Frequency", "", 0, 1, 0, 0, 0, 2 },
	{ "chew_var", "Chew Variance", "", 0, 1, 0, 0, 0, 2 },
	{ "mid_side", "Mid/Side Mode", "", 0, 1, 0, 0, 2, 0 },
	{ "stereo_balance", "Stereo Balance", "%", -1, 1, 0, 0, 0, 0 },
	{ "stereo_makeup", "Stereo Makeup", "", 0, 1, 0, 1, 2, 0 },
	{ "mix_group", "Mix Group", "", 0, 4, 0, 0, 5, 0 },
};

static inline const char*
ChoiceName(int id, int choice)
{
	static const char* const kModes[] = { "RK2", "RK4", "NR4", "NR8", "STN", "V1" };
	static const char* const kFactors[] = { "1x", "2x", "4x", "8x", "16x" };
	static const char* const kPhases[] = { "Min. Phase", "Linear Phase" };
	static const char* const kGroups[] = { "N/A", "1", "2", "3", "4" };
	static const char* const kSwitch[] = { "Off", "On" };
	switch (id) {
		case kMode:
			return kModes[choice];
		case kOsFactor:
		case kRenderFactor:
			return kFactors[choice];
		case kOsMode:
		case kRenderMode:
			return kPhases[choice];
		case kMixGroup:
			return kGroups[choice];
	}
	return kSwitch[choice];
}

// How the 0 to 1 of hosts and songs bends into the range, so that the middle of a
// knob is at `middle`.
static inline double
Bend(const Setting& setting)
{
	if (setting.middle == 0)
		return 1;
	return std::log(0.5) / std::log(((double)setting.middle - setting.least)
		/ ((double)setting.most - setting.least));
}

static inline double
Normalized(int id, double plain)
{
	const Setting& setting = kSettings[id];
	double part = (plain - setting.least) / ((double)setting.most - setting.least);
	part = part < 0 ? 0 : part > 1 ? 1 : part;
	return setting.middle == 0 ? part : std::pow(part, Bend(setting));
}

static inline float
Plain(int id, double normalized)
{
	const Setting& setting = kSettings[id];
	if (setting.middle != 0 && normalized > 0)
		normalized = std::pow(normalized, 1 / Bend(setting));
	const double plain = setting.least
		+ normalized * ((double)setting.most - setting.least);
	return setting.choices > 0 ? (float)(int)(plain + 0.5) : (float)plain;
}
