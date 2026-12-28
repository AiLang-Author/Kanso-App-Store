#pragma once

#include "pluginterfaces/vst/vsttypes.h"

// These numbers are in saved songs. They must stay as they are.
enum {
	kThreshold = 0,
	kHold = 1,
	kEarly = 2,
	kMix = 3,
	kBypass = 4,
	kSettingCount = 5
};

// The engine counts time in blocks of 10 ms. It never holds for less than 200 ms.
static const int kLeastHold = 20;
static const int kMostHold = 500;
static const int kMostEarly = 10;

static const Steinberg::Vst::ParamValue kNormal[kSettingCount] = { 0.85, 0, 0, 1, 0 };
