/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "TrackerStore.h"

#include <sqlite3.h>

#include <cstdlib>

namespace dose {

// The schema this code writes. A database with a higher version came from
// a newer Medication Manager and is left alone.
// Version 2 added meds.end_day. Version 3 added amounts, times of day,
// insulin and the readings table, and counts supplies in hundredths.
// Version 4 added the stock, the size of a pen or bottle, and the warning.
static const int kSchemaVersion = 4;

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
	" end_day INTEGER NOT NULL DEFAULT -1,"
	" amount INTEGER NOT NULL DEFAULT 100,"
	" units_per_ml INTEGER NOT NULL DEFAULT 100,"
	" ask_amount INTEGER NOT NULL DEFAULT 0,"
	" times TEXT NOT NULL DEFAULT '',"
	" stock INTEGER NOT NULL DEFAULT 0,"
	" per_container INTEGER NOT NULL DEFAULT 0,"
	" warn_days INTEGER NOT NULL DEFAULT 3)";

static const char* kAddEndDay =
	"ALTER TABLE meds ADD COLUMN end_day INTEGER NOT NULL DEFAULT -1";

// Version 2 to 3, run in this order.
static const char* kToVersion3[] = {
	"ALTER TABLE meds ADD COLUMN amount INTEGER NOT NULL DEFAULT 100",
	"ALTER TABLE meds ADD COLUMN units_per_ml INTEGER NOT NULL DEFAULT 100",
	"ALTER TABLE meds ADD COLUMN ask_amount INTEGER NOT NULL DEFAULT 0",
	"ALTER TABLE meds ADD COLUMN times TEXT NOT NULL DEFAULT ''",
	"ALTER TABLE doses ADD COLUMN amount INTEGER NOT NULL DEFAULT 0",
	// A counted supply was whole doses of one each; now it is hundredths.
	"UPDATE meds SET supply = supply * 100 WHERE kind = 1",
	"UPDATE doses SET amount = 100"
	" WHERE med_id IN (SELECT id FROM meds WHERE kind = 1)",
	NULL
};

// Version 3 to 4.
static const char* kToVersion4[] = {
	"ALTER TABLE meds ADD COLUMN stock INTEGER NOT NULL DEFAULT 0",
	"ALTER TABLE meds ADD COLUMN per_container INTEGER NOT NULL DEFAULT 0",
	"ALTER TABLE meds ADD COLUMN warn_days INTEGER NOT NULL DEFAULT 3",
	NULL
};

static const char* kCreateReadings =
	"CREATE TABLE IF NOT EXISTS readings ("
	" id INTEGER PRIMARY KEY,"
	" time INTEGER NOT NULL,"
	" deci_mg_dl INTEGER NOT NULL,"
	" tag INTEGER NOT NULL,"
	" note TEXT NOT NULL DEFAULT '')";

static const char* kCreateReadingIndex =
	"CREATE INDEX IF NOT EXISTS readings_time ON readings(time)";

static const char* kCreateDoses =
	"CREATE TABLE IF NOT EXISTS doses ("
	" id INTEGER PRIMARY KEY,"
	" med_id INTEGER NOT NULL REFERENCES meds(id) ON DELETE CASCADE,"
	" time INTEGER NOT NULL,"
	" dose_ng INTEGER NOT NULL,"
	" draw_nl INTEGER NOT NULL,"
	" amount INTEGER NOT NULL DEFAULT 0)";

static const char* kCreateDoseIndex =
	"CREATE INDEX IF NOT EXISTS doses_med_time ON doses(med_id, time)";

static const char* kSaveMed =
	"INSERT INTO meds (id, name, kind, syringe, vial_ng, water_nl, dose_ng,"
	" dose_label, supply, repeat, every_days, weekdays, times_per_day,"
	" start_day, vial_time, active, parts, end_day, amount, units_per_ml,"
	" ask_amount, times, stock, per_container, warn_days)"
	" VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12, ?13, ?14,"
	" ?15, ?16, ?17, ?18, ?19, ?20, ?21, ?22, ?23, ?24, ?25)"
	" ON CONFLICT(id) DO UPDATE SET name = ?2, kind = ?3, syringe = ?4,"
	" vial_ng = ?5, water_nl = ?6, dose_ng = ?7, dose_label = ?8,"
	" supply = ?9, repeat = ?10, every_days = ?11, weekdays = ?12,"
	" times_per_day = ?13, start_day = ?14, vial_time = ?15, active = ?16,"
	" parts = ?17, end_day = ?18, amount = ?19, units_per_ml = ?20,"
	" ask_amount = ?21, times = ?22, stock = ?23, per_container = ?24,"
	" warn_days = ?25";

static const char* kSaveDose =
	"INSERT INTO doses (id, med_id, time, dose_ng, draw_nl, amount)"
	" VALUES (?1, ?2, ?3, ?4, ?5, ?6)"
	" ON CONFLICT(id) DO UPDATE SET med_id = ?2, time = ?3, dose_ng = ?4,"
	" draw_nl = ?5, amount = ?6";

static const char* kSaveReading =
	"INSERT INTO readings (id, time, deci_mg_dl, tag, note)"
	" VALUES (?1, ?2, ?3, ?4, ?5)"
	" ON CONFLICT(id) DO UPDATE SET time = ?2, deci_mg_dl = ?3, tag = ?4,"
	" note = ?5";

static const char* kLoadMeds =
	"SELECT id, name, kind, syringe, vial_ng, water_nl, dose_ng, dose_label,"
	" supply, repeat, every_days, weekdays, times_per_day, start_day,"
	" vial_time, active, parts, end_day, amount, units_per_ml, ask_amount,"
	" times, stock, per_container, warn_days FROM meds ORDER BY id";

static const char* kLoadDoses =
	"SELECT id, med_id, time, dose_ng, draw_nl, amount FROM doses"
	" ORDER BY time, id";

static const char* kLoadReadings =
	"SELECT id, time, deci_mg_dl, tag, note FROM readings ORDER BY time, id";


// Text from a column; SQLite gives NULL for an empty value.
static std::string
ColumnText(sqlite3_stmt* statement, int column)
{
	const unsigned char* text = sqlite3_column_text(statement, column);
	return text != NULL ? reinterpret_cast<const char*>(text) : "";
}


// Times of day as one field: "480,1260".
static std::string
EncodeTimes(const std::vector<int32_t>& times)
{
	std::string text;
	for (int32_t minute : times) {
		if (!text.empty())
			text += ",";
		text += std::to_string(minute);
	}
	return text;
}


static std::vector<int32_t>
DecodeTimes(const std::string& text)
{
	std::vector<int32_t> times;
	const char* cursor = text.c_str();
	while (*cursor != '\0') {
		char* end;
		const long minute = strtol(cursor, &end, 10);
		if (end == cursor)
			break;
		if (minute >= 0 && minute < 24 * 60
			&& times.size() < static_cast<size_t>(kMaxTimesPerDay))
			times.push_back(static_cast<int32_t>(minute));
		cursor = *end == ',' ? end + 1 : end;
	}
	return times;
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
		error = "The database was written by a newer Medication Manager.";
		return false;
	}

