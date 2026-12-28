/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "DoseMath.h"

#include <cstdio>

namespace dose {

const Syringe kSyringes[] = {
	{ "Insulin U-100, 0.3 mL (30 units)", 100, 300000, 10000, 5 },
	{ "Insulin U-100, 0.5 mL (50 units)", 100, 500000, 10000, 5 },
	{ "Insulin U-100, 1 mL (100 units)", 100, 1000000, 20000, 5 },
	{ "Insulin U-40, 1 mL (40 units)", 40, 1000000, 25000, 5 },
	{ "Tuberculin, 1 mL (0.01 mL marks)", 0, 1000000, 10000, 10 },
	{ "Luer, 3 mL (0.1 mL marks)", 0, 3000000, 100000, 5 },
	{ "Luer, 5 mL (0.2 mL marks)", 0, 5000000, 200000, 5 },
};

const int32_t kSyringeCount
	= static_cast<int32_t>(sizeof(kSyringes) / sizeof(kSyringes[0]));


static int64_t
PowerOfTen(int32_t exponent)
{
	int64_t value = 1;
	for (int32_t i = 0; i < exponent; i++)
		value *= 10;
	return value;
}


bool
ParseFixed(const char* text, int32_t decimals, int64_t limit,
	int64_t& value)
{
	if (text == NULL)
		return false;
	const char* p = text;
	while (*p == ' ' || *p == '\t')
		p++;

	int64_t whole = 0;
	int64_t fraction = 0;
	int32_t fractionDigits = 0;
	bool roundUp = false;
	bool sawDigit = false;
	bool sawPoint = false;
	// Past this the whole part alone is over any limit we use, so stop
	// before the multiplication can overflow.
	const int64_t wholeCap = 1000000000000LL;

	for (; *p != '\0' && *p != ' ' && *p != '\t'; p++) {
		if (*p == '.' || *p == ',') {
			if (sawPoint)
				return false;
			sawPoint = true;
			continue;
		}
		if (*p < '0' || *p > '9')
			return false;
		const int64_t digit = *p - '0';
		sawDigit = true;
		if (!sawPoint) {
			whole = whole * 10 + digit;
			if (whole > wholeCap)
				return false;
		} else if (fractionDigits < decimals) {
			fraction = fraction * 10 + digit;
			fractionDigits++;
		} else if (fractionDigits == decimals) {
			// The first dropped digit decides the rounding.
			roundUp = digit >= 5;
			fractionDigits++;
		}
	}
	while (*p == ' ' || *p == '\t')
		p++;
	if (*p != '\0' || !sawDigit)
		return false;

	int32_t kept = fractionDigits < decimals ? fractionDigits : decimals;
	int64_t result = whole * PowerOfTen(decimals)
		+ fraction * PowerOfTen(decimals - kept);
	if (roundUp)
		result++;
	if (result > limit)
		return false;
	value = result;
	return true;
}


void
FormatFixed(int64_t value, int32_t decimals, char* buffer, size_t size)
{
	const int64_t scale = PowerOfTen(decimals);
	int64_t whole = value / scale;
	int64_t fraction = value % scale;
	if (fraction == 0 || decimals == 0) {
		snprintf(buffer, size, "%lld", static_cast<long long>(whole));
		return;
	}
	int32_t digits = decimals;
	while (fraction % 10 == 0) {
		fraction /= 10;
		digits--;
	}
	snprintf(buffer, size, "%lld.%0*lld", static_cast<long long>(whole),
		static_cast<int>(digits), static_cast<long long>(fraction));
}


int64_t
MulDivRound(int64_t a, int64_t b, int64_t c)
{
	return (a * b + c / 2) / c;
}


int64_t
DrawNl(int64_t vialNg, int64_t waterNl, int64_t doseNg)
{
	return MulDivRound(doseNg, waterNl, vialNg);
}


int64_t
WaterForDrawNl(int64_t vialNg, int64_t doseNg, int64_t drawNl)
{
	return MulDivRound(vialNg, drawNl, doseNg);
}


int64_t
ConcentrationNgPerMl(int64_t vialNg, int64_t waterNl)
{
	return MulDivRound(vialNg, kNlPerMl, waterNl);
}


int64_t
NearestMarkNl(const Syringe& syringe, int64_t volumeNl)
{
	return MulDivRound(volumeNl, 1, syringe.markNl) * syringe.markNl;
}


int64_t
UnitNl(const Syringe& syringe)
{
	if (syringe.unitsPerMl > 0)
		return kNlPerMl / syringe.unitsPerMl;
	return kNlPerMl / 100;
}


int64_t
WaterForStrengthNl(const Syringe& syringe, int64_t vialNg,
	int64_t ngPerUnit)
{
	return MulDivRound(vialNg, UnitNl(syringe), ngPerUnit);
}


const int64_t kMixWaterNl[] = {
	500000, 1000000, 1500000, 2000000, 2500000, 3000000, 4000000, 5000000
};

const int32_t kMixWaterCount
	= static_cast<int32_t>(sizeof(kMixWaterNl) / sizeof(kMixWaterNl[0]));


void
FormatOnSyringe(const Syringe& syringe, int64_t volumeNl, char* buffer,
	size_t size)
{
	char number[32];
	if (syringe.unitsPerMl > 0) {
		// Hundredths of a unit.
		int64_t centiUnits = MulDivRound(volumeNl, syringe.unitsPerMl * 100,
			kNlPerMl);
		FormatFixed(centiUnits, 2, number, sizeof(number));
		snprintf(buffer, size, "%s %s", number,
			centiUnits == 100 ? "unit" : "units");
		return;
	}
	// Thousandths of a mL.
	FormatFixed(MulDivRound(volumeNl, 1, 1000), 3, number, sizeof(number));
	snprintf(buffer, size, "%s mL", number);
}


Result
Solve(const Input& input)
{
	Result result = {};
	if (input.syringe < 0 || input.syringe >= kSyringeCount
		|| input.vialNg <= 0 || input.doseNg <= 0) {
		result.problem = kZeroInput;
		return result;
	}
	const Syringe& syringe = kSyringes[input.syringe];
	if (input.doseNg > input.vialNg) {
		result.problem = kDoseOverVial;
		return result;
	}

	if (input.mode == kSolveWater) {
		if (input.targetNl <= 0) {
			result.problem = kZeroInput;
			return result;
		}
		result.waterNl = WaterForDrawNl(input.vialNg, input.doseNg,
			input.targetNl);
		if (result.waterNl > kMaxVolumeNl) {
			result.problem = kWaterTooMuch;
			return result;
		}
	} else if (input.mode == kSolveStrength) {
		if (input.ngPerUnit <= 0) {
			result.problem = kZeroInput;
			return result;
		}
		result.waterNl = WaterForStrengthNl(syringe, input.vialNg,
			input.ngPerUnit);
		if (result.waterNl > kMaxVolumeNl) {
			result.problem = kWaterTooMuch;
			return result;
		}
		if (result.waterNl < UnitNl(syringe)) {
			result.problem = kWaterTooLittle;
			return result;
		}
	} else {
		if (input.waterNl <= 0) {
			result.problem = kZeroInput;
			return result;
		}
		result.waterNl = input.waterNl;
	}

	const int64_t water = result.waterNl;
	result.drawNl = input.mode == kSolveWater
		? input.targetNl : DrawNl(input.vialNg, water, input.doseNg);
	result.concentrationNgPerMl = ConcentrationNgPerMl(input.vialNg, water);
	result.ngPerMark = MulDivRound(input.vialNg, syringe.markNl, water);
	result.dosesPerVial = input.vialNg / input.doseNg;
	result.leftoverNg = input.vialNg % input.doseNg;

	result.waterFills = water / syringe.capacityNl;
	result.waterRestNl = water % syringe.capacityNl;

	result.draws = (result.drawNl + syringe.capacityNl - 1)
		/ syringe.capacityNl;
	if (result.draws < 1)
		result.draws = 1;
	result.perDrawNl = MulDivRound(result.drawNl, 1, result.draws);

	result.markDrawNl = NearestMarkNl(syringe, result.perDrawNl);
	result.offMark = result.markDrawNl != result.perDrawNl;
	result.markDoseNg = MulDivRound(result.markDrawNl * result.draws,
		input.vialNg, water);

	result.tooSmall = result.drawNl < 2 * syringe.markNl;
	if (result.tooSmall) {
		int64_t target = 10 * syringe.markNl;
		if (target > syringe.capacityNl / 2)
			target = syringe.capacityNl / 2;
		result.suggestWaterNl = WaterForDrawNl(input.vialNg, input.doseNg,
			target);
		if (result.suggestWaterNl > kMaxVolumeNl)
			result.suggestWaterNl = 0;
	}
	return result;
}

}	// namespace dose
