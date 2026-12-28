// What is where in the window, and what it is for. The bar with the settings of the
// whole equalizer is at the top, the graph takes what is left, and the panel with the
// chosen band is at the bottom.

#pragma once

#include "Settings.h"

static const float kLeastWidth = 900;
static const float kLeastHeight = 480;
static const float kFirstHeight = 620;

static const float kBarHeight = 46;
static const float kPanelHeight = 186;
static const float kTipHeight = 22;

enum ItemKind {
	kKnob,		// x, y: the middle, size: the radius
	kToggle,	// x, y: the left top, size: the width
	kMenu,		// as kToggle
	kAction,	// as kToggle
	kCell,		// in the bar, a number to drag
	kCellMenu,
	kCellToggle
};

// What an action does, and the menus that are no setting.
enum {
	kDoPrevious = 1000, kDoNext, kDoSolo, kDoSideSolo, kDoRemove, kDoDynamic, kDoLearn,
	kDoSpectrum, kDoCredits
};

struct Item {
	ItemKind	kind;
	int			id;			// of the band in the panel
	const char*	label;
	float		x;
	float		y;
	float		size;
	const char*	tip;
	bool		dynamic;	// only means something for a dynamic band
};

static const float kButtonHeight = 26;

static const Item kBarItems[] = {
	{ kCellToggle, kBypass, "Power", 6, 0, 46,
		"Turns the whole equalizer on or off.", false },
	{ kCellMenu, kStructure, "Structure", 150, 0, 112,
		"How the filters are worked out. Matched, Mixed and Zero Phase come closest to "
		"analog filters, with a delay.", false },
	{ kCellMenu, kDoSpectrum, "Spectrum", 264, 0, 84,
		"What the graph shows behind the curves.", false },
	{ kCellToggle, kExternalSide, "Side-chain", 350, 0, 70,
		"Dynamic bands listen to the side-chain input instead of the sound itself.",
		false },
	{ kCell, kLookahead, "Lookahead", 422, 0, 70,
		"Lets dynamic bands hear the sound this much earlier, with a delay.", false },
	{ kCell, kGainScale, "Gain scale", 494, 0, 70,
		"Scales the gains of all bands together.", false },
	{ kCellToggle, kStaticGain, "SGC", 566, 0, 44,
		"Static gain compensation: undoes the loudness of the curve by a rule of thumb. "
		"It does not change the dynamics.", false },
	{ kCellToggle, kAutoGain, "AGC", 612, 0, 44,
		"Automatic gain compensation: keeps the output as loud as the input. It changes "
		"the dynamics.", false },
	{ kCellToggle, kPhaseFlip, "Phase", 658, 0, 48,
		"Turns the output upside down.", false },
	{ kCellMenu, kOutStereo, "Output", 708, 0, 70,
		"Which part of the output is heard.", false },
	{ kCell, kOutGain, "Output gain", 780, 0, 82, "The gain of the output.", false },
	{ kAction, kDoCredits, "?", 868, 10, 26, "Who made this.", false },
};

static const Item kBandItems[] = {
	{ kAction, kDoPrevious, "◀", 10, 12, 26, "The band before this one.", false },
	{ kAction, kDoNext, "▶", 96, 12, 26, "The next band.", false },
	{ kToggle, kStatus, "On", 128, 12, 36, "Turns the band on or off.", false },
	{ kAction, kDoSolo, "Solo", 168, 12, 44, "Only lets this band be heard.", false },
	{ kMenu, kType, "", 10, 46, 112, "The kind of filter.", false },
	{ kMenu, kOrder, "", 126, 46, 86,
		"How steep the filter is. A steeper one changes more suddenly.", false },
	{ kMenu, kPlace, "", 10, 80, 112,
		"Which part of the sound the band works on.", false },
	{ kAction, kDoRemove, "Remove", 126, 80, 86, "Takes the band away.", false },
	{ kAction, kDoDynamic, "Dynamic", 10, 116, 98,
		"The gain of the band follows how loud the sound is.", false },
	{ kToggle, kDynamicBypass, "Bypass", 112, 116, 100,
		"The band stays at its gain, and does not follow the sound.", true },
	{ kAction, kDoLearn, "Learn", 10, 150, 58,
		"Finds the threshold and the knee from the sound. They stay when this is turned "
		"off.", true },
	{ kToggle, kRelative, "Relative", 72, 150, 70,
		"The threshold goes with the loudness of the whole sound.", true },
	{ kToggle, kSwap, "Swap", 146, 150, 66,
		"Listens to the other side: right instead of left, side instead of mid.", true },

	{ kKnob, kFreq, "Frequency", 256, 50, 21, "Where the band is.", false },
	{ kKnob, kGain, "Gain", 330, 50, 21, "How much louder the band makes it.", false },
	{ kKnob, kQ, "Q", 404, 50, 21, "The higher, the narrower.", false },
	{ kKnob, kTargetGain, "Target gain", 496, 50, 21,
		"Where the gain goes when the sound is over the threshold.", true },
	{ kKnob, kThreshold, "Threshold", 574, 50, 21,
		"How loud the sound has to be for the gain to move.", true },
	{ kKnob, kKnee, "Knee", 652, 50, 21,
		"How softly it starts around the threshold.", true },
	{ kKnob, kAttack, "Attack", 730, 50, 21,
		"How fast the gain goes to the target.", true },
	{ kKnob, kRelease, "Release", 808, 50, 21, "How fast the gain goes back.", true },

	{ kToggle, kLink, "Link", 226, 112, 58,
		"Listens to the same notes that the band works on.", true },
	{ kAction, kDoSideSolo, "Solo", 226, 146, 58,
		"Only lets the part that the band listens to be heard.", true },
	{ kMenu, kSideType, "", 290, 112, 78,
		"The filter in front of what the band listens to.", true },
	{ kMenu, kSideOrder, "", 290, 146, 78, "How steep that filter is.", true },
	{ kKnob, kSideFreq, "Listens at", 412, 138, 21,
		"Which notes the band listens to.", true },
	{ kKnob, kSideQ, "Listens Q", 496, 138, 21,
		"The higher, the fewer notes it listens to.", true },
	{ kKnob, kRmsLength, "RMS length", 574, 138, 21,
		"Over how long the loudness is measured.", true },
	{ kKnob, kRmsMix, "RMS mix", 652, 138, 21,
		"From peaks to the mean loudness.", true },
	{ kKnob, kSmooth, "Smooth", 730, 138, 21,
		"How smoothly the gain moves.", true },
};
