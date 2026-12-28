/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Text for amounts, days and doses, shared by every tab.
 */
#ifndef PEPTIDE_DOSE_FORMAT_H
#define PEPTIDE_DOSE_FORMAT_H

#include <String.h>

#include "DoseMath.h"
#include "Tracker.h"

// "250 mcg" under 1 mg, "2.5 mg" from 1 mg up.
void AppendMass(BString& text, int64_t ng);
// "0.1 mL".
void AppendMl(BString& text, int64_t nl);
// As the syringe reads it: "10 units", or "0.1 mL" on one marked in mL.
void AppendReading(BString& text, const dose::Syringe& syringe, int64_t nl);
// "Mon 2026-12-28".
void AppendDay(BString& text, int64_t dayNumber);
// "Mon 2026-12-28 08:30", local time.
void AppendTime(BString& text, int64_t time);
// An amount in hundredths: 50 is "0.5", 200 is "2".
void AppendAmount(BString& text, int64_t amount);
// One dose of a medication: "10 units (250 mcg)" for a vial,
// "2 x 500 mg capsule" for pills, "6 units" or "units asked each time"
// for insulin.
void AppendMedDose(BString& text, const dose::Med& med);
// One recorded dose, as the log shows it.
void AppendTakenDose(BString& text, const dose::Med& med,
	const dose::Dose& dose);
// For insulin drawn with a syringe: " = 0.06 mL, 6 units on Insulin U-100,
// 0.3 mL". Nothing for a pen.
void AppendInsulinDraw(BString& text, const dose::Med& med, int64_t amount);
// "Pen" or the syringe's name.
const char* DeviceName(const dose::Med& med);
// For a blend, ": 200 mcg CJC-1295 + 200 mcg Ipamorelin", the share of
// doseNg each part has. Nothing for a single peptide.
void AppendParts(BString& text, const dose::Med& med, int64_t doseNg);
// "5 mg in 2 mL, 250 mcg = 10 units on Insulin U-100, 1 mL (100 units)".
void AppendMixSummary(BString& text, const dose::Mix& mix);
// "vial", "pen" or "bottle", with "s" for any count but 1.
const char* ContainerName(const dose::Med& med, int64_t count);
// "CJC-1295: runs out Thu 2027-01-21, in 2 days. No vials in stock." for
// a medication running low.
void AppendLowLine(BString& text, const dose::Book& book,
	const dose::Med& med, int64_t today);
// "Every day", "Every 3 days", "Mon, Wed, Fri", then " (2 a day)" or
// " at 08:00, 21:00".
void AppendRepeat(BString& text, const dose::Med& med);

#endif	// PEPTIDE_DOSE_FORMAT_H
