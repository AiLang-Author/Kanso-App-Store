/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Medications, their schedules and the doses taken. No kit code: the
 * tests build this file on its own.
 *
 * A day is a whole number of days since 1970-01-01 in the local calendar.
 * A time is seconds since the epoch, as time() gives it. Masses and
 * volumes are the nanograms and nanolitres of DoseMath.h.
 */
#ifndef PEPTIDE_DOSE_TRACKER_H
#define PEPTIDE_DOSE_TRACKER_H

#include <cstdint>
#include <string>
#include <vector>

#include "DoseMath.h"

namespace dose {

// One mixed vial and one dose from it, as the calculator worked it out.
struct Mix {
	int32_t		syringe;
	int64_t		vialNg;
	int64_t		waterNl;
	int64_t		doseNg;
};

enum Repeat {
	kEveryDay = 0,
	kEveryNDays = 1,
	kOnWeekdays = 2
};

constexpr int32_t kMaxTimesPerDay = 6;
constexpr int32_t kMaxEveryDays = 365;
// Bit 0 is Monday, bit 6 Sunday.
constexpr int32_t kAllWeekdays = 0x7f;
constexpr int32_t kMaxStock = 1000;
constexpr int32_t kDefaultWarnDays = 3;
constexpr int32_t kMaxWarnDays = 90;
// How far ahead RunsOutDay looks.
constexpr int64_t kLookAheadDays = 3650;

enum MedKind {
	// A vial of powder mixed with water: the dose and the draw come from
	// the calculator, and the vial is used up by mass.
	kVialMed = 0,
	// Pills, capsules, drops and the like: so many of one thing per dose
	// ("2 x 500 mg capsule"), and a supply counted in those things.
	kCountMed = 1,
	// Insulin by units, from a pen or with a syringe. The dose is fixed or
	// asked each time; the supply is the units left in the pen or vial.
	kInsulinMed = 2
};

// Amounts of pills and insulin units are kept in hundredths, so half a
// tablet is 50 and 7.5 units is 750.
constexpr int64_t kAmountScale = 100;
constexpr int64_t kMaxAmount = 100000 * kAmountScale;
// The insulin device is a pen when mix.syringe is kPenDevice.
constexpr int32_t kPenDevice = -1;
constexpr int32_t kDefaultUnitsPerMl = 100;

enum ReadingTag {
	kTagOther = 0,
	kTagFasting = 1,
	kTagBeforeMeal = 2,
	kTagAfterMeal = 3,
	kTagBedtime = 4,
	// A continuous sensor's reading, from an import.
	kTagSensor = 5,
	kTagCount = 6
};

// Glucose is kept in tenths of mg/dL; 1 mmol/L is 18.0182 mg/dL.
constexpr int32_t kMaxGlucoseDeci = 9999;
constexpr int32_t kDefaultLowDeci = 700;
constexpr int32_t kDefaultHighDeci = 1800;

// One peptide of a blend and how much of it the vial holds. A vial of one
// peptide has no parts.
struct Part {
	std::string	name;
	int64_t		ng;
};

struct Med {
	int64_t		id;
	std::string	name;
	int32_t		kind;
	Mix			mix;			// kVialMed
	std::vector<Part> parts;	// kVialMed blend; the ng add up to vialNg
	// kCountMed: what one of them is ("500 mg capsule").
	std::string	doseLabel;
	// kCountMed and kInsulinMed, in hundredths: pills or units per dose,
	// and pills or units on hand at vialTime.
	int64_t		amount;
	int64_t		supply;
	// kInsulinMed: units per mL (U-100 is 100), and whether Take dose asks
	// the units each time. With askAmount, amount is the usual dose.
	int32_t		unitsPerMl;
	bool		askAmount;
	// Unopened vials, pens or bottles besides the one in use. A stock vial
	// is the same as the vial in use; a pen or bottle holds perContainer
	// (hundredths of units or pills).
	int32_t		stock;
	int64_t		perContainer;
	// Warn this many days before the medication runs out, counting the
	// stock. 0 is no warning.
	int32_t		warnDays;
	int32_t		repeat;
	int32_t		everyDays;		// kEveryNDays
	int32_t		weekdays;		// kOnWeekdays
	int32_t		timesPerDay;
	// Times of day in minutes after midnight, earliest first. When there
	// are any, there are timesPerDay of them.
	std::vector<int32_t> times;
	int64_t		startDay;
	// The last day of the cycle, or -1 for no end. After it no doses are
	// due.
	int64_t		endDay;
	// When the vial in use was mixed, or the supply counted. Doses from
	// then on come out of it.
	int64_t		vialTime;
	bool		active;
};

struct Dose {
	int64_t		id;
	int64_t		medId;
	int64_t		time;
	int64_t		doseNg;		// kVialMed, else 0
	int64_t		drawNl;		// kVialMed and kInsulinMed, else 0
	int64_t		amount;		// kCountMed and kInsulinMed, hundredths
};

struct Reading {
	int64_t		id;
	int64_t		time;
	int32_t		deciMgDl;
	int32_t		tag;
	std::string	note;
};

struct Book {
	std::vector<Med>		meds;
	std::vector<Dose>		doses;
	std::vector<Reading>	readings;
	int64_t					nextId;
};

// Calendar days, proleptic Gregorian.
int64_t DayFromCivil(int64_t year, int32_t month, int32_t day);
void CivilFromDay(int64_t dayNumber, int64_t& year, int32_t& month,
	int32_t& day);
// 0 Monday ... 6 Sunday.
int32_t Weekday(int64_t dayNumber);
// The local calendar day a time falls on.
int64_t LocalDay(int64_t time);
// The time local midnight starts dayNumber.
int64_t LocalMidnight(int64_t dayNumber);
// Periods for the Schedule and Readings tabs: 0 day, 1 week from Monday,
// 2 calendar month.
enum PeriodKind {
	kPeriodDay = 0,
	kPeriodWeek = 1,
	kPeriodMonth = 2
};
// The first day of the period dayNumber is in.
int64_t PeriodStart(int32_t period, int64_t dayNumber);
// The first day of the period steps periods after the one starting at
// firstDay.
int64_t PeriodMove(int32_t period, int64_t firstDay, int32_t steps);
// The day after the period starting at firstDay.
int64_t PeriodEnd(int32_t period, int64_t firstDay);
// Reads a local time: "2026-12-28 07:30", or "07:30" for that time on
// today. The answer is Unix seconds.
bool ParseLocalTime(const char* text, int64_t today, int64_t& time);

// Reads "2026-12-28". Refuses anything else.
bool ParseDay(const char* text, int64_t& dayNumber);
// Writes "2026-12-28".
void FormatDay(int64_t dayNumber, char* buffer, size_t size);

// Reads a blend as people write it, mg after each name:
// "CJC-1295 5, Ipamorelin 5". Empty text is no blend. Refuses a part
// without an amount or with an amount of 0.
bool ParseParts(const char* text, std::vector<Part>& parts);
// Writes parts back in that form.
std::string FormatParts(const std::vector<Part>& parts);
// The parts as one database field, and back. Names lose tabs and
// newlines; nothing else changes.
std::string EncodeParts(const std::vector<Part>& parts);
std::vector<Part> DecodeParts(const std::string& text);
// The ng of a part in one dose of the whole blend.
int64_t PartDoseNg(const Med& med, const Part& part);
// The sum of the parts.
int64_t PartsNg(const std::vector<Part>& parts);

// The draw for one dose of a mix.
int64_t DrawNlFor(const Mix& mix);
// The volume of an amount of insulin, in hundredths of units.
int64_t InsulinNl(int64_t amount, int32_t unitsPerMl);

// Reads times of day: "08:00, 21:00" or "8, 21:30". Empty text is no
// times. Refuses more than kMaxTimesPerDay, a repeat, or a bad time.
bool ParseTimes(const char* text, std::vector<int32_t>& times);
// Writes "08:00, 21:00".
std::string FormatTimes(const std::vector<int32_t>& times);
// "8:00" -> "08:00": a minute of the day as text.
void FormatMinute(int32_t minute, char* buffer, size_t size);

// Doses due on a day: 0 when the medication is off, has not started, its
// cycle has ended, or the day is not one of its days.
int32_t DosesOn(const Med& med, int64_t dayNumber);

struct Totals {
	int64_t		doses;
	int64_t		ng;
	int64_t		nl;
};

// Scheduled doses from fromDay up to, not including, toDay.
Totals Scheduled(const Med& med, int64_t fromDay, int64_t toDay);
// Doses taken of a medication on a day.
int32_t TakenOn(const Book& book, int64_t medId, int64_t dayNumber);
// Peptide left in the vial in use: the vial less every dose since it was
// mixed. Never below 0. kVialMed only.
int64_t VialLeftNg(const Book& book, const Med& med);
// Pills or units left of the supply: the supply less every dose since it
// was counted. Never below 0. kCountMed and kInsulinMed.
int64_t SupplyLeft(const Book& book, const Med& med);
// Doses left: of the vial for kVialMed, of the supply otherwise.
int64_t DosesLeft(const Book& book, const Med& med);
// The first day the vial or supply cannot cover every dose due, at the
// schedule's pace, counting only the doses still due today. -1 when the
// medication is off or the supply outlasts kLookAheadDays.
int64_t RunsOutDay(const Book& book, const Med& med, int64_t today);
// Doses in one unopened vial, pen or bottle of the stock.
int64_t DosesPerContainer(const Med& med);
// Doses left counting the stock: the one in use and every unopened one.
int64_t DosesLeftWithStock(const Book& book, const Med& med);
// As RunsOutDay, counting the stock.
int64_t StockRunsOutDay(const Book& book, const Med& med, int64_t today);
// Whether the app knows how much of it there is: a vial always, pills and
// insulin once a supply or a stock has been entered.
bool SupplyKnown(const Med& med);
// Whether it runs out, stock and all, within warnDays of today.
bool IsRunningLow(const Book& book, const Med& med, int64_t today);
// Starts the next container: a vial mixed, a pen or a bottle opened, now.
// Takes one from the stock when there is one. Pills left in the old
// bottle still count; an insulin pen's last units do not. A pen whose
// size is not known keeps the supply as it is.
void OpenNewContainer(const Book& book, Med& med, int64_t now);

Med* FindMed(Book& book, int64_t id);
const Med* FindMed(const Book& book, int64_t id);
// Adds a vial medication with a schedule of once a day from today.
Med& AddVialMed(Book& book, const std::string& name, const Mix& mix,
	int64_t now);
// Adds a counted medication, one a dose, once a day from today, with no
// supply.
Med& AddCountMed(Book& book, const std::string& name,
	const std::string& doseLabel, int64_t now);
// Adds insulin, U-100 from a pen, the units asked each time.
Med& AddInsulinMed(Book& book, const std::string& name, int64_t now);
void RemoveMed(Book& book, int64_t id);
// Records a dose of the medication's current mix or amount at time now.
Dose& AddDose(Book& book, const Med& med, int64_t now);
// Records a dose of a given amount, in hundredths: kCountMed and
// kInsulinMed.
Dose& AddDoseOf(Book& book, const Med& med, int64_t amount, int64_t now);
void RemoveDose(Book& book, int64_t id);

// Reads glucose in mg/dL ("104") or mmol/L ("5.8") into tenths of mg/dL.
bool ParseGlucose(const char* text, bool mmol, int32_t& deciMgDl);
// Writes glucose as "104" or "5.8".
void FormatGlucose(int32_t deciMgDl, bool mmol, char* buffer, size_t size);
const char* TagName(int32_t tag);

Reading& AddReading(Book& book, int64_t time, int32_t deciMgDl,
	int32_t tag, const std::string& note);
void RemoveReading(Book& book, int64_t id);

struct ReadingStats {
	int64_t		count;
	int64_t		sumDeci;
	int32_t		minDeci;
	int32_t		maxDeci;
	int64_t		below;
	int64_t		inRange;
	int64_t		above;
};

// Readings from fromTime up to, not including, toTime, against the range
// lowDeci..highDeci, both ends in range.
ReadingStats StatsBetween(const Book& book, int64_t fromTime, int64_t toTime,
	int32_t lowDeci, int32_t highDeci);
// The average in tenths of mg/dL, rounded; 0 for no readings.
int32_t AverageDeci(const ReadingStats& stats);

// Every dose and reading as CSV, oldest first: time, what, name, amount,
// unit, tag, note. Text fields are quoted when they need it.
std::string ExportCsv(const Book& book, bool mmol);
// One CSV field, quoted when it holds a comma, quote or line break.
std::string CsvField(const std::string& text);

}	// namespace dose

#endif	// PEPTIDE_DOSE_TRACKER_H
