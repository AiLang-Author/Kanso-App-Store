/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "TrackerStore.h"

#include <sqlite3.h>

namespace dose {

// The schema this code writes. A database with a higher version came from
// a newer Peptide Dose and is left alone.
// Version 2 added meds.end_day.
static const int kSchemaVersion = 2;

static const char* kCreateMeds =
	"CREATE TABLE IF NOT EXISTS meds ("
	" id INTEGER PRIMARY KEY,"
	" name TEXT NOT NULL,"
	" kind INTEGER NOT NULL,"
	" syringe INTEGER NOT NULL,"
	" vial_ng INTEGER NOT NULL,"
	" water_nl INTEGER NOT NULL,"
	" dose_ng INTEGER NOT NULL,"
	" dose_label TEXT NOT NULL,"
	" supply INTEGER NOT NULL,"
	" repeat INTEGER NOT NULL,"
	" every_days INTEGER NOT NULL,"
	" weekdays INTEGER NOT NULL,"
	" times_per_day INTEGER NOT NULL,"
	" start_day INTEGER NOT NULL,"
	" vial_time INTEGER NOT NULL,"
	" active INTEGER NOT NULL,"
	" parts TEXT NOT NULL DEFAULT '',"
	" end_day INTEGER NOT NULL DEFAULT -1)";

static const char* kAddEndDay =
	"ALTER TABLE meds ADD COLUMN end_day INTEGER NOT NULL DEFAULT -1";

static const char* kCreateDoses =
	"CREATE TABLE IF NOT EXISTS doses ("
	" id INTEGER PRIMARY KEY,"
	" med_id INTEGER NOT NULL REFERENCES meds(id) ON DELETE CASCADE,"
	" time INTEGER NOT NULL,"
	" dose_ng INTEGER NOT NULL,"
	" draw_nl INTEGER NOT NULL)";

static const char* kCreateDoseIndex =
	"CREATE INDEX IF NOT EXISTS doses_med_time ON doses(med_id, time)";

static const char* kSaveMed =
	"INSERT INTO meds (id, name, kind, syringe, vial_ng, water_nl, dose_ng,"
	" dose_label, supply, repeat, every_days, weekdays, times_per_day,"
	" start_day, vial_time, active, parts, end_day)"
	" VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12, ?13, ?14,"
	" ?15, ?16, ?17, ?18)"
	" ON CONFLICT(id) DO UPDATE SET name = ?2, kind = ?3, syringe = ?4,"
	" vial_ng = ?5, water_nl = ?6, dose_ng = ?7, dose_label = ?8,"
	" supply = ?9, repeat = ?10, every_days = ?11, weekdays = ?12,"
	" times_per_day = ?13, start_day = ?14, vial_time = ?15, active = ?16,"
	" parts = ?17, end_day = ?18";

static const char* kSaveDose =
	"INSERT INTO doses (id, med_id, time, dose_ng, draw_nl)"
	" VALUES (?1, ?2, ?3, ?4, ?5)"
	" ON CONFLICT(id) DO UPDATE SET med_id = ?2, time = ?3, dose_ng = ?4,"
	" draw_nl = ?5";

static const char* kLoadMeds =
	"SELECT id, name, kind, syringe, vial_ng, water_nl, dose_ng, dose_label,"
	" supply, repeat, every_days, weekdays, times_per_day, start_day,"
	" vial_time, active, parts, end_day FROM meds ORDER BY id";

static const char* kLoadDoses =
	"SELECT id, med_id, time, dose_ng, draw_nl FROM doses ORDER BY time, id";


// Text from a column; SQLite gives NULL for an empty value.
static std::string
ColumnText(sqlite3_stmt* statement, int column)
{
	const unsigned char* text = sqlite3_column_text(statement, column);
	return text != NULL ? reinterpret_cast<const char*>(text) : "";
}


TrackerStore::TrackerStore()
	:
	fDb(NULL)
{
}


TrackerStore::~TrackerStore()
{
	Close();
}


void
TrackerStore::_Fail(const char* what, std::string& error) const
{
	error = what;
	if (fDb != NULL) {
		error += ": ";
		error += sqlite3_errmsg(fDb);
	}
}


bool
TrackerStore::_Exec(const char* sql, std::string& error)
{
	char* message = NULL;
	if (sqlite3_exec(fDb, sql, NULL, NULL, &message) == SQLITE_OK)
		return true;
	error = message != NULL ? message : "database error";
	sqlite3_free(message);
	return false;
}


bool
TrackerStore::Open(const char* path, std::string& error)
{
	Close();
	if (sqlite3_open_v2(path, &fDb, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
			NULL) != SQLITE_OK) {
		_Fail("Cannot open the database", error);
		Close();
		return false;
	}
	// Another copy of the app may hold the file for a moment.
	sqlite3_busy_timeout(fDb, 2000);
	if (!_Exec("PRAGMA foreign_keys = ON", error) || !_CreateTables(error)) {
		Close();
		return false;
	}
	return true;
}


void
TrackerStore::Close()
{
	if (fDb == NULL)
		return;
	sqlite3_close(fDb);
	fDb = NULL;
}


bool
TrackerStore::_CreateTables(std::string& error)
{
	sqlite3_stmt* statement = NULL;
	if (sqlite3_prepare_v2(fDb, "PRAGMA user_version", -1, &statement, NULL)
			!= SQLITE_OK) {
		_Fail("Cannot read the database version", error);
		return false;
	}
	int version = 0;
	if (sqlite3_step(statement) == SQLITE_ROW)
		version = sqlite3_column_int(statement, 0);
	sqlite3_finalize(statement);
	if (version > kSchemaVersion) {
		error = "The database was written by a newer Peptide Dose.";
		return false;
	}

	// A version 1 database gains the end_day column; a new one is created
	// with it.
	if (!_Exec("BEGIN", error))
		return false;
	if (version == 1 && !_Exec(kAddEndDay, error)) {
		std::string rollbackError;
		_Exec("ROLLBACK", rollbackError);
		return false;
	}
	if (!_Exec(kCreateMeds, error) || !_Exec(kCreateDoses, error)
		|| !_Exec(kCreateDoseIndex, error)
		|| !_Exec("PRAGMA user_version = 2", error)) {
		std::string rollbackError;
		_Exec("ROLLBACK", rollbackError);
		return false;
	}
	return _Exec("COMMIT", error);
}


bool
TrackerStore::_LoadMeds(Book& book, std::string& error)
{
	sqlite3_stmt* statement = NULL;
	if (sqlite3_prepare_v2(fDb, kLoadMeds, -1, &statement, NULL)
			!= SQLITE_OK) {
		_Fail("Cannot read the medications", error);
		return false;
	}
	int status;
	while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
		Med med = {};
		med.id = sqlite3_column_int64(statement, 0);
		med.name = ColumnText(statement, 1);
		med.kind = sqlite3_column_int(statement, 2);
		med.mix.syringe = sqlite3_column_int(statement, 3);
		med.mix.vialNg = sqlite3_column_int64(statement, 4);
		med.mix.waterNl = sqlite3_column_int64(statement, 5);
		med.mix.doseNg = sqlite3_column_int64(statement, 6);
		med.doseLabel = ColumnText(statement, 7);
		med.supply = sqlite3_column_int64(statement, 8);
		med.repeat = sqlite3_column_int(statement, 9);
		med.everyDays = sqlite3_column_int(statement, 10);
		med.weekdays = sqlite3_column_int(statement, 11);
		med.timesPerDay = sqlite3_column_int(statement, 12);
		med.startDay = sqlite3_column_int64(statement, 13);
		med.vialTime = sqlite3_column_int64(statement, 14);
		med.active = sqlite3_column_int(statement, 15) != 0;
		med.parts = DecodeParts(ColumnText(statement, 16));
		med.endDay = sqlite3_column_int64(statement, 17);
		if (med.mix.syringe < 0 || med.mix.syringe >= kSyringeCount)
			med.mix.syringe = 0;
		book.meds.push_back(med);
		if (med.id >= book.nextId)
			book.nextId = med.id + 1;
	}
	sqlite3_finalize(statement);
	if (status != SQLITE_DONE) {
		_Fail("Cannot read the medications", error);
		return false;
	}
	return true;
}


