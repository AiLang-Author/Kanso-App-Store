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
	counted.supply = 90;
	counted.active = false;
	const int64_t vialId = book.meds[0].id;
	const int64_t countedId = book.meds[1].id;
	AddDose(book, book.meds[0], now);
	AddDose(book, book.meds[0], now + 3600);
	AddDose(book, book.meds[1], now + 60);

	{
		TrackerStore store;
		CheckOk("open new", store.Open(path, error), error);
		for (const Med& med : book.meds)
			CheckOk("save med", store.SaveMed(med, error), error);
		for (const Dose& dose : book.doses)
			CheckOk("save dose", store.SaveDose(dose, error), error);
	}

	Book loaded = {};
	{
		TrackerStore store;
		CheckOk("open again", store.Open(path, error), error);
		CheckOk("load", store.Load(loaded, error), error);
	}
	CheckInt("meds back", loaded.meds.size(), 2);
	CheckInt("doses back", loaded.doses.size(), 3);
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
		CheckInt("counted supply", back->supply, 90);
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
		CheckInt("doses kept", after.doses.size(), 3);

		CheckOk("delete dose", store.DeleteDose(loaded.doses[0].id, error),
			error);
		CheckOk("delete med", store.DeleteMed(countedId, error), error);
		store.Load(after, error);
		CheckInt("one med left", after.meds.size(), 1);
		// One of the vial's two doses was deleted, the counted one cascaded.
		CheckInt("one dose left", after.doses.size(), 1);
		CheckInt("dose of vial", after.doses[0].medId, vialId);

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
		Med changed = migrated.meds[0];
		changed.endDay = 20900;
		CheckOk("v1 save end", store.SaveMed(changed, error), error);
		store.Close();
		remove(old.c_str());
	}

	// A database from a newer version is left alone.
	{
		sqlite3* db = NULL;
		sqlite3_open(path, &db);
		sqlite3_exec(db, "PRAGMA user_version = 3", NULL, NULL, NULL);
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
