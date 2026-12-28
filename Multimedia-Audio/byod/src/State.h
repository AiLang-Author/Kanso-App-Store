// What both halves of the plug-in have to agree on.

#pragma once

#include "Desk.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/vsttypes.h"

static const char* const kDeskMessage = "desk";
static const char* const kDeskNumber = "number";

static const Steinberg::int32 kStateVersion = 1;
static const Steinberg::int32 kMostState = 64 << 20;	// bytes

// The numbers of the parameters in a host: those of Desk, where the first one is the
// bypass, and one for each controller of a MIDI keyboard or pedal.
enum { kBypass = 0, kFirstController = 1000, kControllers = 128 };

// A state is the version, the bypass, and the size and the bytes of the board as
// upstream writes it.
static inline bool
ReadState(Steinberg::IBStream* state, bool& bypass, std::vector<char>& board)
{
	if (state == nullptr)
		return false;
	Steinberg::IBStreamer stream(state, kLittleEndian);
	Steinberg::int32 version = 0;
	Steinberg::int32 off = 0;
	Steinberg::int32 size = 0;
	if (!stream.readInt32(version) || version != kStateVersion || !stream.readInt32(off)
		|| !stream.readInt32(size) || size < 0 || size > kMostState)
		return false;
	std::vector<char> read((size_t)size);
	if (stream.readRaw(read.data(), size) != size)
		return false;
	bypass = off != 0;
	board = std::move(read);
	return true;
}
