// What is where in the window, and what it is for. Everything is in the dots of a window
// of the first size, and grows with it.

#pragma once

#include "Settings.h"

static const float kWidth = 1000;
static const float kHeight = 668;
static const float kLeastScale = 0.8;
static const float kMostScale = 3;

static const float kBarHeight = 42;
static const float kTopY = 46;			// the four panels of the whole voice
static const float kTopHeight = 142;
static const float kOperatorsY = 192;
static const float kOperatorWidth = 332;
static const float kOperatorHeight = 192;
static const float kKeysY = 578;
static const float kKeysHeight = 66;
static const float kTipHeight = 20;
static const float kCellHeight = 20;

enum ItemKind {
	kKnob,		// x, y: the middle, size: the radius
	kCell,		// x, y: the left top, size: the width. A number to drag.
	kMenu,		// as kCell
	kToggle,
	kAction,
	kEnvelope	// four points to drag, height high
};

// What an action does.
enum {
	kDoPrevious = 2000, kDoNext, kDoVoices, kDoFile, kDoPlay, kDoCredits, kDoAlgorithm,
	kDoMore, kDoOpenScale, kDoOpenKeys, kDoStandard, kDoClose
};

struct Item {
	ItemKind	kind;
	int			id;			// in the panels of the operators, of the operator
	const char*	label;
	float		x;
	float		y;
	float		size;
	const char*	tip;
	float		height;
};

static const Item kBarItems[] = {
	{ kAction, kDoPrevious, "", 86, 11, 24, "The voice before this one in the bank.", 0 },
	{ kAction, kDoVoices, "", 114, 11, 300,
		"Choose another voice. The .syx files in MediaWerks/Presets/Dexed are here too.",
		0 },
	{ kAction, kDoNext, "", 418, 11, 24, "The next voice in the bank.", 0 },
	{ kAction, kDoFile, "Voice", 450, 11, 64,
		"Begin a new voice, name it, keep it in the bank, open and save .syx files.", 0 },
	{ kAction, kDoPlay, "Playing and tuning", 522, 11, 136,
		"Pitch bend, portamento, what the wheels do, and scales.", 0 },
	{ kToggle, kMono, "Mono", 666, 11, 52,
		"One note at a time. Of the keys that are down, the highest is heard.", 0 },
	{ kMenu, kEngine, "", 724, 11, 90,
		"Mark I is closest to a DX7. Modern is cleaner. OPL is the sound of old sound "
		"cards.", 0 },
	{ kAction, kDoCredits, "?", 968, 11, 24, "Who made this.", 0 },
};

