#pragma once

#include "Layout.h"

#include "DistrhoPluginInfo.h"

// These numbers are in saved songs. They must stay as they are.
#define REVERB_PROCESSOR_ID 0xC92E5B08, 0x146F4D73, 0xBE80A9D1, 0x37F51C64
#define REVERB_CONTROLLER_ID 0x83A71DF5, 0x6B2C40E9, 0x95D7083B, 0xE24F6A10

// How loud the reverb is, apart from the dry sound.
static const int kWet[] = { paramWet };
// Make the engine drop what is in its delays. The rest can change while it plays.
static const int kSudden[] = { paramAlgorithm, paramPredelay };
static const int kDecay = paramDecay;

static const Color kAccent = { 178, 148, 59 };
static const Color kEdge = { 152, 171, 171 };

static const float kWidth = 675;
static const float kHeight = 345;
static const float kTitleWidth = 320;

static const Box kPanels[] = {
	{ 330, 5, 550, 110 }, { 560, 5, 670, 110 }, { 5, 120, 95, 340 },
	{ 105, 120, 420, 340 }, { 430, 120, 670, 225 }, { 430, 235, 670, 340 }
};

#define REVERB_HAS_GRAPH 1
static const Box kGraph = { 110, 126, 415, 333 };
static const float kHelpX = 400, kHelpY = 140;

struct Heading { float x, y; const char* text; };
#define REVERB_HEADINGS 1
static const Heading kHeadings[] = {
	{ 440, 21, "Presets" }, { 615, 21, "Reverb Type" }
};

// In the order of the Tab key.
static const Control kControls[] = {
	{ paramDry, kBar, 15, 155, "Dry\nLevel", "%.0f%%" },
	{ paramWet, kBar, 55, 155, "Wet\nLevel", "%.0f%%" },
	{ paramWidth, kKnob, 475, 174, "Width", "%.0f%%" },
	{ paramPredelay, kKnob, 550, 174, "Predelay", "%.0f ms" },
	{ paramDecay, kKnob, 625, 174, "Decay", "%.1f s" },
	{ paramLowCut, kKnob, 475, 289, "Low Cut", "%.0f Hz" },
	{ paramHighCut, kKnob, 550, 289, "High Cut", "%.0f Hz" },
	{ paramDamp, kKnob, 625, 289, "Dampen", "%.0f Hz" }
};

static const List kLists[] = {
	{ kPresetList, -1, NUM_PRESETS, 2, 335, 25, 105 },
	{ kSettingList, paramAlgorithm, ALGORITHM_COUNT, 1, 567, 36, 96 }
};

static const int kPresetCount = NUM_PRESETS;
static const int kPerBank = NUM_PRESETS;
static const int kFirstPreset = DEFAULT_PRESET;

static inline const char* PresetName(int which) { return presets[which].name; }
static inline const float* PresetValues(int which)
{
	return presets[which].params;
}
static inline const char* BankName(int) { return ""; }
static inline const float* NormalValues() { return PresetValues(kFirstPreset); }
static inline int ChoiceCount(int id)
{
	return id == paramAlgorithm ? ALGORITHM_COUNT : 0;
}
static inline const char* ChoiceName(int, int which)
{
	return algorithmNames[which];
}
