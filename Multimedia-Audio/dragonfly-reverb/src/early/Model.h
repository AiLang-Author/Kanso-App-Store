#pragma once

#include "Layout.h"

#include "DistrhoPluginInfo.h"

// These numbers are in saved songs. They must stay as they are.
#define REVERB_PROCESSOR_ID 0x1D60E3B9, 0xF8724A05, 0x8C1BD746, 0xA93E502F
#define REVERB_CONTROLLER_ID 0xD07C4851, 0x29AE4F3C, 0xB365E98A, 0x7F1802D4

// How loud the reverb is, apart from the dry sound.
static const int kWet[] = { paramWet };
// Make the engine drop what is in its delays. The rest can change while it plays.
static const int kSudden[] = { paramSize, paramProgram };
static const int kDecay = -1;

static const Color kAccent = { 203, 128, 22 };
static const Color kEdge = { 219, 207, 148 };

static const float kWidth = 450;
static const float kHeight = 345;
static const float kTitleWidth = 446;

static const Box kPanels[] = {
	{ 5, 120, 95, 340 }, { 105, 120, 270, 340 }, { 280, 120, 445, 225 },
	{ 280, 235, 445, 340 }
};

// The original has no graph in this one either.
#define REVERB_HAS_GRAPH 0
static const Box kGraph = { 105, 120, 270, 340 };
static const float kHelpX = 250, kHelpY = 140;

struct Heading { float x, y; const char* text; };
#define REVERB_HEADINGS 1
static const Heading kHeadings[] = { { 176, 144, "Reflection Type" } };

// In the order of the Tab key.
static const Control kControls[] = {
	{ paramDry, kBar, 15, 155, "Dry\nLevel", "%.0f%%" },
	{ paramWet, kBar, 55, 155, "Wet\nLevel", "%.0f%%" },
	{ paramSize, kKnob, 325, 174, "Size", "%.0f m" },
	{ paramWidth, kKnob, 400, 174, "Width", "%.0f%%" },
	{ paramLowCut, kKnob, 325, 289, "Low Cut", "%.0f Hz" },
	{ paramHighCut, kKnob, 400, 289, "High Cut", "%.0f Hz" }
};

static const List kLists[] = {
	{ kSettingList, paramProgram, PROGRAM_COUNT, 1, 114, 160, 148 }
};

static const int kPresetCount = 0;
static const int kPerBank = 1;
static const int kFirstPreset = -1;

static inline const char* PresetName(int) { return ""; }
static inline const float* PresetValues(int) { return DEFAULTS; }
static inline const char* BankName(int) { return ""; }
static inline const float* NormalValues() { return DEFAULTS; }
static inline int ChoiceCount(int id)
{
	return id == paramProgram ? PROGRAM_COUNT : 0;
}
static inline const char* ChoiceName(int, int which)
{
	return programs[which].name;
}
