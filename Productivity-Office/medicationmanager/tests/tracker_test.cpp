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
	med.supply = 3 * kAmountScale;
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

	// Half a tablet twice a day from a bottle of 10: 20 doses, 10 days.
	Book halves = {};
	Med& half = AddCountMed(halves, "Half", "10 mg tablet", Noon(monday) - 60);
	half.amount = 50;
	half.supply = 10 * kAmountScale;
	half.timesPerDay = 2;
	CheckInt("half doses", DosesLeft(halves, half), 20);
	CheckInt("half runs out", RunsOutDay(halves, half, monday), monday + 10);
	Dose& taken = AddDose(halves, half, Noon(monday));
	CheckInt("half dose amount", taken.amount, 50);
	CheckInt("half supply left", SupplyLeft(halves, *FindMed(halves, 1)),
		950);
}


static void
TestStock()
{
	const int64_t monday = 20815;
	Book book = {};
	// 20 doses a vial, once a day, 2 more vials in stock: 60 doses.
	Med& vial = AddVialMed(book, "BPC", FiveMgMix(), Noon(monday) - 60);
	CheckInt("warn default", vial.warnDays, 3);
	CheckInt("no stock", DosesLeftWithStock(book, vial), 20);
	vial.stock = 2;
	CheckInt("per vial", DosesPerContainer(vial), 20);
	CheckInt("with stock", DosesLeftWithStock(book, vial), 60);
	CheckInt("stock runs out", StockRunsOutDay(book, vial, monday),
		monday + 60);
	CheckInt("not low", IsRunningLow(book, vial, monday), 0);
	// It runs short 60 days from today: a 60-day warning is due, 59 not.
	vial.warnDays = 60;
	CheckInt("low at 60 days", IsRunningLow(book, vial, monday), 1);
	vial.warnDays = 59;
	CheckInt("not low at 59 days", IsRunningLow(book, vial, monday), 0);
	vial.warnDays = 0;
	CheckInt("warning off", IsRunningLow(book, vial, monday + 59), 0);
	vial.warnDays = 3;
	vial.endDay = monday + 30;
	vial.warnDays = 90;
	CheckInt("cycle ends first", IsRunningLow(book, vial, monday), 0);
	vial.endDay = -1;
	OpenNewContainer(book, vial, Noon(monday) + 60);
	CheckInt("stock taken", vial.stock, 1);
	CheckInt("vial time", vial.vialTime, Noon(monday) + 60);

	// Pills: 4 left in the bottle, bottles of 30, 1 a dose.
	Med& pills = AddCountMed(book, "Pills", "tablet", Noon(monday) - 60);
	CheckInt("pills unknown", SupplyKnown(pills), 0);
	CheckInt("unknown not low", IsRunningLow(book, pills, monday), 0);
	pills.supply = 400;
	pills.perContainer = 3000;
	pills.stock = 1;
	CheckInt("pills with stock", DosesLeftWithStock(book, pills), 34);
	OpenNewContainer(book, pills, Noon(monday));
	CheckInt("bottle added", pills.supply, 3400);
	CheckInt("bottle stock", pills.stock, 0);

	// An insulin pen of 300 units replaces the old one.
	Med& pen = AddInsulinMed(book, "Pen", Noon(monday) - 60);
	pen.supply = 1200;
	OpenNewContainer(book, pen, Noon(monday));
	CheckInt("pen size unknown", pen.supply, 1200);
	pen.perContainer = 30000;
	OpenNewContainer(book, pen, Noon(monday));
	CheckInt("new pen", pen.supply, 30000);
}


static void
TestTimes()
{
	std::vector<int32_t> times;
	CheckInt("times parse", ParseTimes("21:00, 8", times), 1);
	CheckInt("times count", times.size(), 2);
	CheckText("times sorted", FormatTimes(times).c_str(), "08:00, 21:00");
	CheckInt("times empty", ParseTimes(" ", times), 1);
	CheckInt("times none", times.size(), 0);
	CheckInt("times 24", ParseTimes("24:00", times), 0);
	CheckInt("times 60", ParseTimes("8:60", times), 0);
	CheckInt("times repeat", ParseTimes("8:00, 08:00", times), 0);
	CheckInt("times junk", ParseTimes("8am", times), 0);
	CheckInt("times sign", ParseTimes("-1", times), 0);
	CheckInt("times seven", ParseTimes("1,2,3,4,5,6,7", times), 0);
	CheckInt("times six", ParseTimes("1,2,3,4,5,6", times), 1);

	// Every 8 hours for 10 days: an antibiotic course.
	const int64_t monday = 20815;
	Book book = {};
	Med& med = AddCountMed(book, "Amoxicillin", "500 mg capsule",
		Noon(monday));
	ParseTimes("06:00, 14:00, 22:00", med.times);
	med.endDay = monday + 9;
	CheckInt("course a day", DosesOn(med, monday), 3);
	CheckInt("course total", Scheduled(med, monday, monday + 30).doses, 30);
}