	// An old database gains the new columns; a new one is created with
	// them.
	if (!_Exec("BEGIN", error))
		return false;
	if (!_Upgrade(version, error)
		|| !_Exec(kCreateMeds, error) || !_Exec(kCreateDoses, error)
		|| !_Exec(kCreateDoseIndex, error) || !_Exec(kCreateReadings, error)
		|| !_Exec(kCreateReadingIndex, error)
		|| !_Exec("PRAGMA user_version = 4", error)) {
		std::string rollbackError;
		_Exec("ROLLBACK", rollbackError);
		return false;
	}
	return _Exec("COMMIT", error);
}


bool
TrackerStore::_Upgrade(int version, std::string& error)
{
	if (version == 1 && !_Exec(kAddEndDay, error))
		return false;
	if (version == 1 || version == 2) {
		for (int i = 0; kToVersion3[i] != NULL; i++) {
			if (!_Exec(kToVersion3[i], error))
				return false;
		}
	}
	if (version >= 1 && version <= 3) {
		for (int i = 0; kToVersion4[i] != NULL; i++) {
			if (!_Exec(kToVersion4[i], error))
				return false;
		}
	}
	return true;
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
		med.amount = sqlite3_column_int64(statement, 18);
		med.unitsPerMl = sqlite3_column_int(statement, 19);
		med.askAmount = sqlite3_column_int(statement, 20) != 0;
		med.times = DecodeTimes(ColumnText(statement, 21));
		med.stock = sqlite3_column_int(statement, 22);
		med.perContainer = sqlite3_column_int64(statement, 23);
		med.warnDays = sqlite3_column_int(statement, 24);
		if (!med.times.empty())
			med.timesPerDay = static_cast<int32_t>(med.times.size());
		if (med.unitsPerMl <= 0)
			med.unitsPerMl = kDefaultUnitsPerMl;
		const bool pen = med.kind == kInsulinMed
			&& med.mix.syringe == kPenDevice;
		if (!pen && (med.mix.syringe < 0 || med.mix.syringe >= kSyringeCount))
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
		dose.amount = sqlite3_column_int64(statement, 5);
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
TrackerStore::_LoadReadings(Book& book, std::string& error)
{
	sqlite3_stmt* statement = NULL;
	if (sqlite3_prepare_v2(fDb, kLoadReadings, -1, &statement, NULL)
			!= SQLITE_OK) {
		_Fail("Cannot read the glucose readings", error);
		return false;
	}
	int status;
	while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
		Reading reading = {};
		reading.id = sqlite3_column_int64(statement, 0);
		reading.time = sqlite3_column_int64(statement, 1);
		reading.deciMgDl = sqlite3_column_int(statement, 2);
		reading.tag = sqlite3_column_int(statement, 3);
		reading.note = ColumnText(statement, 4);
		if (reading.tag < 0 || reading.tag >= kTagCount)
			reading.tag = kTagOther;
		book.readings.push_back(reading);
		if (reading.id >= book.nextId)
			book.nextId = reading.id + 1;
	}
	sqlite3_finalize(statement);
	if (status != SQLITE_DONE) {
		_Fail("Cannot read the glucose readings", error);
		return false;
	}
	return true;
}


