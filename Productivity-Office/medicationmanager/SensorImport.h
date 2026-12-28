/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Reads the CSV files that continuous glucose sensors' own software
 * exports: Dexcom Clarity and Abbott LibreView. Nothing is fetched from
 * an account; the user saves the file and opens it here.
 */
#ifndef MEDICATION_MANAGER_SENSOR_IMPORT_H
#define MEDICATION_MANAGER_SENSOR_IMPORT_H

#include <string>
#include <vector>

#include "Tracker.h"

namespace dose {

enum SensorFormat {
	kUnknownFormat = 0,
	kDexcomFormat = 1,
	kLibreFormat = 2
};

struct SensorFile {
	int32_t					format;
	std::vector<Reading>	readings;	// kTagSensor, oldest first
	// Rows of readings that could not be used: "Low" or "High" instead of
	// a number, or a value or time that does not read.
	int64_t					skipped;
};

// Splits one CSV line into fields, with quoted fields and "" in them.
std::vector<std::string> SplitCsvLine(const std::string& line);
// Reads "2026-12-28T07:30:00", "2026-12-28 07:30", "12-28-2026 07:30" or
// "28/12/2026 07:30" as local time. dayFirst picks between the last two.
bool ParseStamp(const std::string& text, bool dayFirst, int64_t& time);
// Reads a Dexcom or LibreView export. False, with the reason, when the
// text is neither.
bool ReadSensorCsv(const std::string& text, SensorFile& file,
	std::string& error);
// The readings of file that the book does not have yet: none within a
// minute of one with the same value.
std::vector<Reading> NewReadings(const Book& book,
	const std::vector<Reading>& readings);

}	// namespace dose

#endif	// MEDICATION_MANAGER_SENSOR_IMPORT_H
