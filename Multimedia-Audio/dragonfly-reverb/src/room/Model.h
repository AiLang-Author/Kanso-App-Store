#pragma once

#include "Layout.h"

#include "DistrhoPluginInfo.h"

// These numbers are in saved songs. They must stay as they are.
#define REVERB_PROCESSOR_ID 0xA4D8016F, 0x37BC4E92, 0x91C5F03A, 0x68E27B1D
#define REVERB_CONTROLLER_ID 0x5F93B72C, 0xE1064D58, 0xA84B2FD6, 0x1C70953E

// How loud the reverb is, apart from the dry sound.
static const int kWet[] = { paramEarly, paramLate };
// Make the engine drop what is in its delays. The rest can change while it plays.
static const int kSudden[] = { paramSize, paramPredelay };
static const int kDecay = paramDecay;

static const Color kAccent = { 98, 130, 161 };
static const Color kEdge = { 145, 167, 189 };

static const float kWidth = 920;
static const float kHeight = 345;
static const float kTitleWidth = 342;

static const Box kPanels[] = {
	{ 350, 5, 665, 110 }, { 675, 5, 915, 110 }, { 5, 120, 175, 340 },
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
	{ paramDiffuse, kKnob, 720, 59, "Diffuse", "%.0f%%" },
	{ paramSpin, kKnob, 795, 59, "Spin", "%.2f Hz" },
	{ paramWander, kKnob, 870, 59, "Wander", "%.0f%%" },
	{ paramInHighCut, kKnob, 720, 174, "High Cut", "%.0f Hz" },
	{ paramEarlyDamp, kKnob, 795, 174, "Early Damp", "%.0f Hz" },
	{ paramLateDamp, kKnob, 870, 174, "Late Damp", "%.0f Hz" },
	{ paramInLowCut, kKnob, 720, 289, "Low Cut", "%.0f Hz" },
	{ paramBoost, kKnob, 795, 289, "Low Boost", "%.0f%%" },
	{ paramBoostLPF, kKnob, 870, 289, "Boost Freq", "%.0f Hz" }
};

static const List kLists[] = {
	{ kBankList, -1, NUM_BANKS, 1, 355, 5, 100 },
	{ kPresetList, -1, PRESETS_PER_BANK, 1, 460, 5, 200 }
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