static const Item kVoiceItems[] = {
	{ kAction, kDoAlgorithm, "", 14, 66, 160,
		"How the operators are connected. The lowest ones are heard, the ones above "
		"change their sound.", 96 },
	{ kKnob, kFeedback, "Feedback", 212, 98, 15,
		"How much one operator, the one with the line around it, changes itself.", 0 },
	{ kToggle, kKeySync, "Key sync", 184, 142, 58,
		"Each note starts its waves at the same place.", 0 },

	{ kMenu, kLfoWave, "", 262, 68, 88, "The shape of the slow wave.", 0 },
	{ kToggle, kLfoSync, "Key sync", 356, 68, 62, "The slow wave starts with each note.",
		0 },
	{ kKnob, kLfoSpeed, "Speed", 282, 126, 14, "How fast the slow wave is.", 0 },
	{ kKnob, kLfoDelay, "Delay", 328, 126, 14, "How long after the key it comes in.", 0 },
	{ kKnob, kLfoPitch, "Pitch", 374, 126, 14,
		"How much it moves the pitch. It needs Pitch sens. too.", 0 },
	{ kKnob, kLfoAmp, "Amp", 420, 126, 14,
		"How much it moves the loudness of operators that have an AMS.", 0 },
	{ kKnob, kPitchSens, "Pitch sens.", 466, 126, 14,
		"How far the pitch may move.", 0 },

	{ kEnvelope, kPitchRate1, "", 506, 68, 154,
		"The pitch over time. Drag a point: up and down for the level, sideways for the "
		"rate.", 62 },
	{ kCell, kPitchRate1, "R1", 506, 136, 37, "How fast the pitch goes to level 1.", 0 },
	{ kCell, kPitchRate2, "R2", 545, 136, 37, "How fast it goes to level 2.", 0 },
	{ kCell, kPitchRate3, "R3", 584, 136, 37, "How fast it goes to level 3.", 0 },
	{ kCell, kPitchRate4, "R4", 623, 136, 37,
		"How fast it goes to level 4 when the key is up.", 0 },
	{ kCell, kPitchLevel1, "L1", 506, 159, 37, "50 is the pitch of the key.", 0 },
	{ kCell, kPitchLevel2, "L2", 545, 159, 37, "50 is the pitch of the key.", 0 },
	{ kCell, kPitchLevel3, "L3", 584, 159, 37,
		"Where the pitch stays while the key is down.", 0 },
	{ kCell, kPitchLevel4, "L4", 623, 159, 37, "Where it starts and ends.", 0 },

	{ kKnob, kOutput, "Output", 706, 100, 17, "How loud everything is.", 0 },
	{ kKnob, kCutoff, "Cutoff", 764, 100, 17,
		"A low pass filter behind the voice, which a DX7 does not have.", 0 },
	{ kKnob, kResonance, "Resonance", 822, 100, 17, "How much the filter rings.", 0 },
	{ kKnob, kTune, "Tune", 880, 100, 17, "Up to a semitone down or up.", 0 },
	{ kKnob, kTranspose, "Transpose", 944, 100, 17, "The note of the middle C key.", 0 },
	{ kToggle, kSoftVelocity, "DX7 velocity", 688, 152, 92,
		"The hardest touch counts as 100 instead of 127, as on a DX7.", 0 },
};

// In the panel of an operator.
static const Item kOperatorItems[] = {
	{ kToggle, kOperatorOn, "", 8, 6, 26, "Turns the operator on or off.", 0 },
	{ kAction, kDoMore, "...", 302, 6, 24, "Copy, paste or clear the operator.", 0 },
	{ kEnvelope, kRate1, "", 8, 32, 154,
		"The loudness over time. Drag a point: up and down for the level, sideways for "
		"the rate.", 68 },
	{ kCell, kRate1, "R1", 8, 106, 37, "How fast it goes to level 1.", 0 },
	{ kCell, kRate2, "R2", 47, 106, 37, "How fast it goes to level 2.", 0 },
	{ kCell, kRate3, "R3", 86, 106, 37, "How fast it goes to level 3.", 0 },
	{ kCell, kRate4, "R4", 125, 106, 37,
		"How fast it goes to level 4 when the key is up.", 0 },
	{ kCell, kLevel1, "L1", 8, 129, 37, "The level that the note starts with.", 0 },
	{ kCell, kLevel2, "L2", 47, 129, 37, "The level after that.", 0 },
	{ kCell, kLevel3, "L3", 86, 129, 37, "The level while the key is down.", 0 },
	{ kCell, kLevel4, "L4", 125, 129, 37, "The level at the end.", 0 },
	{ kKnob, kOutLevel, "Level", 192, 66, 16,
		"How loud the operator is, or how much it changes the one below it.", 0 },
	{ kKnob, kCoarse, "Coarse", 235, 66, 13,
		"The pitch in steps: the ratio to the key, or 1, 10, 100 or 1000 Hz.", 0 },
	{ kKnob, kFine, "Fine", 272, 66, 13, "The pitch in between.", 0 },
	{ kKnob, kDetune, "Detune", 309, 66, 13, "A very small change of the pitch.", 0 },
	{ kMenu, kFixed, "", 172, 106, 62,
		"Ratio follows the keys. Fixed stays at one pitch.", 0 },
	{ kCell, kVelocity, "Velocity", 238, 106, 88,
		"How much louder the operator gets with a harder touch.", 0 },
	{ kCell, kAmpSens, "AMS", 172, 129, 62,
		"How much the slow wave and the wheels move the loudness.", 0 },
	{ kCell, kRateScaling, "Rate scaling", 238, 129, 88,
		"How much faster the envelope is for high notes.", 0 },
	{ kCell, kLeftDepth, "Left", 8, 164, 54,
		"How much the level changes below the break point.", 0 },
	{ kMenu, kLeftCurve, "", 64, 164, 54,
		"Whether low notes get quieter or louder, and how suddenly.", 0 },
	{ kCell, kBreakPoint, "Break", 122, 164, 66,
		"The note where the level begins to change.", 0 },
	{ kMenu, kRightCurve, "", 192, 164, 54,
		"Whether high notes get quieter or louder, and how suddenly.", 0 },
	{ kCell, kRightDepth, "Right", 248, 164, 58,
		"How much the level changes above the break point.", 0 },
};