bool
TrackerStore::Load(Book& book, std::string& error)
{
	book.meds.clear();
	book.doses.clear();
	book.readings.clear();
	book.nextId = 1;
	if (fDb == NULL) {
		error = "The database is not open.";
		return false;
	}
	return _LoadMeds(book, error) && _LoadDoses(book, error)
		&& _LoadReadings(book, error);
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
	sqlite3_bind_int64(statement, 19, med.amount);
	sqlite3_bind_int(statement, 20, med.unitsPerMl);
	sqlite3_bind_int(statement, 21, med.askAmount ? 1 : 0);
	const std::string times = EncodeTimes(med.times);
	sqlite3_bind_text(statement, 22, times.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(statement, 23, med.stock);
	sqlite3_bind_int64(statement, 24, med.perContainer);
	sqlite3_bind_int(statement, 25, med.warnDays);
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
	sqlite3_bind_int64(statement, 6, dose.amount);
	const int status = sqlite3_step(statement);
	sqlite3_finalize(statement);
	if (status != SQLITE_DONE) {
		_Fail("Cannot save the dose", error);
		return false;
	}
	return true;
}


bool
TrackerStore::SaveReading(const Reading& reading, std::string& error)
{
	if (fDb == NULL) {
		error = "The database is not open.";
		return false;
	}
	sqlite3_stmt* statement = NULL;
	if (sqlite3_prepare_v2(fDb, kSaveReading, -1, &statement, NULL)
			!= SQLITE_OK) {
		_Fail("Cannot save the reading", error);
		return false;
	}
	sqlite3_bind_int64(statement, 1, reading.id);
	sqlite3_bind_int64(statement, 2, reading.time);
	sqlite3_bind_int(statement, 3, reading.deciMgDl);
	sqlite3_bind_int(statement, 4, reading.tag);
	sqlite3_bind_text(statement, 5, reading.note.c_str(), -1,
		SQLITE_TRANSIENT);
	const int status = sqlite3_step(statement);
	sqlite3_finalize(statement);
	if (status != SQLITE_DONE) {
		_Fail("Cannot save the reading", error);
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


bool
TrackerStore::SaveReadings(const std::vector<Reading>& readings,
	std::string& error)
{
	if (fDb == NULL) {
		error = "The database is not open.";
		return false;
	}
	if (!_Exec("BEGIN", error))
		return false;
	for (const Reading& reading : readings) {
		if (!SaveReading(reading, error)) {
			std::string rollbackError;
			_Exec("ROLLBACK", rollbackError);
			return false;
		}
	}
	return _Exec("COMMIT", error);
}


bool
TrackerStore::DeleteReading(int64_t id, std::string& error)
{
	return _DeleteById("DELETE FROM readings WHERE id = ?1", id, error);
}

}	// namespace dose
