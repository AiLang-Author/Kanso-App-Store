#include "Layout.h"

#include <algorithm>

// Rows of at most so many, with the same number in each as far as that goes.
static void
PlaceRows(std::vector<Place>& places, const std::vector<const Control*>& controls,
	BRect box, int most)
{
	if (controls.empty())
		return;
	const int count = (int)controls.size();
	const int rows = (count + most - 1) / most;
	const float height = box.Height() / rows;
	int next = 0;
	for (int row = 0; row < rows; row++) {
		const int here = (count - next + rows - row - 1) / (rows - row);
		const float width = box.Width() / here;
		for (int i = 0; i < here; i++)
			places.push_back({ controls[(size_t)next++], BRect(box.left + i * width,
				box.top + row * height, box.left + (i + 1) * width,
				box.top + (row + 1) * height) });
	}
}

std::vector<Place>
PlaceControls(const Pedal& pedal, BRect frame, float scale, BRect& face)
{
	BRect inner(frame.left + kSide * scale, frame.top + kTitleHeight * scale,
		frame.right - kSide * scale, frame.bottom - 8 * scale);
	std::vector<const Control*> knobs;
	std::vector<const Control*> others;
	for (const Control& control : pedal.controls)
		(control.kind == Control::kKnob ? knobs : others).push_back(&control);

	face = BRect();
	if (pedal.face != Pedal::kPlain) {
		face = inner;
		if (pedal.face == Pedal::kMidi)
			face.bottom = inner.bottom - kRowHeight * scale;
		else if (pedal.face == Pedal::kLevels)
			face.bottom = inner.top + inner.Height() * 0.4f;
		inner.top = face.bottom + (pedal.face == Pedal::kLevels ? 4 * scale : 0);
	}

	std::vector<Place> places;
	const int inRow = others.size() == 4 ? 2 : 3;
	const float otherHeight = (float)((others.size() + inRow - 1) / inRow) * kRowHeight
		* scale;
	BRect box = inner;
	if (!knobs.empty()) {
		box.bottom = inner.bottom - otherHeight;
		PlaceRows(places, knobs, box, knobs.size() > 8 ? 5 : 4);
		box.top = box.bottom;
		box.bottom = inner.bottom;
	} else if (pedal.face == Pedal::kPlain) {
		box.top = (inner.top + inner.bottom - otherHeight) / 2;
		box.bottom = box.top + otherHeight;
	}
	PlaceRows(places, others, box, inRow);
	return places;
}