bool
TrackerStore::_LoadDoses(Book& book, std::string& error)
{
	sqlite3_stmt* statement = NULL;
	if (sqlite3_prepare_v2(fDb, kLoadDoses, -1, &statement, NULL)
			!= SQLITE_OK) {
		_Fail("Cannot read the doses", error);
		return false;
	}
	int status;
	while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
		Dose dose = {};
		dose.id = sqlite3_column_int64(statement, 0);
		dose.medId = sqlite3_column_int64(statement, 1);
		dose.time = sqlite3_column_int64(statement, 2);
		dose.doseNg = sqlite3_column_int64(statement, 3);
		dose.drawNl = sqlite3_column_int64(statement, 4);
		book.doses.push_back(dose);
		if (dose.id >= book.nextId)
			book.nextId = dose.id + 1;
	}
	sqlite3_finalize(statement);
	if (status != SQLITE_DONE) {
		_Fail("Cannot read the doses", error);
		return false;
	}
	return true;
}


bool
TrackerStore::Load(Book& book, std::string& error)
{
	book.meds.clear();
	book.doses.clear();
	book.nextId = 1;
	if (fDb == NULL) {
		error = "The database is not open.";
		return false;
	}
	return _LoadMeds(book, error) && _LoadDoses(book, error);
}


