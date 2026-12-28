// What is where in the window, for its plain size. The words that explain a control
// are upstream's.

#pragma once

#include "Settings.h"

static const float kWidth = 720;
static const float kHeight = 620;

enum ItemKind {
	kKnob,		// x, y: the middle, size: the radius
	kSlider,	// x, y: the left end, size: the length
	kToggle,	// x, y: the left top, size: the width
	kPower,		// x, y: the middle
	kSpeedButton,	// as kToggle; sets the speed to `value`
	kSync,		// as kToggle
	kLamp		// as kToggle
};

struct Item {
	ItemKind	kind;
	int			id;
	const char*	label;
	float		x;
	float		y;
	float		size;
	const char*	tip;
	float		value;
};

static const float kButtonHeight = 26;
static const float kLampHeight = 66;
static const float kPowerRadius = 9;

static const Item kGainItems[] = {
	{ kKnob, kInGain, "Input Gain", 101, 217, 36,
		"Sets the input gain to the tape model in decibels.", 0 },
	{ kKnob, kDryWet, "Dry/Wet", 101, 336, 36,
		"Sets the dry/wet mix of the entire plug-in.", 0 },
	{ kKnob, kOutGain, "Output Gain", 101, 455, 36,
		"Sets the output gain from the tape model in decibels.", 0 },
};
static const Item kFilterItems[] = {
	{ kKnob, kLowCut, "Low Cut", 101, 212, 32,
		"Applies a low cut filter before the tape processing.", 0 },
	{ kKnob, kHighCut, "High Cut", 101, 326, 32,
		"Applies a high cut filter before the tape processing.", 0 },
	{ kToggle, kCutMakeup, "Makeup", 56, 416, 90,
		"Adds the signal cut out by the cut filters back to the processed signal.",
		0 },
	{ kPower, kFilterOn, "Filters", 101, 500, 0,
		"Turns the filters before the tape on or off.", 0 },
};
static const Item kStereoItems[] = {
	{ kToggle, kMidSide, "Mid/Side", 56, 172, 90,
		"Works on the middle and the sides instead of left and right (stereo only).",
		0 },
	{ kKnob, kBalance, "Balance", 101, 296, 36,
		"Controls the balance between the two channels, left and right or middle and "
		"sides, on the way into the tape.", 0 },
	{ kToggle, kBalanceMakeup, "Makeup", 56, 416, 90,
		"Undoes the balance again at the output.", 0 },
};
static const Item kTapeItems[] = {
	{ kKnob, kBias, "Bias", 295, 212, 32,
		"Controls the amount of bias used by the tape recorder. Turning down the "
		"bias can create \"deadzone\" distortion.", 0 },
	{ kKnob, kSaturation, "Saturation", 295, 323, 32,
		"Controls the amount of tape saturation applied to the signal.", 0 },
	{ kKnob, kDrive, "Drive", 295, 434, 32,
		"Controls the amount of amplification done by the magnetisation of the "
		"tape. Unlike the input gain, this is highly nonlinear.", 0 },
	{ kPower, kTapeOn, "Tape", 295, 500, 0,
		"Turns the tape processing on or off.", 0 },
};
static const Item kCompItems[] = {
	{ kKnob, kCompAmount, "Amount", 295, 212, 32,
		"Controls the amount of tape compression.", 0 },
	{ kKnob, kAttack, "Attack", 295, 323, 32,
		"Controls the attack speed of the tape compression.", 0 },
	{ kKnob, kRelease, "Release", 295, 434, 32,
		"Controls the release speed of the tape compression.", 0 },
	{ kPower, kCompOn, "Compression", 295, 500, 0,
		"Turns the tape compression on or off.", 0 },
};
static const Item kToneItems[] = {
	{ kKnob, kTreble, "Treble", 295, 212, 32,
		"Controls the treble that goes into the tape, and is taken back after it.",
		0 },
	{ kKnob, kBass, "Bass", 295, 323, 32,
		"Controls the bass that goes into the tape, and is taken back after it.",
		0 },
	{ kKnob, kToneFreq, "Frequency", 295, 434, 32,
		"Controls the transition frequency between the bass and the treble.", 0 },
	{ kPower, kToneOn, "Tone", 295, 500, 0,
		"Turns the tone control on or off.", 0 },
};
static const Item kLossItems[] = {
	{ kSlider, kGap, "Gap [microns]", 412, 184, 153,
		"Sets the width of the playhead gap. Certain frequencies that resonate with "
		"the gap width will be emphasized.", 0 },
	{ kSlider, kThickness, "Thickness [microns]", 412, 245, 153,
		"Sets the thickness of the tape. Thicker tape has a more muted "
		"high-frequency response.", 0 },
	{ kSlider, kSpacing, "Spacing [microns]", 412, 306, 153,
		"Sets the spacing between the tape and the playhead. With a larger spacing "
		"more of the high frequencies is lost during playback.", 0 },
	{ kSlider, kAzimuth, "Azimuth [degrees]", 412, 367, 153,
		"Sets the angle between the playhead and the tape. This can widen the "
		"stereo image at higher tape speeds (stereo only).", 0 },
	{ kSlider, kSpeed, "Speed [ips]", 412, 428, 153,
		"Sets the speed of the tape for the playhead loss effects, in inches per "
		"second. It does not change wow and flutter.", 0 },
	{ kSpeedButton, kSpeed, "3.75", 402, 456, 40, "Sets the tape speed.", 3.75 },
	{ kSpeedButton, kSpeed, "7.5", 446, 456, 40, "Sets the tape speed.", 7.5 },
	{ kSpeedButton, kSpeed, "15", 490, 456, 40, "Sets the tape speed.", 15 },
	{ kSpeedButton, kSpeed, "30", 534, 456, 40, "Sets the tape speed.", 30 },
	{ kPower, kLossOn, "Loss", 488, 500, 0, "Turns the loss filters on or off.", 0 },
};
static const Item kDegradeItems[] = {
	{ kKnob, kDegradeDepth, "Depth", 444, 216, 28,
		"Sets the depth of the tape degradation.", 0 },
	{ kKnob, kDegradeAmount, "Amount", 533, 216, 28,
		"Sets how much of the tape is degraded. At large values all of the tape will "
		"be affected, at small values only some sections.", 0 },
	{ kKnob, kDegradeVariance, "Variance", 444, 346, 28,
		"Sets the variance of the degradation. Low values are the same all along the "
		"tape, high values change from section to section.", 0 },
	{ kKnob, kDegradeEnvelope, "Envelope", 533, 346, 28,
		"Sets how much the noise follows the loudness of the sound. At 0 it is "
		"always there.", 0 },
	{ kToggle, kTenth, "Depth × 0.1", 443, 428, 90,
		"Scales the depth by 0.1 for a more subtle degradation.", 0 },
	{ kPower, kDegradeOn, "Degrade", 488, 500, 0,
		"Turns the degradation on or off.", 0 },
};
static const Item kChewItems[] = {
	{ kKnob, kChewDepth, "Depth", 488, 212, 32,
		"Controls how intensely the tape has been chewed up.", 0 },
	{ kKnob, kChewFreq, "Frequency", 488, 323, 32,
		"Controls the amount of time in between chewed-up sections of tape.", 0 },
	{ kKnob, kChewVariance, "Variance", 488, 434, 32,
		"Controls the amount of variance in the chew frequency.", 0 },
	{ kPower, kChewOn, "Chew", 488, 500, 0, "Turns the chewing on or off.", 0 },
};
static const Item kFlutterItems[] = {
	{ kSync, kFlutterRate, "Flutter Sync", 600, 162, 100,
		"Sets the flutter rate to go with the tape speed or the tempo.", 0 },
	{ kKnob, kFlutterDepth, "Depth", 650, 251, 26,
		"Sets the depth of the tape flutter.", 0 },
	{ kKnob, kFlutterRate, "Rate", 650, 352, 26,
		"Sets the rate of the tape flutter.", 0 },
	{ kLamp, kFlutterDepth, "", 605, 410, 90, "", 0 },
	{ kPower, kFlutterOn, "Wow/Flutter", 650, 500, 0,
		"Turns wow and flutter on or off.", 0 },
};
static const Item kWowItems[] = {
	{ kSync, kWowRate, "Wow Sync", 600, 162, 100,
		"Sets the wow rate to go with the tape speed or the tempo.", 0 },
	{ kKnob, kWowDepth, "Depth", 622, 247, 20,
		"Sets the depth of the tape wow.", 0 },
	{ kKnob, kWowRate, "Rate", 679, 247, 20, "Sets the rate of the tape wow.", 0 },
	{ kKnob, kWowVariance, "Variance", 622, 347, 20,
		"Sets the amount of variance in the tape wow.", 0 },
	{ kKnob, kWowDrift, "Drift", 679, 347, 20,
		"Sets the amount of drift in the tape wow.", 0 },
	{ kLamp, kWowDepth, "", 605, 410, 90, "", 0 },
	{ kPower, kFlutterOn, "Wow/Flutter", 650, 500, 0,
		"Turns wow and flutter on or off.", 0 },
};

