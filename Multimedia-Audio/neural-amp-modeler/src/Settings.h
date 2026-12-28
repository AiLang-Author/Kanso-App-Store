#pragma once

// The order is that of the original, and in saved songs. It must stay as it is.
enum {
	kInput = 0,
	kGate,
	kBass,
	kMiddle,
	kTreble,
	kOutput,
	kGateOn,
	kToneOn,
	kCabOn,
	kCalibrate,
	kCalibration,
	kOutputMode,
	kSlim,
	kSettingCount,
	kBypass = kSettingCount		// not a setting of the rig
};

enum { kRaw = 0, kNormalized, kCalibrated };

struct Setting {
	const char*	name;
	const char*	unit;
	double		least;
	double		most;
	double		normal;
	int			steps;		// 0: goes without steps
};

static const Setting kSettings[kSettingCount] = {
	{ "Input", "dB", -20, 20, 0, 0 },
	{ "Gate", "dB", -100, 0, -80, 0 },
	{ "Bass", "", 0, 10, 5, 0 },
	{ "Middle", "", 0, 10, 5, 0 },
	{ "Treble", "", 0, 10, 5, 0 },
	{ "Output", "dB", -40, 40, 0, 0 },
	{ "Gate on", "", 0, 1, 1, 1 },
	{ "EQ on", "", 0, 1, 1, 1 },
	{ "Cab on", "", 0, 1, 1, 1 },
	{ "Calibrate", "", 0, 1, 0, 1 },
	{ "Calibration", "dBu", -60, 60, 12, 0 },
	{ "Level", "", 0, 2, kNormalized, 2 },
	{ "Slim", "", 0, 1, 0, 0 }
};

inline double
PlainOf(int id, double part)
{
	return kSettings[id].least + part * (kSettings[id].most - kSettings[id].least);
}

inline double
PartOf(int id, double plain)
{
	return (plain - kSettings[id].least) / (kSettings[id].most - kSettings[id].least);
}
