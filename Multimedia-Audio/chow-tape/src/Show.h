// What the sound tells the window. Both may look at any time without waiting.

#pragma once

#include <atomic>

struct Show {
	enum { kWave = 1024 };	// a power of 2

	std::atomic<float>	in { 0 };		// loudness, 1 is full
	std::atomic<float>	out { 0 };
	std::atomic<float>	flutter { 0 };	// how far the tape is off, 0 to 1
	std::atomic<float>	wow { 0 };
	std::atomic<float>	tempo { 120 };	// of the song, quarters per minute
	std::atomic<float>	beats { 4 };	// quarters in a bar
	std::atomic<int>	latency { -1 };	// samples, or -1 before it is known
	std::atomic<float>	wave[kWave] = {};	// the output, 10000 a second
	std::atomic<unsigned> at { 0 };		// the last one written
};
