/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Reconstitution and syringe arithmetic for Medication Manager. No kit code:
 * the tests build this file on its own.
 *
 * Every quantity is a whole number in a fixed unit for its whole life:
 * masses in nanograms, volumes in nanolitres. Text is parsed into those
 * units once and formatted from them once. The input limits keep every
 * product below 10^18, inside int64_t.
 */
#ifndef PEPTIDE_DOSE_MATH_H
#define PEPTIDE_DOSE_MATH_H

#include <cstddef>
#include <cstdint>

namespace dose {

constexpr int64_t kNgPerMcg = 1000;
constexpr int64_t kNgPerMg = 1000000;
constexpr int64_t kNlPerMl = 1000000;

// Largest accepted inputs: a 1000 mg vial and 100 mL of water.
constexpr int64_t kMaxMassNg = 1000 * kNgPerMg;
constexpr int64_t kMaxVolumeNl = 100 * kNlPerMl;

struct Syringe {
	const char*	name;
	// Insulin units per mL: 100 for U-100, 40 for U-40. 0 for a syringe
	// marked in mL.
	int64_t		unitsPerMl;
	int64_t		capacityNl;
	// Distance between two marks on the barrel.
	int64_t		markNl;
	// Every this many marks carries a number.
	int64_t		labelEvery;
};

extern const Syringe kSyringes[];
extern const int32_t kSyringeCount;

// Reads a plain decimal like "2", "2.5" or ".25" as value * 10^decimals,
// rounding half up past that many digits. Refuses signs, exponents,
// empty text and values over limit. Leading and trailing spaces are fine.
bool ParseFixed(const char* text, int32_t decimals, int64_t limit,
	int64_t& value);

// Writes value / 10^decimals with trailing zeros removed: 2500 with
// decimals 3 is "2.5". Negative values are not used.
void FormatFixed(int64_t value, int32_t decimals, char* buffer,
	size_t size);

// (a * b) / c rounded half up. All three are non-negative, c > 0, and
// a * b stays below 2^63 under the input limits.
int64_t MulDivRound(int64_t a, int64_t b, int64_t c);

// Volume that holds doseNg after vialNg is dissolved in waterNl.
int64_t DrawNl(int64_t vialNg, int64_t waterNl, int64_t doseNg);

// Water that makes doseNg take up drawNl.
int64_t WaterForDrawNl(int64_t vialNg, int64_t doseNg, int64_t drawNl);

// Peptide per mL of the mixed vial, in nanograms.
int64_t ConcentrationNgPerMl(int64_t vialNg, int64_t waterNl);

// The mark nearest to volumeNl, as a volume.
int64_t NearestMarkNl(const Syringe& syringe, int64_t volumeNl);

// The volume of one unit on an insulin syringe (10 microlitres on U-100,
// 25 on U-40), or of 0.01 mL on a syringe marked in mL. The mix ratio is
// what this volume holds.
int64_t UnitNl(const Syringe& syringe);

// Water amounts the mix ratio table lists, in nanolitres, smallest first.
extern const int64_t kMixWaterNl[];
extern const int32_t kMixWaterCount;

// Water that makes one UnitNl of the mixed vial hold ngPerUnit.
int64_t WaterForStrengthNl(const Syringe& syringe, int64_t vialNg,
	int64_t ngPerUnit);

// Formats a volume as the syringe reads it: "25 units" on an insulin
// syringe, "0.25 mL" on one marked in mL.
void FormatOnSyringe(const Syringe& syringe, int64_t volumeNl,
	char* buffer, size_t size);

enum Mode {
	kSolveDraw = 0,		// water given: how much to draw
	kSolveWater = 1,	// draw given: how much water to add
	kSolveStrength = 2	// mass per unit given: how much water to add
};

struct Input {
	Mode		mode;
	int32_t		syringe;
	int64_t		vialNg;
	int64_t		waterNl;	// kSolveDraw
	int64_t		doseNg;
	int64_t		targetNl;	// kSolveWater
	int64_t		ngPerUnit;	// kSolveStrength: what one UnitNl holds
};

enum Problem {
	kNoProblem = 0,
	kDoseOverVial,		// the dose is more than the whole vial
	kWaterTooMuch,		// the water asked for is over kMaxVolumeNl
	kWaterTooLittle,	// kSolveStrength: less water than one unit
	kZeroInput
};

struct Result {
	Problem		problem;
	int64_t		waterNl;
	int64_t		drawNl;
	int64_t		concentrationNgPerMl;
	int64_t		ngPerMark;
	int64_t		dosesPerVial;
	int64_t		leftoverNg;
	// Full syringes of water and what remains, to measure the water with
	// the chosen syringe.
	int64_t		waterFills;
	int64_t		waterRestNl;
	// Draws needed when one syringe does not hold the dose.
	int64_t		draws;
	int64_t		perDrawNl;
	// The dose falls between marks: the nearest mark and what it holds.
	bool		offMark;
	int64_t		markDrawNl;
	int64_t		markDoseNg;
	// Under two marks: too small to measure. suggestWaterNl puts the
	// dose at ten marks (or half the syringe when that is smaller).
	bool		tooSmall;
	int64_t		suggestWaterNl;
};

Result Solve(const Input& input);

}	// namespace dose

#endif	// PEPTIDE_DOSE_MATH_H
