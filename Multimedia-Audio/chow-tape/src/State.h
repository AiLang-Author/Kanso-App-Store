// What both halves of the plug-in have to agree on.

#pragma once

#include "Settings.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/vsttypes.h"

#include <algorithm>

static const char* const kShowMessage = "show";
static const char* const kShowNumber = "number";

static const Steinberg::int32 kStateVersion = 1;

// A state is the version, the number of settings, and each from 0 to 1. One from an
// older version has less of them.
static inline bool
ReadState(Steinberg::IBStream* state, Steinberg::Vst::ParamValue* values)
{
	if (state == nullptr)
		return false;
	Steinberg::IBStreamer stream(state, kLittleEndian);
	Steinberg::int32 version = 0;
	Steinberg::int32 count = 0;
	if (!stream.readInt32(version) || version != kStateVersion
		|| !stream.readInt32(count) || count < 1 || count > kSettingCount)
		return false;
	double read[kSettingCount];
	for (int i = 0; i < kSettingCount; i++) {
		read[i] = Normalized(i, kSettings[i].normal);
		if (i < count
			&& (!stream.readDouble(read[i]) || !(read[i] >= 0 && read[i] <= 1)))
			return false;
	}
	std::copy(read, read + kSettingCount, values);
	return true;
}