struct Page {
	const char*	name;
	int			power;		// the setting that turns it on, or -1
	const Item*	items;
	int			count;
};

#define PAGE(name, power, items) \
	{ name, power, items, (int)(sizeof(items) / sizeof(items[0])) }
static const Page kPages[][3] = {
	{ PAGE("Gain", -1, kGainItems), PAGE("Filters", kFilterOn, kFilterItems),
		PAGE("Stereo", -1, kStereoItems) },
	{ PAGE("Tape", kTapeOn, kTapeItems), PAGE("Comp", kCompOn, kCompItems),
		PAGE("Tone", kToneOn, kToneItems) },
	{ PAGE("Loss", kLossOn, kLossItems), PAGE("Degrade", kDegradeOn, kDegradeItems),
		PAGE("Chew", kChewOn, kChewItems) },
	{ PAGE("Flutter", kFlutterOn, kFlutterItems), PAGE("Wow", kFlutterOn, kWowItems),
		{ nullptr, -1, nullptr, 0 } },
};
#undef PAGE

struct Panel {
	float	left;
	float	right;
	int		pages;
};

static const int kPanelCount = 4;
static const Panel kPanels[kPanelCount] = {
	{ 10, 193, 3 }, { 203, 387, 3 }, { 397, 580, 3 }, { 590, 710, 2 }
};
static const float kPanelTop = 110;
static const float kPanelBottom = 518;
static const float kTabHeight = 39;

struct Menu {
	const char*	label;
	int			id;			// or -1 for the presets
	float		left;
	float		right;
	const char*	tip;
};

enum { kOsMenu, kModeMenu, kGroupMenu, kPresetMenu, kMenuCount };
static const Menu kMenus[kMenuCount] = {
	{ "Oversampling:", kOsFactor, 14, 146,
		"More oversampling for the tape gives less aliasing, and is more work for "
		"the computer." },
	{ "Tape Mode:", kMode, 152, 270,
		"How the magnetism is worked out: RK2 is the quickest, NR8 the most exact. "
		"STN is a neural network, V1 the tape of version 1.0." },
	{ "Mix Group:", kMixGroup, 276, 400,
		"All CHOW Tapes in a group have the same settings. One that joins takes "
		"those of the group." },
	{ "Preset", -1, 440, 652,
		"Presets leave the oversampling and the mix group as they are." },
};
static const float kBarTop = 578;
static const float kBarBottom = 614;
static const float kPreviousX = 425;
static const float kNextX = 667;
static const float kHelpX = 695;
static const float kBarMiddle = 596;
