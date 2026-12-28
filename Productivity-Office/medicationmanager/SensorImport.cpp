/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "SensorImport.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace dose {

std::vector<std::string>
SplitCsvLine(const std::string& line)
{
	std::vector<std::string> fields;
	std::string field;
	bool quoted = false;
	for (size_t i = 0; i < line.size(); i++) {
		const char c = line[i];
		if (quoted) {
			if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') {
				field += '"';
				i++;
			} else if (c == '"') {
				quoted = false;
			} else {
				field += c;
			}
		} else if (c == '"') {
			quoted = true;
		} else if (c == ',') {
			fields.push_back(field);
			field.clear();
		} else if (c != '\r') {
			field += c;
		}
	}
	fields.push_back(field);
	return fields;
}


static std::vector<std::string>
SplitLines(const std::string& text)
{
	std::vector<std::string> lines;
	size_t start = 0;
	// A UTF-8 byte order mark before the first line is not part of it.
	if (text.compare(0, 3, "\xEF\xBB\xBF") == 0)
		start = 3;
	while (start < text.size()) {
		size_t end = text.find('\n', start);
		if (end == std::string::npos)
			end = text.size();
		lines.push_back(text.substr(start, end - start));
		start = end + 1;
	}
	return lines;
}


bool
ParseStamp(const std::string& text, bool dayFirst, int64_t& time)
{
	int a;
	int b;
	int c;
	int hours;
	int minutes;
	char separator;
	char between;
	if (sscanf(text.c_str(), " %d%c%d%*c%d%c%d:%d", &a, &separator, &b, &c,
			&between, &hours, &minutes) != 7
		|| (separator != '-' && separator != '/')
		|| (between != 'T' && between != ' '))
		return false;
	int year;
	int month;
	int day;
	if (a > 31) {
		year = a;
		month = b;
		day = c;
	} else {
		year = c;
		month = dayFirst ? b : a;
		day = dayFirst ? a : b;
	}
	char dayText[16];
	snprintf(dayText, sizeof(dayText), "%04d-%02d-%02d", year, month, day);
	int64_t dayNumber;
	if (!ParseDay(dayText, dayNumber) || hours < 0 || hours > 23
		|| minutes < 0 || minutes > 59)
		return false;
	time = LocalMidnight(dayNumber) + hours * 3600 + minutes * 60;
	return true;
}


// The first column whose name holds every one of the words.
static int
FindColumn(const std::vector<std::string>& header, const char* word,
	const char* also = NULL)
{
	for (size_t i = 0; i < header.size(); i++) {
		if (header[i].find(word) != std::string::npos
			&& (also == NULL || header[i].find(also) != std::string::npos))
			return static_cast<int>(i);
	}
	return -1;
}


static std::string
Field(const std::vector<std::string>& row, int column)
{
	if (column < 0 || static_cast<size_t>(column) >= row.size())
		return "";
	return row[column];
}


static bool
AddSensorReading(SensorFile& file, int64_t time, const std::string& value,
	bool mmol, const char* note)
{
	int32_t deci;
	if (!ParseGlucose(value.c_str(), mmol, deci))
		return false;
	Reading reading = {};
	reading.time = time;
	reading.deciMgDl = deci;
	reading.tag = kTagSensor;
	reading.note = note;
	file.readings.push_back(reading);
	return true;
}


// Dexcom Clarity: a header row with "Timestamp", "Event Type" and
// "Glucose Value (mg/dL)" or "(mmol/L)"; sensor readings are type EGV.
static bool
ReadDexcom(const std::vector<std::string>& lines, size_t headerLine,
	SensorFile& file)
{
	const std::vector<std::string> header = SplitCsvLine(lines[headerLine]);
	const int timeColumn = FindColumn(header, "Timestamp");
	const int typeColumn = FindColumn(header, "Event Type");
	const int valueColumn = FindColumn(header, "Glucose Value");
	if (timeColumn < 0 || typeColumn < 0 || valueColumn < 0)
		return false;
	const bool mmol = header[valueColumn].find("mmol") != std::string::npos;
	file.format = kDexcomFormat;
	for (size_t i = headerLine + 1; i < lines.size(); i++) {
		const std::vector<std::string> row = SplitCsvLine(lines[i]);
		if (Field(row, typeColumn) != "EGV")
			continue;
		int64_t time;
		if (!ParseStamp(Field(row, timeColumn), false, time)
			|| !AddSensorReading(file, time, Field(row, valueColumn), mmol,
				"Dexcom"))
			file.skipped++;
	}
	return true;
}


