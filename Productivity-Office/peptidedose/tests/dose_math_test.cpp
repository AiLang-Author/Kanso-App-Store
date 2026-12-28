/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Checks DoseMath against hand-worked examples. Build and run with
 * tests/run_tests.sh.
 */
#include "../DoseMath.h"

#include <cstdio>
#include <cstring>

using namespace dose;

static int sFailures = 0;


static void
CheckInt(const char* what, int64_t got, int64_t want)
{
	if (got == want)
		return;
	printf("FAIL %s: got %lld, want %lld\n", what,
		static_cast<long long>(got), static_cast<long long>(want));
	sFailures++;
}


static void
CheckText(const char* what, const char* got, const char* want)
{
	if (strcmp(got, want) == 0)
		return;
	printf("FAIL %s: got \"%s\", want \"%s\"\n", what, got, want);
	sFailures++;
}


static int64_t
Parse(const char* text, int32_t decimals)
{
	int64_t value = -1;
	if (!ParseFixed(text, decimals, kMaxMassNg, value))
		return -1;
	return value;
}


static void
TestParse()
{
	CheckInt("parse 5 mg", Parse("5", 6), 5000000);
	CheckInt("parse 2.5", Parse("2.5", 3), 2500);
	CheckInt("parse .25", Parse(".25", 3), 250);
	CheckInt("parse comma", Parse("0,5", 3), 500);
	CheckInt("parse spaces", Parse("  12 ", 0), 12);
	CheckInt("parse round up", Parse("1.0005", 3), 1001);
	CheckInt("parse round down", Parse("1.0004", 3), 1000);
	CheckInt("parse empty", Parse("", 3), -1);
	CheckInt("parse point only", Parse(".", 3), -1);
	CheckInt("parse minus", Parse("-1", 3), -1);
	CheckInt("parse two points", Parse("1.2.3", 3), -1);
	CheckInt("parse letters", Parse("1e3", 3), -1);
	CheckInt("parse inner space", Parse("1 2", 3), -1);
	CheckInt("parse over limit", Parse("1001", 6), -1);
	CheckInt("parse at limit", Parse("1000", 6), kMaxMassNg);
	CheckInt("parse huge", Parse("99999999999999999999", 0), -1);
}


static void
TestFormat()
{
	char text[64];
	FormatFixed(2500, 3, text, sizeof(text));
	CheckText("format 2.5", text, "2.5");
	FormatFixed(3000, 3, text, sizeof(text));
	CheckText("format 3", text, "3");
	FormatFixed(1005, 3, text, sizeof(text));
	CheckText("format 1.005", text, "1.005");
	FormatFixed(50, 3, text, sizeof(text));
	CheckText("format 0.05", text, "0.05");
}


static void
TestCommonMix()
{
	// 5 mg vial, 2 mL water, 250 mcg dose on a U-100 1 mL syringe:
	// 2.5 mg/mL, 250 mcg is 0.1 mL, which is 10 units.
	Input input = {};
	input.mode = kSolveDraw;
	input.syringe = 2;
	input.vialNg = 5 * kNgPerMg;
	input.waterNl = 2 * kNlPerMl;
	input.doseNg = 250 * kNgPerMcg;
	Result r = Solve(input);
	CheckInt("common problem", r.problem, kNoProblem);
	CheckInt("common draw", r.drawNl, 100000);
	CheckInt("common concentration", r.concentrationNgPerMl,
		2500 * kNgPerMcg);
	CheckInt("common doses", r.dosesPerVial, 20);
	CheckInt("common leftover", r.leftoverNg, 0);
	CheckInt("common fills", r.waterFills, 2);
	CheckInt("common rest", r.waterRestNl, 0);
	CheckInt("common draws", r.draws, 1);
	CheckInt("common off mark", r.offMark, 0);
	CheckInt("common too small", r.tooSmall, 0);
	// A mark on this syringe is 2 units, 0.02 mL: 50 mcg.
	CheckInt("common per mark", r.ngPerMark, 50 * kNgPerMcg);

	char text[64];
	FormatOnSyringe(kSyringes[2], r.drawNl, text, sizeof(text));
	CheckText("common on syringe", text, "10 units");
	FormatOnSyringe(kSyringes[4], r.drawNl, text, sizeof(text));
	CheckText("common on tuberculin", text, "0.1 mL");
	FormatOnSyringe(kSyringes[3], r.drawNl, text, sizeof(text));
	CheckText("common on U-40", text, "4 units");
}


