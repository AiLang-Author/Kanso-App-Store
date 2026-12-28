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
// One dose of a medication: "10 units (250 mcg)" for a vial, its label
// for any other.
void AppendMedDose(BString& text, const dose::Med& med);
// For a blend, ": 200 mcg CJC-1295 + 200 mcg Ipamorelin", the share of
// doseNg each part has. Nothing for a single peptide.
void AppendParts(BString& text, const dose::Med& med, int64_t doseNg);
// "5 mg in 2 mL, 250 mcg = 10 units on Insulin U-100, 1 mL (100 units)".
void AppendMixSummary(BString& text, const dose::Mix& mix);
// "Every day", "Every 3 days", "Mon, Wed, Fri", then " (2 a day)".
void AppendRepeat(BString& text, const dose::Med& med);

#endif	// PEPTIDE_DOSE_FORMAT_H
