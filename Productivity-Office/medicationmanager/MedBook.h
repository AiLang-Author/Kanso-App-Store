/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * The medications and doses the tabs show, and the one place that changes
 * them. Each change goes to the database at once. When the database
 * refuses it, the book is read back from the database, so the window never
 * shows a change that was not saved.
 */
#ifndef PEPTIDE_DOSE_MED_BOOK_H
#define PEPTIDE_DOSE_MED_BOOK_H

#include <string>

#include "Tracker.h"
#include "TrackerStore.h"

namespace dose {

class MedBook {
public:
			bool		Open(const char* path, std::string& error);
			bool		IsOpen() const { return fStore.IsOpen(); }
			const Book&	Data() const { return fBook; }

			bool		AddVialMed(const std::string& name, const Mix& mix,
							int64_t now, int64_t& id, std::string& error);
			bool		AddCountMed(const std::string& name,
							const std::string& doseLabel, int64_t now,
							int64_t& id, std::string& error);
			bool		AddInsulinMed(const std::string& name, int64_t now,
							int64_t& id, std::string& error);
			bool		UpdateMed(const Med& med, std::string& error);
			bool		RemoveMed(int64_t id, std::string& error);
			bool		TakeDose(int64_t medId, int64_t now,
							std::string& error);
			// A dose of a given amount, in hundredths: pills or units.
			bool		TakeDoseOf(int64_t medId, int64_t amount,
							int64_t now, std::string& error);
			bool		RemoveDose(int64_t id, std::string& error);
			bool		AddReading(int64_t time, int32_t deciMgDl,
							int32_t tag, const std::string& note,
							std::string& error);
			bool		RemoveReading(int64_t id, std::string& error);
			// Adds imported readings, giving each an id. All or none.
			bool		AddReadings(std::vector<Reading> readings,
							std::string& error);

private:
			bool		_Reload(bool saved);

			Book		fBook;
			TrackerStore fStore;
};

}	// namespace dose

#endif	// PEPTIDE_DOSE_MED_BOOK_H
