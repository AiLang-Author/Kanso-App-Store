// What both halves of the plug-in have to agree on.

#pragma once

#include "Synth.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/vsttypes.h"

#include <vector>

static const char* const kSoundMessage = "sound";
static const char* const kSoundNumber = "number";

// The wheels, pedals and messages of a MIDI keyboard come from the host as settings that
// it does not show.
enum {
	kMidiFirst = 1000,
	kMidiWheel = kMidiFirst, kMidiBreath, kMidiFoot, kMidiPortaTime, kMidiPortaSwitch,
	kMidiPedal, kMidiTouch, kMidiSoundOff, kMidiReset, kMidiNotesOff,
	kMidiBend,			// 16, one for each channel
	kMidiEnd = kMidiBend + 16
};

// The version, the number of settings, each from 0 to 1, and what is in an Extra. One
// from an older version may have less settings.
bool ReadState(Steinberg::IBStream* state, std::vector<double>& values, Extra& extra);
bool WriteState(Steinberg::IBStream* state, const std::vector<double>& values,
	const Extra& extra);
