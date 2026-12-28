/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Checks the tracker's calendar and schedule arithmetic. Runs in UTC so
 * local days are fixed. Build and run with tests/run_tests.sh.
 */
#include "../Tracker.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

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


// Noon UTC on a day: the time a dose is taken in these tests.
static int64_t
Noon(int64_t dayNumber)
{
	return dayNumber * 86400 + 12 * 3600;
}


static void
TestCalendar()
{
	CheckInt("epoch", DayFromCivil(1970, 1, 1), 0);
	CheckInt("2026-12-28", DayFromCivil(2026, 12, 28), 20815);
	CheckInt("leap day", DayFromCivil(2028, 2, 29) + 1,
		DayFromCivil(2028, 3, 1));
	CheckInt("year 2100 not leap", DayFromCivil(2100, 3, 1)
		- DayFromCivil(2100, 2, 28), 1);
	int64_t year;
	int32_t month;
	int32_t day;
	CivilFromDay(20815, year, month, day);
	CheckInt("civil year", year, 2026);
	CheckInt("civil month", month, 12);
	CheckInt("civil day", day, 28);
	// Round trip over 60 years.
	for (int64_t d = 0; d < 366 * 60; d += 17) {
		CivilFromDay(d, year, month, day);
		if (DayFromCivil(year, month, day) != d)
			CheckInt("round trip", d, -1);
	}
	CheckInt("thursday", Weekday(0), 3);
	// 2026-12-28 is a Monday.
	CheckInt("monday", Weekday(20815), 0);
	CheckInt("sunday", Weekday(20814), 6);

	int64_t parsed = -1;
	CheckInt("parse ok", ParseDay("2026-12-28", parsed), 1);
	CheckInt("parse value", parsed, 20815);
	CheckInt("parse feb 30", ParseDay("2026-02-30", parsed), 0);
	CheckInt("parse junk", ParseDay("2026-12-28x", parsed), 0);
	CheckInt("parse empty", ParseDay("", parsed), 0);
	char text[32];
	FormatDay(20815, text, sizeof(text));
	CheckText("format day", text, "2026-12-28");

	CheckInt("local day", LocalDay(Noon(20815)), 20815);
	CheckInt("local midnight", LocalMidnight(20815), 20815 * 86400LL);
}


static Mix
FiveMgMix()
{
	// 5 mg in 2 mL, 250 mcg, U-100 1 mL: 10 units a dose, 20 doses.
	Mix mix = {};
	mix.syringe = 2;
	mix.vialNg = 5 * kNgPerMg;
	mix.waterNl = 2 * kNlPerMl;
	mix.doseNg = 250 * kNgPerMcg;
	return mix;
}


static void
TestSchedule()
{
	const int64_t monday = 20815;
	Book book = {};
	Med& med = AddVialMed(book, "BPC", FiveMgMix(), Noon(monday));
	const int64_t id = med.id;
	CheckInt("starts today", med.startDay, monday);
	CheckInt("daily", DosesOn(med, monday), 1);
	CheckInt("before start", DosesOn(med, monday - 1), 0);

	med.timesPerDay = 2;
	Totals week = Scheduled(med, monday, monday + 7);
	CheckInt("week doses", week.doses, 14);
	CheckInt("week ng", week.ng, 14 * 250 * kNgPerMcg);
	CheckInt("week nl", week.nl, 14 * 100000);

	med.timesPerDay = 1;
	med.repeat = kEveryNDays;
	med.everyDays = 3;
	CheckInt("every 3 day 0", DosesOn(med, monday), 1);
	CheckInt("every 3 day 1", DosesOn(med, monday + 1), 0);
	CheckInt("every 3 day 3", DosesOn(med, monday + 3), 1);
	CheckInt("every 3 week", Scheduled(med, monday, monday + 7).doses, 3);

	// Monday, Wednesday, Friday.
	med.repeat = kOnWeekdays;
	med.weekdays = 1 | 4 | 16;
	CheckInt("mwf monday", DosesOn(med, monday), 1);
	CheckInt("mwf tuesday", DosesOn(med, monday + 1), 0);
	CheckInt("mwf week", Scheduled(med, monday, monday + 7).doses, 3);

	// A 60-day cycle from Monday: day 59 is the last.
	med.repeat = kEveryDay;
	med.endDay = monday + 59;
	CheckInt("cycle last day", DosesOn(med, monday + 59), 1);
	CheckInt("cycle over", DosesOn(med, monday + 60), 0);
	CheckInt("cycle doses", Scheduled(med, monday, monday + 400).doses, 60);
	med.endDay = -1;

	med.active = false;
	CheckInt("paused", DosesOn(med, monday), 0);
	CheckInt("paused runs out", RunsOutDay(book, med, monday), -1);
	(void)id;
}


