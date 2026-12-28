/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "MedBook.h"

#include <algorithm>

namespace dose {

bool
MedBook::Open(const char* path, std::string& error)
{
	fBook = Book();
	fBook.nextId = 1;
	if (!fStore.Open(path, error))
		return false;
	return fStore.Load(fBook, error);
}


// After a refused write the database holds the truth: read it back.
bool
MedBook::_Reload(bool saved)
{
	if (saved)
		return true;
	std::string reloadError;
	fStore.Load(fBook, reloadError);
	return false;
}


bool
MedBook::AddVialMed(const std::string& name, const Mix& mix, int64_t now,
	int64_t& id, std::string& error)
{
	if (!IsOpen()) {
		error = "The database is not open.";
		return false;
	}
	const Med& med = dose::AddVialMed(fBook, name, mix, now);
	id = med.id;
	return _Reload(fStore.SaveMed(med, error));
}


bool
MedBook::AddCountMed(const std::string& name, const std::string& doseLabel,
	int64_t now, int64_t& id, std::string& error)
{
	if (!IsOpen()) {
		error = "The database is not open.";
		return false;
	}
	const Med& med = dose::AddCountMed(fBook, name, doseLabel, now);
	id = med.id;
	return _Reload(fStore.SaveMed(med, error));
}


bool
MedBook::AddInsulinMed(const std::string& name, int64_t now, int64_t& id,
	std::string& error)
{
	if (!IsOpen()) {
		error = "The database is not open.";
		return false;
	}
	const Med& med = dose::AddInsulinMed(fBook, name, now);
	id = med.id;
	return _Reload(fStore.SaveMed(med, error));
}


bool
MedBook::UpdateMed(const Med& med, std::string& error)
{
	Med* stored = FindMed(fBook, med.id);
	if (stored == NULL) {
		error = "That medication is gone.";
		return false;
	}
	*stored = med;
	return _Reload(fStore.SaveMed(med, error));
}


bool
MedBook::RemoveMed(int64_t id, std::string& error)
{
	dose::RemoveMed(fBook, id);
	return _Reload(fStore.DeleteMed(id, error));
}


bool
MedBook::TakeDose(int64_t medId, int64_t now, std::string& error)
{
	const Med* med = FindMed(fBook, medId);
	if (med == NULL) {
		error = "That medication is gone.";
		return false;
	}
	const Dose& dose = AddDose(fBook, *med, now);
	return _Reload(fStore.SaveDose(dose, error));
}


bool
MedBook::TakeDoseOf(int64_t medId, int64_t amount, int64_t now,
	std::string& error)
{
	const Med* med = FindMed(fBook, medId);
	if (med == NULL) {
		error = "That medication is gone.";
		return false;
	}
	const Dose& dose = AddDoseOf(fBook, *med, amount, now);
	return _Reload(fStore.SaveDose(dose, error));
}


bool
MedBook::RemoveDose(int64_t id, std::string& error)
{
	dose::RemoveDose(fBook, id);
	return _Reload(fStore.DeleteDose(id, error));
}


bool
MedBook::AddReading(int64_t time, int32_t deciMgDl, int32_t tag,
	const std::string& note, std::string& error)
{
	if (!IsOpen()) {
		error = "The database is not open.";
		return false;
	}
	const Reading& reading = dose::AddReading(fBook, time, deciMgDl, tag,
		note);
	return _Reload(fStore.SaveReading(reading, error));
}


bool
MedBook::AddReadings(std::vector<Reading> readings, std::string& error)
{
	if (!IsOpen()) {
		error = "The database is not open.";
		return false;
	}
	if (fBook.nextId < 1)
		fBook.nextId = 1;
	for (Reading& reading : readings) {
		reading.id = fBook.nextId++;
		fBook.readings.push_back(reading);
	}
	std::stable_sort(fBook.readings.begin(), fBook.readings.end(),
		[](const Reading& a, const Reading& b) { return a.time < b.time; });
	return _Reload(fStore.SaveReadings(readings, error));
}


bool
MedBook::RemoveReading(int64_t id, std::string& error)
{
	dose::RemoveReading(fBook, id);
	return _Reload(fStore.DeleteReading(id, error));
}

}	// namespace dose
