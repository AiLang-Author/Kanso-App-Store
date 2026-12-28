/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * The tracker's SQLite database: one file with a meds table and a doses
 * table. The window keeps the whole Book in memory and writes each change
 * through here as it happens, one statement each. No kit code: the tests
 * build this file on its own.
 */
#ifndef PEPTIDE_DOSE_TRACKER_STORE_H
#define PEPTIDE_DOSE_TRACKER_STORE_H

#include <string>

#include "Tracker.h"

struct sqlite3;

namespace dose {

class TrackerStore {
public:
						TrackerStore();
						~TrackerStore();

	// Opens or creates the database and its tables.
			bool		Open(const char* path, std::string& error);
			void		Close();
			bool		IsOpen() const { return fDb != NULL; }

	// Replaces book with what the database holds.
			bool		Load(Book& book, std::string& error);
	// Inserts the medication, or updates it in place. Its doses stay.
			bool		SaveMed(const Med& med, std::string& error);
	// Deletes the medication and, by the foreign key, its doses.
			bool		DeleteMed(int64_t id, std::string& error);
			bool		SaveDose(const Dose& dose, std::string& error);
			bool		DeleteDose(int64_t id, std::string& error);
			bool		SaveReading(const Reading& reading,
							std::string& error);
			bool		DeleteReading(int64_t id, std::string& error);
	// Saves many readings in one transaction: all of them or none.
			bool		SaveReadings(const std::vector<Reading>& readings,
							std::string& error);

private:
			bool		_Exec(const char* sql, std::string& error);
			bool		_CreateTables(std::string& error);
			bool		_Upgrade(int version, std::string& error);
			bool		_LoadMeds(Book& book, std::string& error);
			bool		_LoadDoses(Book& book, std::string& error);
			bool		_LoadReadings(Book& book, std::string& error);
			bool		_DeleteById(const char* sql, int64_t id,
							std::string& error);
			void		_Fail(const char* what, std::string& error) const;

			sqlite3*	fDb;
};

}	// namespace dose

#endif	// PEPTIDE_DOSE_TRACKER_STORE_H