static void
TestOffMark()
{
	// 10 mg in 3 mL, 333 mcg: 0.0999 mL, 9.99 units. U-100 0.3 mL has
	// 1-unit marks; the nearest is 10 units, which holds 333.33 mcg.
	Input input = {};
	input.mode = kSolveDraw;
	input.syringe = 0;
	input.vialNg = 10 * kNgPerMg;
	input.waterNl = 3 * kNlPerMl;
	input.doseNg = 333 * kNgPerMcg;
	Result r = Solve(input);
	CheckInt("offmark draw", r.drawNl, 99900);
	CheckInt("offmark flag", r.offMark, 1);
	CheckInt("offmark mark", r.markDrawNl, 100000);
	CheckInt("offmark mark dose", r.markDoseNg, 333333);
	CheckInt("offmark doses", r.dosesPerVial, 30);
	CheckInt("offmark leftover", r.leftoverNg, 10 * kNgPerMcg);
	CheckInt("offmark fills", r.waterFills, 10);
	CheckInt("offmark rest", r.waterRestNl, 0);
}


static void
TestTooBig()
{
	// 5 mg in 2 mL, 2 mg dose: 0.8 mL. The 0.3 mL syringe needs 3 draws
	// of 0.2667 mL; the nearest mark is 27 units.
	Input input = {};
	input.mode = kSolveDraw;
	input.syringe = 0;
	input.vialNg = 5 * kNgPerMg;
	input.waterNl = 2 * kNlPerMl;
	input.doseNg = 2 * kNgPerMg;
	Result r = Solve(input);
	CheckInt("toobig draw", r.drawNl, 800000);
	CheckInt("toobig draws", r.draws, 3);
	CheckInt("toobig per draw", r.perDrawNl, 266667);
	CheckInt("toobig mark", r.markDrawNl, 270000);
}


static void
TestTooSmall()
{
	// 10 mg in 1 mL, 10 mcg: 0.001 mL, a tenth of a unit. Ten 1-unit marks
	// is 0.1 mL; that takes 100 mL of water, the largest accepted.
	Input input = {};
	input.mode = kSolveDraw;
	input.syringe = 1;
	input.vialNg = 10 * kNgPerMg;
	input.waterNl = 1 * kNlPerMl;
	input.doseNg = 10 * kNgPerMcg;
	Result r = Solve(input);
	CheckInt("toosmall draw", r.drawNl, 1000);
	CheckInt("toosmall flag", r.tooSmall, 1);
	CheckInt("toosmall suggest", r.suggestWaterNl, 100 * kNlPerMl);

	// 2 mg in 1 mL, 20 mcg: 0.01 mL is one unit. Ten units: 10 mL water.
	input.vialNg = 2 * kNgPerMg;
	input.doseNg = 20 * kNgPerMcg;
	r = Solve(input);
	CheckInt("toosmall2 flag", r.tooSmall, 1);
	CheckInt("toosmall2 suggest", r.suggestWaterNl, 10 * kNlPerMl);
}


static void
TestSolveWater()
{
	// 5 mg vial, 250 mcg should be 10 units (0.1 mL): add 2 mL.
	Input input = {};
	input.mode = kSolveWater;
	input.syringe = 2;
	input.vialNg = 5 * kNgPerMg;
	input.doseNg = 250 * kNgPerMcg;
	input.targetNl = 100000;
	Result r = Solve(input);
	CheckInt("water problem", r.problem, kNoProblem);
	CheckInt("water amount", r.waterNl, 2 * kNlPerMl);
	CheckInt("water draw", r.drawNl, 100000);

	// 5 mg, 1 mcg as 50 units: 250 mL of water, over the limit.
	input.doseNg = 1 * kNgPerMcg;
	input.targetNl = 500000;
	r = Solve(input);
	CheckInt("water too much", r.problem, kWaterTooMuch);
}


static void
TestMixRatio()
{
	// One U-100 unit is 0.01 mL; a U-40 unit is 0.025 mL.
	CheckInt("unit U-100", UnitNl(kSyringes[2]), 10000);
	CheckInt("unit U-40", UnitNl(kSyringes[3]), 25000);
	CheckInt("unit tuberculin", UnitNl(kSyringes[4]), 10000);
	// 5 mg in 2 mL: one U-100 unit holds 25 mcg.
	CheckInt("ratio 5mg 2mL", MulDivRound(5 * kNgPerMg,
		UnitNl(kSyringes[2]), 2 * kNlPerMl), 25 * kNgPerMcg);
	// 10 mg in 1 mL on U-40: one unit holds 250 mcg.
	CheckInt("ratio 10mg 1mL U-40", MulDivRound(10 * kNgPerMg,
		UnitNl(kSyringes[3]), 1 * kNlPerMl), 250 * kNgPerMcg);
	CheckInt("mix rows", kMixWaterCount, 8);
	for (int32_t i = 1; i < kMixWaterCount; i++) {
		if (kMixWaterNl[i] <= kMixWaterNl[i - 1])
			CheckInt("mix rows ascend", i, -1);
	}
}