static void
TestVial()
{
	const int64_t monday = 20815;
	Book book = {};
	AddVialMed(book, "BPC", FiveMgMix(), Noon(monday) - 3600);
	Med* med = FindMed(book, 1);
	CheckInt("find", med != NULL, 1);
	CheckInt("full vial", VialLeftNg(book, *med), 5 * kNgPerMg);
	CheckInt("full doses", DosesLeft(book, *med), 20);
	// 20 doses once a day from Monday: the 21st day, 20 days on, is short.
	CheckInt("runs out", RunsOutDay(book, *med, monday), monday + 20);

	Dose& first = AddDose(book, *med, Noon(monday));
	CheckInt("dose draw", first.drawNl, 100000);
	CheckInt("taken today", TakenOn(book, 1, monday), 1);
	CheckInt("left after one", DosesLeft(book, *FindMed(book, 1)), 19);
	// Today's dose is taken; 19 cover Tuesday on, so day 20 is short.
	CheckInt("runs out after one", RunsOutDay(book, *FindMed(book, 1),
		monday), monday + 20);

	// A new vial mixed after that dose starts full again.
	FindMed(book, 1)->vialTime = Noon(monday) + 60;
	CheckInt("new vial", DosesLeft(book, *FindMed(book, 1)), 20);
	// A cycle that ends before the vial does: it never runs short.
	FindMed(book, 1)->endDay = monday + 10;
	CheckInt("cycle outlasted", RunsOutDay(book, *FindMed(book, 1), monday),
		-1);
	FindMed(book, 1)->endDay = -1;

	const int64_t doseId = book.doses[0].id;
	RemoveDose(book, doseId);
	CheckInt("dose removed", book.doses.size(), 0);
}


static void
TestCounted()
{
	const int64_t monday = 20815;
	Book book = {};
	Med& med = AddCountMed(book, "Vitamin D", "1 capsule, 2000 IU",
		Noon(monday) - 60);
	med.supply = 3;
	med.timesPerDay = 2;
	const int64_t id = med.id;
	CheckInt("counted left", DosesLeft(book, med), 3);
	// Two today, one tomorrow, then short on Tuesday's second dose.
	CheckInt("counted runs out", RunsOutDay(book, med, monday), monday + 1);
	AddDose(book, *FindMed(book, id), Noon(monday));
	CheckInt("counted after dose", DosesLeft(book, *FindMed(book, id)), 2);
	CheckInt("counted dose ng", book.doses[0].doseNg, 0);
	CheckInt("counted week", Scheduled(*FindMed(book, id), monday,
		monday + 7).ng, 0);

	// A second medication and its removal take its doses with it.
	AddVialMed(book, "TB", FiveMgMix(), Noon(monday));
	AddDose(book, book.meds.back(), Noon(monday));
	CheckInt("two doses", book.doses.size(), 2);
	RemoveMed(book, id);
	CheckInt("one med", book.meds.size(), 1);
	CheckInt("one dose", book.doses.size(), 1);
	CheckInt("ids distinct", book.meds[0].id != book.doses[0].id, 1);
}


static void
TestParts()
{
	std::vector<Part> parts;
	CheckInt("blend parses", ParseParts("CJC-1295 5, Ipamorelin 5", parts), 1);
	CheckInt("blend count", parts.size(), 2);
	if (parts.size() == 2) {
		CheckText("blend name", parts[0].name.c_str(), "CJC-1295");
		CheckInt("blend mg", parts[1].ng, 5 * kNgPerMg);
	}
	CheckInt("blend sum", PartsNg(parts), 10 * kNgPerMg);
	CheckText("blend format", FormatParts(parts).c_str(),
		"CJC-1295 5, Ipamorelin 5");
	std::vector<Part> back = DecodeParts(EncodeParts(parts));
	CheckText("blend round trip", FormatParts(back).c_str(),
		"CJC-1295 5, Ipamorelin 5");

	CheckInt("blend mg suffix", ParseParts("A 2.5mg, B 2.5 mg", parts), 1);
	CheckInt("blend mg suffix sum", PartsNg(parts), 5 * kNgPerMg);
	CheckInt("blend empty", ParseParts("  ", parts), 1);
	CheckInt("blend empty count", parts.size(), 0);
	CheckInt("blend no amount", ParseParts("CJC-1295", parts), 0);
	CheckInt("blend zero", ParseParts("A 0, B 5", parts), 0);
	CheckInt("blend trailing comma", ParseParts("A 5,", parts), 0);

	// 10 mg blend in 2 mL, 400 mcg a dose: 8 units, 200 mcg of each.
	Book book = {};
	Mix mix = {};
	mix.syringe = 2;
	mix.vialNg = 10 * kNgPerMg;
	mix.waterNl = 2 * kNlPerMl;
	mix.doseNg = 400 * kNgPerMcg;
	Med& med = AddVialMed(book, "CJC + Ipa", mix, 0);
	ParseParts("CJC-1295 5, Ipamorelin 5", med.parts);
	CheckInt("blend draw", DrawNlFor(med.mix), 80000);
	CheckInt("blend part dose", PartDoseNg(med, med.parts[0]),
		200 * kNgPerMcg);
	CheckInt("blend doses", DosesLeft(book, med), 25);
}


int
main()
{
	setenv("TZ", "UTC", 1);
	tzset();
	TestCalendar();
	TestSchedule();
	TestVial();
	TestCounted();
	TestParts();
	if (sFailures != 0) {
		printf("%d failures\n", sFailures);
		return 1;
	}
	printf("PASS: tracker\n");
	return 0;
}
