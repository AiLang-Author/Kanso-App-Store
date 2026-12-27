#pragma once

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

// These numbers are in saved songs. They must stay as they are.
enum {
	kGain = 0,
	kTreble = 1,
	kLevel = 2,
	kNeural = 3,
	kBypass = 4,
	kMono = 5,
	kSettingCount = 6
};

static const Steinberg::Vst::ParamValue kNormal[kSettingCount]
	= { 0.5, 0.5, 0.5, 0, 0, 0 };

static const Steinberg::FUID kProcessorId(0x3D6F0B52, 0x8A1E4C77, 0x9B20C4E1,
	0x5F7A6D13);
static const Steinberg::FUID kControllerId(0x71C2E9A4, 0x4F3B4D08, 0xA65D1B9E,
	0x0C38F2D7);