static void
TestSolveStrength()
{
	// 5 mg vial, each U-100 unit should hold 25 mcg: 2 mL of water.
	Input input = {};
	input.mode = kSolveStrength;
	input.syringe = 2;
	input.vialNg = 5 * kNgPerMg;
	input.doseNg = 250 * kNgPerMcg;
	input.ngPerUnit = 25 * kNgPerMcg;
	Result r = Solve(input);
	CheckInt("strength problem", r.problem, kNoProblem);
	CheckInt("strength water", r.waterNl, 2 * kNlPerMl);
	CheckInt("strength draw", r.drawNl, 100000);

	// 10 mg, 100 mcg per unit: 1 mL. On U-40, 100 mcg per unit: 2.5 mL.
	input.vialNg = 10 * kNgPerMg;
	input.ngPerUnit = 100 * kNgPerMcg;
	CheckInt("strength 10mg", Solve(input).waterNl, 1 * kNlPerMl);
	input.syringe = 3;
	CheckInt("strength U-40", Solve(input).waterNl, 2500000);

	// Tuberculin: 0.01 mL holds 50 mcg of a 5 mg vial: 1 mL.
	input.syringe = 4;
	input.vialNg = 5 * kNgPerMg;
	input.ngPerUnit = 50 * kNgPerMcg;
	CheckInt("strength tuberculin", Solve(input).waterNl, 1 * kNlPerMl);

	// More per unit than the vial holds: under one unit of water.
	input.ngPerUnit = 6 * kNgPerMg;
	CheckInt("strength too little", Solve(input).problem, kWaterTooLittle);
	// 1 ng per unit of 1000 mg: far over 100 mL.
	input.vialNg = kMaxMassNg;
	input.ngPerUnit = 1;
	input.doseNg = 1;
	CheckInt("strength too much", Solve(input).problem, kWaterTooMuch);
	input.ngPerUnit = 0;
	CheckInt("strength zero", Solve(input).problem, kZeroInput);
}


static void
TestProblems()
{
	Input input = {};
	input.mode = kSolveDraw;
	input.syringe = 2;
	input.vialNg = 5 * kNgPerMg;
	input.waterNl = 2 * kNlPerMl;
	input.doseNg = 6 * kNgPerMg;
	CheckInt("dose over vial", Solve(input).problem, kDoseOverVial);
	input.doseNg = 0;
	CheckInt("zero dose", Solve(input).problem, kZeroInput);
	input.doseNg = 1;
	input.waterNl = 0;
	CheckInt("zero water", Solve(input).problem, kZeroInput);
	input.waterNl = 1;
	input.syringe = kSyringeCount;
	CheckInt("bad syringe", Solve(input).problem, kZeroInput);
}


static void
TestLimits()
{
	// Largest inputs: products stay inside int64_t.
	Input input = {};
	input.mode = kSolveDraw;
	input.syringe = 6;
	input.vialNg = kMaxMassNg;
	input.waterNl = kMaxVolumeNl;
	input.doseNg = kMaxMassNg;
	Result r = Solve(input);
	CheckInt("limit draw", r.drawNl, kMaxVolumeNl);
	CheckInt("limit draws", r.draws, 20);

	// Smallest water the text accepts (1 microlitre) with the largest vial.
	input.waterNl = 1000;
	input.doseNg = 1;
	r = Solve(input);
	CheckInt("limit concentration", r.concentrationNgPerMl,
		kMaxMassNg * 1000);
}


int
main()
{
	TestParse();
	TestFormat();
	TestCommonMix();
	TestOffMark();
	TestTooBig();
	TestTooSmall();
	TestSolveWater();
	TestMixRatio();
	TestSolveStrength();
	TestProblems();
	TestLimits();
	if (sFailures != 0) {
		printf("%d failures\n", sFailures);
		return 1;
	}
	printf("PASS: dose math\n");
	return 0;
}