static void
TestPeriods()
{
	// Monday 2026-12-28 is day 20815.
	const int64_t wednesday = 20817;
	CheckInt("week start", PeriodStart(kPeriodWeek, wednesday), 20815);
	CheckInt("day start", PeriodStart(kPeriodDay, wednesday), wednesday);
	CheckInt("month start", PeriodStart(kPeriodMonth, wednesday),
		DayFromCivil(2026, 12, 1));
	CheckInt("month end", PeriodEnd(kPeriodMonth, DayFromCivil(2026, 12, 1)),
		DayFromCivil(2027, 1, 1));
	CheckInt("month back", PeriodMove(kPeriodMonth, DayFromCivil(2027, 1, 1),
		-13), DayFromCivil(2025, 12, 1));
	CheckInt("week end", PeriodEnd(kPeriodWeek, 20815), 20822);
	int64_t time;
	CheckInt("time today", ParseLocalTime("07:30", 20815, time), 1);
	CheckInt("time today value", time, 20815LL * 86400 + 7 * 3600 + 1800);
	CheckInt("time dated", ParseLocalTime("2026-12-29 21:05", 20815, time), 1);
	CheckInt("time dated value", time, 20816LL * 86400 + 21 * 3600 + 300);
	CheckInt("time junk", ParseLocalTime("soon", 20815, time), 0);
	CheckInt("time bad day", ParseLocalTime("2026-13-01 08:00", 20815, time),
		0);
}


static void
TestInsulin()
{
	const int64_t monday = 20815;
	Book book = {};
	Med& med = AddInsulinMed(book, "Rapid", Noon(monday) - 60);
	CheckInt("insulin pen", med.mix.syringe, kPenDevice);
	CheckInt("insulin asks", med.askAmount, 1);
	CheckInt("insulin U-100", med.unitsPerMl, 100);
	// A 3 mL pen of U-100 holds 300 units.
	med.supply = 300 * kAmountScale;
	med.amount = 6 * kAmountScale;
	Dose& dose = AddDoseOf(book, med, 750, Noon(monday));
	CheckInt("insulin amount", dose.amount, 750);
	// 7.5 units of U-100 is 75 uL.
	CheckInt("insulin draw", dose.drawNl, 75000);
	CheckInt("insulin left", SupplyLeft(book, *FindMed(book, 1)), 29250);
	CheckInt("insulin doses left", DosesLeft(book, *FindMed(book, 1)), 48);
	CheckInt("U-500 volume", InsulinNl(1000, 500), 20000);
}


static void
TestReadings()
{
	int32_t deci;
	CheckInt("mg parse", ParseGlucose("104", false, deci), 1);
	CheckInt("mg value", deci, 1040);
	CheckInt("mmol parse", ParseGlucose("5.8", true, deci), 1);
	CheckInt("mmol value", deci, 1045);
	char text[32];
	FormatGlucose(1045, true, text, sizeof(text));
	CheckText("mmol format", text, "5.8");
	FormatGlucose(1045, false, text, sizeof(text));
	CheckText("mg format", text, "105");
	CheckInt("glucose zero", ParseGlucose("0", false, deci), 0);
	CheckInt("glucose huge", ParseGlucose("1000", false, deci), 0);
	CheckInt("glucose word", ParseGlucose("high", false, deci), 0);

	const int64_t noon = Noon(20815);
	Book book = {};
	AddReading(book, noon, 650, kTagFasting, "");
	AddReading(book, noon + 60, 1200, kTagAfterMeal, "pasta, \"big\"");
	AddReading(book, noon + 120, 2100, kTagBedtime, "");
	AddReading(book, noon + 86400, 1000, kTagOther, "");
	// A reading entered for an earlier time goes in its place.
	AddReading(book, noon - 3600, 900, kTagOther, "");
	CheckInt("reading order", book.readings[0].time, noon - 3600);
	RemoveReading(book, book.readings[0].id);
	ReadingStats stats = StatsBetween(book, noon, noon + 86400,
		kDefaultLowDeci, kDefaultHighDeci);
	CheckInt("stats count", stats.count, 3);
	CheckInt("stats min", stats.minDeci, 650);
	CheckInt("stats max", stats.maxDeci, 2100);
	CheckInt("stats average", AverageDeci(stats), 1317);
	CheckInt("stats below", stats.below, 1);
	CheckInt("stats in", stats.inRange, 1);
	CheckInt("stats above", stats.above, 1);
	CheckInt("stats none", AverageDeci(StatsBetween(book, 0, 1, 700, 1800)),
		0);
	RemoveReading(book, book.readings[0].id);
	CheckInt("reading removed", book.readings.size(), 3);

	CheckText("csv plain", CsvField("abc").c_str(), "abc");
	CheckText("csv quoted", CsvField("a,\"b\"").c_str(), "\"a,\"\"b\"\"\"");
	Med& med = AddInsulinMed(book, "Rapid", noon);
	AddDoseOf(book, med, 450, noon + 30);
	const std::string csv = ExportCsv(book, false);
	CheckText("csv", csv.c_str(),
		"time,what,name,amount,unit,tag,note\n"
		"2026-12-28 12:00,dose,Rapid,4.5,units,,\n"
		"2026-12-28 12:01,glucose,,120,mg/dL,After a meal,"
			"\"pasta, \"\"big\"\"\"\n"
		"2026-12-28 12:02,glucose,,210,mg/dL,Bedtime,\n"
		"2026-12-29 12:00,glucose,,100,mg/dL,Other,\n");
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
	TestStock();
	TestTimes();
	TestPeriods();
	TestInsulin();
	TestReadings();
	if (sFailures != 0) {
		printf("%d failures\n", sFailures);
		return 1;
	}
	printf("PASS: tracker\n");
	return 0;
}
