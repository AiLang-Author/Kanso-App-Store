#pragma once

// What the Model.h of each plug-in describes. All places are in the dots of the
// original window.

struct Color {
	unsigned char red, green, blue;
};

struct Box {
	float left, top, right, bottom;
};

enum ControlKind { kKnob, kBar };

struct Control {
	int id;
	ControlKind kind;
	// The middle of a knob, or the left top corner of a bar.
	float x, y;
	const char* label;
	const char* format;
};

enum ListKind {
	kBankList,		// the groups of presets
	kPresetList,	// the presets of the chosen group
	kSettingList	// the choices of one setting
};

struct List {
	ListKind kind;
	int id;			// the setting, for a kSettingList
	int count;
	int columns;
	float x, y;
	float width;	// of one column
};

static const float kRowHeight = 21;
static const float kBarWidth = 30;
static const float kBarHeight = 165;
static const float kKnobRadius = 25;
