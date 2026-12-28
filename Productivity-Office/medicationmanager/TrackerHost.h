/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * What the Medications, Schedule and Log tabs need from the window that
 * holds them.
 */
#ifndef PEPTIDE_DOSE_TRACKER_HOST_H
#define PEPTIDE_DOSE_TRACKER_HOST_H

#include <String.h>

#include <string>

#include "MedBook.h"

class TrackerHost {
public:
	virtual					~TrackerHost() {}

	virtual	dose::MedBook&	Meds() = 0;
	// The vial, water, dose and syringe in the Calculator tab now. False,
	// with the reason in problem, when the calculator has no answer.
	virtual	bool			CalculatorMix(dose::Mix& mix,
								BString& problem) = 0;
	// Records a dose of the medication now. Insulin that asks its units
	// asks them first, in a small window.
	virtual	void			TakeDose(int64_t medId) = 0;
	// The book changed: every tab shows it again.
	virtual	void			BookChanged() = 0;
	// Tells the user a change was not saved, and why.
	virtual	void			ShowError(const char* what,
								const std::string& error) = 0;
};

#endif	// PEPTIDE_DOSE_TRACKER_HOST_H
