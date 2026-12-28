#pragma once

#include <cstdint>
#include <memory>
#include <vector>

class AbstractDSP;
struct kiss_fftr_state;

// How the reverb of a short noise dies away: time to the right, pitch upwards.
// Worked out a little at a time, so that the window stays quick.
class Graph {
public:
	Graph();
	~Graph();

	// In dots. Starts again.
	void SetSize(int width, int height);
	// Starts again. The old picture stays until the new one gets there.
	void SetValues(const float* values);
	// Works for about this long. True when the picture changed.
	bool Work(int64_t microseconds);

	int Width() const { return fWidth; }
	int Height() const { return fHeight; }
	// From 0 to 255, the top row first.
	const uint8_t* Pixels() const { return fPixels.data(); }

	// From 0 at the left or the bottom to 1.
	static float PlaceOfTime(float seconds);
	static float PlaceOfPitch(float hertz);

private:
	void Play();
	void Column();

	std::unique_ptr<AbstractDSP>	fDsp;
	kiss_fftr_state*				fTransform;
	std::vector<float>				fNoise[2];
	std::vector<float>				fSilence;
	std::vector<float>				fWindow;
	std::vector<float>				fSound;
	std::vector<uint8_t>			fPixels;
	int								fWidth = 0;
	int								fHeight = 0;
	int								fColumn = 0;
	int								fPlayed = 0;
};