// LibreView: a title line, then a header with "Device Timestamp",
// "Record Type", "Historic Glucose" and "Scan Glucose". Type 0 is the
// sensor's own reading every 15 minutes, type 1 a scan.
static bool
ReadLibre(const std::vector<std::string>& lines, size_t headerLine,
	SensorFile& file)
{
	const std::vector<std::string> header = SplitCsvLine(lines[headerLine]);
	const int timeColumn = FindColumn(header, "Timestamp");
	const int typeColumn = FindColumn(header, "Record Type");
	const int historicColumn = FindColumn(header, "Historic Glucose");
	const int scanColumn = FindColumn(header, "Scan Glucose");
	if (timeColumn < 0 || typeColumn < 0 || historicColumn < 0)
		return false;
	const bool mmol = header[historicColumn].find("mmol")
		!= std::string::npos;
	file.format = kLibreFormat;

	// Dates are month first in a US export and day first elsewhere: a
	// first number over 12 settles it.
	bool dayFirst = false;
	for (size_t i = headerLine + 1; i < lines.size(); i++) {
		const int first = atoi(Field(SplitCsvLine(lines[i]), timeColumn)
			.c_str());
		if (first > 12 && first <= 31) {
			dayFirst = true;
			break;
		}
	}
	for (size_t i = headerLine + 1; i < lines.size(); i++) {
		const std::vector<std::string> row = SplitCsvLine(lines[i]);
		const std::string type = Field(row, typeColumn);
		const int column = type == "0" ? historicColumn
			: type == "1" ? scanColumn : -1;
		if (column < 0)
			continue;
		int64_t time;
		if (!ParseStamp(Field(row, timeColumn), dayFirst, time)
			|| !AddSensorReading(file, time, Field(row, column), mmol,
				"Libre"))
			file.skipped++;
	}
	return true;
}


bool
ReadSensorCsv(const std::string& text, SensorFile& file, std::string& error)
{
	file.format = kUnknownFormat;
	file.readings.clear();
	file.skipped = 0;
	const std::vector<std::string> lines = SplitLines(text);
	// The header is within the first few lines.
	for (size_t i = 0; i < lines.size() && i < 5; i++) {
		const std::string& line = lines[i];
		if (line.find("Event Type") != std::string::npos
			&& line.find("Glucose Value") != std::string::npos
			&& ReadDexcom(lines, i, file))
			break;
		if (line.find("Record Type") != std::string::npos
			&& line.find("Historic Glucose") != std::string::npos
			&& ReadLibre(lines, i, file))
			break;
	}
	if (file.format == kUnknownFormat) {
		error = "This is not a Dexcom Clarity or LibreView export. Export "
			"the glucose data as CSV from Clarity or LibreView and open that "
			"file.";
		return false;
	}
	std::stable_sort(file.readings.begin(), file.readings.end(),
		[](const Reading& a, const Reading& b) { return a.time < b.time; });
	return true;
}


std::vector<Reading>
NewReadings(const Book& book, const std::vector<Reading>& readings)
{
	// The book's readings by time, so each new one looks only at the few
	// within a minute of it.
	std::vector<std::pair<int64_t, int32_t>> have;
	have.reserve(book.readings.size());
	for (const Reading& reading : book.readings)
		have.push_back(std::make_pair(reading.time, reading.deciMgDl));
	std::sort(have.begin(), have.end());

	std::vector<Reading> fresh;
	for (const Reading& reading : readings) {
		auto old = std::lower_bound(have.begin(), have.end(),
			std::make_pair(reading.time - 60, static_cast<int32_t>(0)));
		bool known = false;
		for (; old != have.end() && old->first <= reading.time + 60; ++old) {
			if (old->second == reading.deciMgDl) {
				known = true;
				break;
			}
		}
		if (!known)
			fresh.push_back(reading);
	}
	return fresh;
}

}	// namespace dose