// The sheet with what belongs to playing, over the operators.
static const Item kPlayItems[] = {
	{ kCell, kBendUp, "Up", 40, 254, 70, "How many semitones the pitch wheel goes up.",
		0 },
	{ kCell, kBendDown, "Down", 116, 254, 70,
		"How many semitones the pitch wheel goes down.", 0 },
	{ kCell, kBendStep, "Step", 192, 254, 70,
		"The pitch wheel goes in steps of this many semitones. 0 is smooth.", 0 },
	{ kCell, kPortamento, "Time", 40, 326, 70,
		"How slowly the pitch slides from note to note. 0 is off.", 0 },
	{ kToggle, kGlissando, "Glissando", 116, 326, 84, "It slides in semitones.", 0 },
	{ kToggle, kMpe, "MPE", 40, 398, 70,
		"For keyboards that bend each note by itself. Each note has its own channel.",
		0 },
	{ kCell, kMpeRange, "Bend", 116, 398, 84,
		"How many semitones a note bends with MPE.", 0 },

	{ kCell, kWheelRange, "Range", 440, 254, 80, "How much the wheel does.", 0 },
	{ kToggle, kWheelPitch, "Pitch", 526, 254, 60, "The wheel brings in vibrato.", 0 },
	{ kToggle, kWheelAmp, "Amp", 592, 254, 60, "The wheel brings in tremolo.", 0 },
	{ kToggle, kWheelBias, "EG bias", 658, 254, 70,
		"The wheel makes operators with an AMS louder.", 0 },
	{ kCell, kFootRange, "Range", 440, 282, 80, "How much the foot pedal does.", 0 },
	{ kToggle, kFootPitch, "Pitch", 526, 282, 60, "The pedal brings in vibrato.", 0 },
	{ kToggle, kFootAmp, "Amp", 592, 282, 60, "The pedal brings in tremolo.", 0 },
	{ kToggle, kFootBias, "EG bias", 658, 282, 70,
		"The pedal makes operators with an AMS louder.", 0 },
	{ kCell, kBreathRange, "Range", 440, 310, 80, "How much the breath does.", 0 },
	{ kToggle, kBreathPitch, "Pitch", 526, 310, 60, "The breath brings in vibrato.", 0 },
	{ kToggle, kBreathAmp, "Amp", 592, 310, 60, "The breath brings in tremolo.", 0 },
	{ kToggle, kBreathBias, "EG bias", 658, 310, 70,
		"The breath makes operators with an AMS louder.", 0 },
	{ kCell, kTouchRange, "Range", 440, 338, 80,
		"How much pressing harder on the keys does.", 0 },
	{ kToggle, kTouchPitch, "Pitch", 526, 338, 60, "Pressing brings in vibrato.", 0 },
	{ kToggle, kTouchAmp, "Amp", 592, 338, 60, "Pressing brings in tremolo.", 0 },
	{ kToggle, kTouchBias, "EG bias", 658, 338, 70,
		"Pressing makes operators with an AMS louder.", 0 },

	{ kAction, kDoOpenScale, "Open scale...", 40, 470, 100,
		"A Scala .scl file: which pitches there are in an octave.", 0 },
	{ kAction, kDoOpenKeys, "Open key map...", 146, 470, 110,
		"A .kbm file: which key plays which pitch.", 0 },
	{ kAction, kDoStandard, "Standard tuning", 262, 470, 114,
		"Back to twelve equal semitones.", 0 },
	{ kToggle, kOctaves, "Octaves by the scale", 382, 470, 140,
		"Transposing by octaves goes by the length of the scale.", 0 },
	{ kAction, kDoClose, "Close", 886, 536, 70, "Back to the operators.", 0 },
};
