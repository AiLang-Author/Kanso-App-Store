// Where things are on the board and on a pedal, in dots of a board that is 1000 wide.
// A larger window makes everything on the board larger.

#pragma once

#include "Desk.h"

#include <Rect.h>

#include <vector>

static const float kLeastWidth = 860;
static const float kLeastHeight = 500;
static const float kFirstWidth = 1000;
static const float kFirstHeight = 620;

static const float kBarHeight = 46;
static const float kTipHeight = 22;

static const float kPedalWidth = 270;
static const float kPedalHeight = 180;
static const float kEndWidth = 135;		// of the input and the output
static const float kTitleHeight = 32;
static const float kSide = 20;			// left and right of the controls, for the ports
static const float kRowHeight = 36;		// of menus and switches
static const float kNameHeight = 12;	// above a menu or a knob
static const float kMostRing = 27;		// the radius around the largest knob

struct Place {
	const Control*	control;
	BRect			box;
};

// The controls of a pedal in its frame, and what is left for a tuner or a curve.
std::vector<Place> PlaceControls(const Pedal& pedal, BRect frame, float scale,
	BRect& face);
