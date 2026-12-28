#pragma once

#include "Settings.h"

struct Preset {
	const char*	name;
	const char*	maker;
	const char*	group;		// what it is for, or ""
	float		values[kSettingCount];
};

// The first is the one it opens with.
extern const Preset kPresets[];
extern const int kPresetCount;

// These stay as they are when a preset is chosen.
static inline bool
KeptByPresets(int id)
{
	return (id >= kOsFactor && id <= kRenderSame) || id == kMixGroup;
}
