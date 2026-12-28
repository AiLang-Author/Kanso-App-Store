#pragma once

#include "Layout.h"

#include "DistrhoPluginInfo.h"

// These numbers are in saved songs. They must stay as they are.
#define REVERB_PROCESSOR_ID 0x6B1F27C4, 0x90E34A5D, 0xB7A2186E, 0xD5430F91
#define REVERB_CONTROLLER_ID 0x2E85D0A7, 0x5C194BF6, 0x8D30E17B, 0x4AF6C258

// How loud the reverb is, apart from the dry sound.
static const int kWet[] = { paramEarly, paramLate };
// Make the engine drop what is in its delays. The rest can change while it plays.
static const int kSudden[] = { paramSize, paramPredelay };
static const int kDecay = paramDecay;

static const Color kAccent = { 82, 148, 88 };
static const Color kEdge = { 148, 121, 82 };

static const float kWidth = 920;
static const float kHeight = 345;
static const float kTitleWidth = 312;

static const Box kPanels[] = {
	{ 315, 5, 590, 110 }, { 600, 5, 915, 110 }, { 5, 120, 175, 340 },
	{ 185, 120, 340, 225 }, { 185, 235, 340, 340 }, { 350, 120, 665, 340 },
	{ 675, 120, 915, 225 }, { 675, 235, 915, 340 }
};

#define REVERB_HAS_GRAPH 1
static const Box kGraph = { 355, 126, 660, 333 };
static const float kHelpX = 645, kHelpY = 140;

// In the order of the Tab key.
static const Control kControls[] = {
	{ paramDry, kBar, 15, 155, "Dry\nLevel", "%.0f%%" },
	{ paramEarly, kBar, 55, 155, "Early\nLevel", "%.0f%%" },
	{ paramEarlySend, kBar, 95, 155, "Early\nSend", "%.0f%%" },
	{ paramLate, kBar, 135, 155, "Late\nLevel", "%.0f%%" },
	{ paramSize, kKnob, 225, 174, "Size", "%.0f m" },
	{ paramWidth, kKnob, 300, 174, "Width", "%.0f%%" },
	{ paramPredelay, kKnob, 225, 289, "Predelay", "%.0f ms" },
	{ paramDecay, kKnob, 300, 289, "Decay", "%.1f s" },
	{ paramDiffuse, kKnob, 645, 59, "Diffuse", "%.0f%%" },
	{ paramModulation, kKnob, 720, 59, "Modulation", "%.0f%%" },
	{ paramSpin, kKnob, 795, 59, "Spin", "%.2f Hz" },
	{ paramWander, kKnob, 870, 59, "Wander", "%.1f ms" },
	{ paramHighCut, kKnob, 720, 174, "High Cut", "%.0f Hz" },
	{ paramHighXover, kKnob, 795, 174, "High Cross", "%.0f Hz" },
	{ paramHighMult, kKnob, 870, 174, "High Mult", "%.1f X" },
	{ paramLowCut, kKnob, 720, 289, "Low Cut", "%.0f Hz" },
	{ paramLowXover, kKnob, 795, 289, "Low Cross", "%.0f Hz" },
	{ paramLowMult, kKnob, 870, 289, "Low Mult", "%.1f X" }
};

static const List kLists[] = {
	{ kBankList, -1, NUM_BANKS, 1, 320, 5, 100 },
	{ kPresetList, -1, PRESETS_PER_BANK, 1, 422, 5, 163 }
};

static const int kPresetCount = NUM_BANKS * PRESETS_PER_BANK;
static const int kPerBank = PRESETS_PER_BANK;
static const int kFirstPreset = DEFAULT_BANK * PRESETS_PER_BANK + DEFAULT_PRESET;

static inline const Preset& PresetAt(int which)
{
	return banks[which / PRESETS_PER_BANK].presets[which % PRESETS_PER_BANK];
}
static inline const char* PresetName(int which) { return PresetAt(which).name; }
static inline const float* PresetValues(int which)
{
	return PresetAt(which).params;
}
static inline const char* BankName(int which) { return banks[which].name; }
static inline const float* NormalValues() { return PresetValues(kFirstPreset); }
static inline int ChoiceCount(int) { return 0; }
static inline const char* ChoiceName(int, int) { return ""; }