bool
TrackerStore::SaveMed(const Med& med, std::string& error)
{
	if (fDb == NULL) {
		error = "The database is not open.";
		return false;
	}
	sqlite3_stmt* statement = NULL;
	if (sqlite3_prepare_v2(fDb, kSaveMed, -1, &statement, NULL)
			!= SQLITE_OK) {
		_Fail("Cannot save the medication", error);
		return false;
	}
	sqlite3_bind_int64(statement, 1, med.id);
	sqlite3_bind_text(statement, 2, med.name.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(statement, 3, med.kind);
	sqlite3_bind_int(statement, 4, med.mix.syringe);
	sqlite3_bind_int64(statement, 5, med.mix.vialNg);
	sqlite3_bind_int64(statement, 6, med.mix.waterNl);
	sqlite3_bind_int64(statement, 7, med.mix.doseNg);
	sqlite3_bind_text(statement, 8, med.doseLabel.c_str(), -1,
		SQLITE_TRANSIENT);
	sqlite3_bind_int64(statement, 9, med.supply);
	sqlite3_bind_int(statement, 10, med.repeat);
	sqlite3_bind_int(statement, 11, med.everyDays);
	sqlite3_bind_int(statement, 12, med.weekdays);
	sqlite3_bind_int(statement, 13, med.timesPerDay);
	sqlite3_bind_int64(statement, 14, med.startDay);
	sqlite3_bind_int64(statement, 15, med.vialTime);
	sqlite3_bind_int(statement, 16, med.active ? 1 : 0);
	const std::string parts = EncodeParts(med.parts);
	sqlite3_bind_text(statement, 17, parts.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_int64(statement, 18, med.endDay);
	const int status = sqlite3_step(statement);
	sqlite3_finalize(statement);
	if (status != SQLITE_DONE) {
		_Fail("Cannot save the medication", error);
		return false;
	}
	return true;
}


bool
TrackerStore::SaveDose(const Dose& dose, std::string& error)
{
	if (fDb == NULL) {
		error = "The database is not open.";
		return false;
	}
	sqlite3_stmt* statement = NULL;
	if (sqlite3_prepare_v2(fDb, kSaveDose, -1, &statement, NULL)
			!= SQLITE_OK) {
		_Fail("Cannot save the dose", error);
		return false;
	}
	sqlite3_bind_int64(statement, 1, dose.id);
	sqlite3_bind_int64(statement, 2, dose.medId);
	sqlite3_bind_int64(statement, 3, dose.time);
	sqlite3_bind_int64(statement, 4, dose.doseNg);
	sqlite3_bind_int64(statement, 5, dose.drawNl);
	const int status = sqlite3_step(statement);
	sqlite3_finalize(statement);
	if (status != SQLITE_DONE) {
		_Fail("Cannot save the dose", error);
		return false;
	}
	return true;
}


bool
TrackerStore::_DeleteById(const char* sql, int64_t id, std::string& error)
{
	if (fDb == NULL) {
		error = "The database is not open.";
		return false;
	}
	sqlite3_stmt* statement = NULL;
	if (sqlite3_prepare_v2(fDb, sql, -1, &statement, NULL) != SQLITE_OK) {
		_Fail("Cannot delete", error);
		return false;
	}
	sqlite3_bind_int64(statement, 1, id);
	const int status = sqlite3_step(statement);
	sqlite3_finalize(statement);
	if (status != SQLITE_DONE) {
		_Fail("Cannot delete", error);
		return false;
	}
	return true;
}


bool
TrackerStore::DeleteMed(int64_t id, std::string& error)
{
	return _DeleteById("DELETE FROM meds WHERE id = ?1", id, error);
}


bool
TrackerStore::DeleteDose(int64_t id, std::string& error)
{
	return _DeleteById("DELETE FROM doses WHERE id = ?1", id, error);
}

}	// namespace dose
