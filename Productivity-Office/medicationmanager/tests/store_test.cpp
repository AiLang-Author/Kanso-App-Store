/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Checks the SQLite store: what is saved comes back the same after the
 * file is closed and opened again, updates keep doses, deletes cascade.
 * Build and run with tests/run_tests.sh. Takes the database path.
 */
#include "../TrackerStore.h"

#include <sqlite3.h>

#include <cstdio>
#include <cstring>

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
CheckText(const char* what, const std::string& got, const char* want)
{
	if (got == want)
		return;
	printf("FAIL %s: got \"%s\", want \"%s\"\n", what, got.c_str(), want);
	sFailures++;
}


static void
CheckOk(const char* what, bool ok, const std::string& error)
{
	if (ok)
		return;
	printf("FAIL %s: %s\n", what, error.c_str());
	sFailures++;
}


int
main(int argc, char** argv)
{
	if (argc != 2) {
		printf("usage: store_test DATABASE\n");
		return 2;
	}
	const char* path = argv[1];
	std::string error;
	const int64_t now = 20815LL * 86400 + 43200;

	Book book = {};
	Mix mix = {};
	mix.syringe = 2;
	mix.vialNg = 5 * kNgPerMg;
	mix.waterNl = 2 * kNlPerMl;
	mix.doseNg = 250 * kNgPerMcg;
	Med& vial = AddVialMed(book, "BPC-157", mix, now);
	vial.repeat = kOnWeekdays;
	vial.weekdays = 1 | 4 | 16;
	vial.timesPerDay = 2;
	vial.endDay = 20815 + 59;
	ParseParts("BPC-157 3, TB-500 2", vial.parts);
	Med& counted = AddCountMed(book, "Vitamin D", "1 capsule, 2000 IU", now);
	counted.supply = 9000;
	counted.amount = 50;
	ParseTimes("08:00, 20:00", counted.times);
	counted.timesPerDay = 2;
	counted.active = false;
	Med& insulin = AddInsulinMed(book, "Rapid", now);
	insulin.unitsPerMl = 200;
	insulin.stock = 4;
	insulin.perContainer = 30000;
	insulin.warnDays = 7;
	AddReading(book, now, 1040, kTagFasting, "before run");
	const int64_t vialId = book.meds[0].id;
	const int64_t countedId = book.meds[1].id;
	AddDose(book, book.meds[0], now);
	AddDose(book, book.meds[0], now + 3600);
	AddDose(book, book.meds[1], now + 60);
	AddDoseOf(book, book.meds[2], 450, now + 120);

	{
		TrackerStore store;
		CheckOk("open new", store.Open(path, error), error);
		for (const Med& med : book.meds)
			CheckOk("save med", store.SaveMed(med, error), error);
		for (const Dose& dose : book.doses)
			CheckOk("save dose", store.SaveDose(dose, error), error);
		for (const Reading& reading : book.readings)
			CheckOk("save reading", store.SaveReading(reading, error), error);
	}

	Book loaded = {};
	{
		TrackerStore store;
		CheckOk("open again", store.Open(path, error), error);
		CheckOk("load", store.Load(loaded, error), error);
	}
	CheckInt("meds back", loaded.meds.size(), 3);
	CheckInt("doses back", loaded.doses.size(), 4);
	CheckInt("readings back", loaded.readings.size(), 1);
	if (!loaded.readings.empty()) {
		CheckInt("reading value", loaded.readings[0].deciMgDl, 1040);
		CheckInt("reading tag", loaded.readings[0].tag, kTagFasting);
		CheckText("reading note", loaded.readings[0].note, "before run");
	}
	const Med* pen = FindMed(loaded, book.meds[2].id);
	CheckInt("insulin back", pen != NULL, 1);
	if (pen != NULL) {
		CheckInt("insulin kind", pen->kind, kInsulinMed);
		CheckInt("insulin pen", pen->mix.syringe, kPenDevice);
		CheckInt("insulin U-200", pen->unitsPerMl, 200);
		CheckInt("insulin asks", pen->askAmount, 1);
		CheckInt("insulin stock", pen->stock, 4);
		CheckInt("insulin pen size", pen->perContainer, 30000);
		CheckInt("insulin warn", pen->warnDays, 7);
	}
	// Doses load by time: vial, counted, insulin, vial.
	CheckInt("insulin dose amount", loaded.doses[2].amount, 450);
	CheckInt("insulin dose draw", loaded.doses[2].drawNl, 22500);
	CheckInt("next id", loaded.nextId, book.nextId);
	const Med* back = FindMed(loaded, vialId);
	CheckInt("vial found", back != NULL, 1);
	if (back != NULL) {
		CheckText("vial name", back->name, "BPC-157");
		CheckInt("vial kind", back->kind, kVialMed);
		CheckInt("vial mix", back->mix.doseNg, 250 * kNgPerMcg);
		CheckInt("vial water", back->mix.waterNl, 2 * kNlPerMl);
		CheckInt("vial weekdays", back->weekdays, 1 | 4 | 16);
		CheckInt("vial times", back->timesPerDay, 2);
		CheckInt("vial start", back->startDay, 20815);
		CheckInt("vial active", back->active, 1);
		CheckInt("vial end", back->endDay, 20815 + 59);
		CheckText("vial parts", FormatParts(back->parts),
			"BPC-157 3, TB-500 2");
	}
	back = FindMed(loaded, countedId);
	if (back != NULL) {
		CheckInt("counted no end", back->endDay, -1);
		CheckText("counted label", back->doseLabel, "1 capsule, 2000 IU");
		CheckInt("counted supply", back->supply, 9000);
		CheckInt("counted amount", back->amount, 50);
		CheckText("counted times", FormatTimes(back->times), "08:00, 20:00");
		CheckInt("counted paused", back->active, 0);
	}
	CheckInt("dose order", loaded.doses[1].medId, countedId);
	CheckInt("dose draw", loaded.doses[0].drawNl, 100000);

	{
		TrackerStore store;
		CheckOk("open for change", store.Open(path, error), error);
		// An update keeps the medication's doses.
		Med renamed = *FindMed(loaded, vialId);
		renamed.name = "BPC-157 (new vial)";
		CheckOk("update", store.SaveMed(renamed, error), error);
		Book after = {};
		store.Load(after, error);
		CheckText("renamed", FindMed(after, vialId)->name,
			"BPC-157 (new vial)");
		CheckInt("doses kept", after.doses.size(), 4);

		CheckOk("delete dose", store.DeleteDose(loaded.doses[0].id, error),
			error);
		CheckOk("delete med", store.DeleteMed(countedId, error), error);
		store.Load(after, error);
		CheckInt("two meds left", after.meds.size(), 2);
		// One of the vial's two doses was deleted, the counted one cascaded.
		CheckInt("two doses left", after.doses.size(), 2);
		CheckInt("dose of vial", after.doses[1].medId, vialId);
		CheckOk("delete reading", store.DeleteReading(
			loaded.readings[0].id, error), error);
		store.Load(after, error);
		CheckInt("no readings", after.readings.size(), 0);

		// A dose for a medication that does not exist is refused.
		Dose orphan = {};
		orphan.id = 999;
		orphan.medId = 12345;
		orphan.time = now;
		CheckInt("orphan refused", store.SaveDose(orphan, error), 0);
	}

	// A version 1 database, before end_day, gains the column and keeps
	// its rows.
	{
		const std::string old = std::string(path) + ".v1";
		sqlite3* db = NULL;
		sqlite3_open(old.c_str(), &db);
		sqlite3_exec(db, "CREATE TABLE meds (id INTEGER PRIMARY KEY,"
			" name TEXT NOT NULL, kind INTEGER NOT NULL,"
			" syringe INTEGER NOT NULL, vial_ng INTEGER NOT NULL,"
			" water_nl INTEGER NOT NULL, dose_ng INTEGER NOT NULL,"
			" dose_label TEXT NOT NULL, supply INTEGER NOT NULL,"
			" repeat INTEGER NOT NULL, every_days INTEGER NOT NULL,"
			" weekdays INTEGER NOT NULL, times_per_day INTEGER NOT NULL,"
			" start_day INTEGER NOT NULL, vial_time INTEGER NOT NULL,"
			" active INTEGER NOT NULL, parts TEXT NOT NULL DEFAULT '');"
			" CREATE TABLE doses (id INTEGER PRIMARY KEY,"
			" med_id INTEGER NOT NULL REFERENCES meds(id) ON DELETE CASCADE,"
			" time INTEGER NOT NULL, dose_ng INTEGER NOT NULL,"
			" draw_nl INTEGER NOT NULL);"
			" INSERT INTO meds VALUES (7, 'Old', 0, 2, 5000000, 2000000,"
			" 250000, '', 0, 0, 2, 127, 1, 20815, 0, 1, '');"
			" PRAGMA user_version = 1;", NULL, NULL, NULL);
		sqlite3_close(db);
		TrackerStore store;
		CheckOk("open v1", store.Open(old.c_str(), error), error);
		Book migrated = {};
		CheckOk("load v1", store.Load(migrated, error), error);
		CheckInt("v1 row kept", migrated.meds.size(), 1);
		if (!migrated.meds.empty()) {
			CheckText("v1 name", migrated.meds[0].name, "Old");
			CheckInt("v1 no end", migrated.meds[0].endDay, -1);
		}
		if (!migrated.meds.empty()) {
			Med changed = migrated.meds[0];
			changed.endDay = 20900;
			CheckOk("v1 save end", store.SaveMed(changed, error), error);
		}
		store.Close();
		remove(old.c_str());
	}

	// A version 2 database: a counted supply of 30 doses becomes 3000
	// hundredths, its doses one each, and the readings table appears.
	{
		const std::string old = std::string(path) + ".v2";
		sqlite3* db = NULL;
		sqlite3_open(old.c_str(), &db);
		sqlite3_exec(db, "CREATE TABLE meds (id INTEGER PRIMARY KEY,"
			" name TEXT NOT NULL, kind INTEGER NOT NULL,"
			" syringe INTEGER NOT NULL, vial_ng INTEGER NOT NULL,"
			" water_nl INTEGER NOT NULL, dose_ng INTEGER NOT NULL,"
			" dose_label TEXT NOT NULL, supply INTEGER NOT NULL,"
			" repeat INTEGER NOT NULL, every_days INTEGER NOT NULL,"
			" weekdays INTEGER NOT NULL, times_per_day INTEGER NOT NULL,"
			" start_day INTEGER NOT NULL, vial_time INTEGER NOT NULL,"
			" active INTEGER NOT NULL, parts TEXT NOT NULL DEFAULT '',"
			" end_day INTEGER NOT NULL DEFAULT -1);"
			" CREATE TABLE doses (id INTEGER PRIMARY KEY,"
			" med_id INTEGER NOT NULL REFERENCES meds(id) ON DELETE CASCADE,"
			" time INTEGER NOT NULL, dose_ng INTEGER NOT NULL,"
			" draw_nl INTEGER NOT NULL);"
			" INSERT INTO meds VALUES (1, 'Vial', 0, 1, 10000000, 2000000,"
			" 250000, '', 0, 0, 2, 127, 1, 20815, 0, 1, '', 20874);"
			" INSERT INTO meds VALUES (2, 'Pill', 1, 0, 0, 0, 0, '1 tablet',"
			" 30, 0, 2, 127, 1, 20815, 0, 1, '', -1);"
			" INSERT INTO doses VALUES (3, 1, 100, 250000, 50000);"
			" INSERT INTO doses VALUES (4, 2, 100, 0, 0);"
			" PRAGMA user_version = 2;", NULL, NULL, NULL);
		sqlite3_close(db);
		TrackerStore store;
		CheckOk("open v2", store.Open(old.c_str(), error), error);
		Book migrated = {};
		CheckOk("load v2", store.Load(migrated, error), error);
		CheckInt("v2 meds", migrated.meds.size(), 2);
		CheckInt("v2 doses", migrated.doses.size(), 2);
		if (migrated.meds.size() == 2 && migrated.doses.size() == 2) {
			CheckInt("v2 vial end", migrated.meds[0].endDay, 20874);
			CheckInt("v2 vial supply", migrated.meds[0].supply, 0);
			CheckInt("v2 pill supply", migrated.meds[1].supply, 3000);
			CheckInt("v2 pill amount", migrated.meds[1].amount, 100);
			CheckInt("v2 pill left", DosesLeft(migrated, migrated.meds[1]),
				29);
			CheckInt("v2 vial dose amount", migrated.doses[0].amount, 0);
			CheckInt("v2 pill dose amount", migrated.doses[1].amount, 100);
			CheckInt("v2 no stock", migrated.meds[1].stock, 0);
			CheckInt("v2 warn", migrated.meds[1].warnDays, 3);
		}
		CheckOk("v2 reading", store.SaveReading(Reading{50, 100, 900, 0, ""},
			error), error);
		store.Close();
		remove(old.c_str());
	}

	// A database from a newer version is left alone.
	{
		sqlite3* db = NULL;
		sqlite3_open(path, &db);
		sqlite3_exec(db, "PRAGMA user_version = 5", NULL, NULL, NULL);
		sqlite3_close(db);
		TrackerStore store;
		CheckInt("newer refused", store.Open(path, error), 0);
		CheckInt("newer closed", store.IsOpen(), 0);
	}

	if (sFailures != 0) {
		printf("%d failures\n", sFailures);
		return 1;
	}
	printf("PASS: tracker store\n");
	return 0;
}
