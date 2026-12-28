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

constexpr int32_t kMaxTimesPerDay = 4;
constexpr int32_t kMaxEveryDays = 365;
// Bit 0 is Monday, bit 6 Sunday.
constexpr int32_t kAllWeekdays = 0x7f;
// How far ahead RunsOutDay looks.
constexpr int64_t kLookAheadDays = 3650;

enum MedKind {
	// A vial of powder mixed with water: the dose and the draw come from
	// the calculator, and the vial is used up by mass.
	kVialMed = 0,
	// Any other medication: the dose is a label ("1 tablet, 50 mg") and
	// the supply is a count of doses.
	kCountMed = 1
};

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
	std::string	doseLabel;		// kCountMed
	int64_t		supply;			// kCountMed: doses on hand at vialTime
	int32_t		repeat;
	int32_t		everyDays;		// kEveryNDays
	int32_t		weekdays;		// kOnWeekdays
	int32_t		timesPerDay;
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
	int64_t		drawNl;		// kVialMed, else 0
};

struct Book {
	std::vector<Med>	meds;
	std::vector<Dose>	doses;
	int64_t				nextId;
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
// Doses left: of the vial for kVialMed, of the supply for kCountMed.
int64_t DosesLeft(const Book& book, const Med& med);
// The first day the vial or supply cannot cover every dose due, at the
// schedule's pace, counting only the doses still due today. -1 when the
// medication is off or the supply outlasts kLookAheadDays.
int64_t RunsOutDay(const Book& book, const Med& med, int64_t today);

Med* FindMed(Book& book, int64_t id);
const Med* FindMed(const Book& book, int64_t id);
// Adds a vial medication with a schedule of once a day from today.
Med& AddVialMed(Book& book, const std::string& name, const Mix& mix,
	int64_t now);
// Adds a counted medication, once a day from today, with no supply.
Med& AddCountMed(Book& book, const std::string& name,
	const std::string& doseLabel, int64_t now);
void RemoveMed(Book& book, int64_t id);
// Records a dose of the medication's current mix at time now.
Dose& AddDose(Book& book, const Med& med, int64_t now);
void RemoveDose(Book& book, int64_t id);

}	// namespace dose

#endif	// PEPTIDE_DOSE_TRACKER_H
