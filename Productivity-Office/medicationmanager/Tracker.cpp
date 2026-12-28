/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "Tracker.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace dose {

static std::string
Trim(const std::string& text)
{
	size_t start = 0;
	size_t end = text.size();
	while (start < end && (text[start] == ' ' || text[start] == '\t'))
		start++;
	while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t'))
		end--;
	return text.substr(start, end - start);
}


// Howard Hinnant's days_from_civil: exact for every Gregorian date.
int64_t
DayFromCivil(int64_t year, int32_t month, int32_t day)
{
	year -= month <= 2 ? 1 : 0;
	const int64_t era = (year >= 0 ? year : year - 399) / 400;
	const int64_t yearOfEra = year - era * 400;
	const int64_t shiftedMonth = month > 2 ? month - 3 : month + 9;
	const int64_t dayOfYear = (153 * shiftedMonth + 2) / 5 + day - 1;
	const int64_t dayOfEra = yearOfEra * 365 + yearOfEra / 4
		- yearOfEra / 100 + dayOfYear;
	return era * 146097 + dayOfEra - 719468;
}


void
CivilFromDay(int64_t dayNumber, int64_t& year, int32_t& month, int32_t& day)
{
	dayNumber += 719468;
	const int64_t era = (dayNumber >= 0 ? dayNumber : dayNumber - 146096)
		/ 146097;
	const int64_t dayOfEra = dayNumber - era * 146097;
	const int64_t yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524
		- dayOfEra / 146096) / 365;
	const int64_t dayOfYear = dayOfEra
		- (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
	const int64_t shiftedMonth = (5 * dayOfYear + 2) / 153;
	day = static_cast<int32_t>(dayOfYear - (153 * shiftedMonth + 2) / 5 + 1);
	month = static_cast<int32_t>(shiftedMonth < 10
		? shiftedMonth + 3 : shiftedMonth - 9);
	year = yearOfEra + era * 400 + (month <= 2 ? 1 : 0);
}


int32_t
Weekday(int64_t dayNumber)
{
	// 1970-01-01 was a Thursday, weekday 3.
	int64_t weekday = (dayNumber + 3) % 7;
	if (weekday < 0)
		weekday += 7;
	return static_cast<int32_t>(weekday);
}


int64_t
LocalDay(int64_t time)
{
	const time_t seconds = static_cast<time_t>(time);
	struct tm local;
	if (localtime_r(&seconds, &local) == NULL)
		return time / 86400;
	return DayFromCivil(local.tm_year + 1900, local.tm_mon + 1,
		local.tm_mday);
}


int64_t
LocalMidnight(int64_t dayNumber)
{
	int64_t year;
	int32_t month;
	int32_t day;
	CivilFromDay(dayNumber, year, month, day);
	struct tm local = {};
	local.tm_year = static_cast<int>(year - 1900);
	local.tm_mon = month - 1;
	local.tm_mday = day;
	local.tm_isdst = -1;
	return static_cast<int64_t>(mktime(&local));
}


bool
ParseDay(const char* text, int64_t& dayNumber)
{
	if (text == NULL)
		return false;
	int year;
	int month;
	int day;
	char extra;
	if (sscanf(text, " %4d-%2d-%2d %c", &year, &month, &day, &extra) != 3)
		return false;
	if (year < 1970 || year > 9999 || month < 1 || month > 12 || day < 1)
		return false;
	const int64_t result = DayFromCivil(year, month, day);
	// Refuses 2026-02-30: it would come back as March.
	int64_t checkYear;
	int32_t checkMonth;
	int32_t checkDay;
	CivilFromDay(result, checkYear, checkMonth, checkDay);
	if (checkMonth != month || checkDay != day)
		return false;
	dayNumber = result;
	return true;
}


int64_t
PeriodStart(int32_t period, int64_t dayNumber)
{
	if (period == kPeriodDay)
		return dayNumber;
	if (period == kPeriodMonth) {
		int64_t year;
		int32_t month;
		int32_t day;
		CivilFromDay(dayNumber, year, month, day);
		return DayFromCivil(year, month, 1);
	}
	return dayNumber - Weekday(dayNumber);
}


int64_t
PeriodMove(int32_t period, int64_t firstDay, int32_t steps)
{
	if (period == kPeriodDay)
		return firstDay + steps;
	if (period == kPeriodMonth) {
		int64_t year;
		int32_t month;
		int32_t day;
		CivilFromDay(firstDay, year, month, day);
		const int64_t index = year * 12 + (month - 1) + steps;
		return DayFromCivil(index / 12, static_cast<int32_t>(index % 12) + 1,
			1);
	}
	return firstDay + 7 * steps;
}


int64_t
PeriodEnd(int32_t period, int64_t firstDay)
{
	return PeriodMove(period, firstDay, 1);
}


static bool ParseMinute(const std::string& text, int32_t& minute);


bool
ParseLocalTime(const char* text, int64_t today, int64_t& time)
{
	const std::string all = Trim(text != NULL ? text : "");
	int64_t dayNumber = today;
	std::string clock = all;
	const size_t space = all.find(' ');
	if (space != std::string::npos) {
		if (!ParseDay(all.substr(0, space).c_str(), dayNumber))
			return false;
		clock = all.substr(space + 1);
	}
	int32_t minute;
	if (!ParseMinute(clock, minute))
		return false;
	// Local midnight, then the clock; mktime would also fix a DST gap.
	time = LocalMidnight(dayNumber) + minute * 60;
	return true;
}


void
FormatDay(int64_t dayNumber, char* buffer, size_t size)
{
	int64_t year;
	int32_t month;
	int32_t day;
	CivilFromDay(dayNumber, year, month, day);
	snprintf(buffer, size, "%04lld-%02d-%02d", static_cast<long long>(year),
		month, day);
}




// "CJC-1295 5" or "CJC-1295 5mg" or "CJC-1295 5 mg": the name, then mg.
static bool
ParsePart(const std::string& text, Part& part)
{
	std::string rest = Trim(text);
	if (rest.size() >= 2 && (rest.compare(rest.size() - 2, 2, "mg") == 0
			|| rest.compare(rest.size() - 2, 2, "MG") == 0))
		rest = Trim(rest.substr(0, rest.size() - 2));
	const size_t space = rest.find_last_of(" \t");
	if (space == std::string::npos)
		return false;
	part.name = Trim(rest.substr(0, space));
	if (part.name.empty())
		return false;
	int64_t ng;
	if (!ParseFixed(rest.c_str() + space + 1, 6, kMaxMassNg, ng) || ng == 0)
		return false;
	part.ng = ng;
	return true;
}


bool
ParseParts(const char* text, std::vector<Part>& parts)
{
	std::vector<Part> result;
	std::string all = text != NULL ? text : "";
	if (Trim(all).empty()) {
		parts.clear();
		return true;
	}
	size_t start = 0;
	while (start <= all.size()) {
		size_t comma = all.find(',', start);
		if (comma == std::string::npos)
			comma = all.size();
		Part part;
		if (!ParsePart(all.substr(start, comma - start), part))
			return false;
		result.push_back(part);
		start = comma + 1;
	}
	parts.swap(result);
	return true;
}


std::string
FormatParts(const std::vector<Part>& parts)
{
	std::string text;
	for (const Part& part : parts) {
		char number[32];
		FormatFixed(MulDivRound(part.ng, 1, kNgPerMcg), 3, number,
			sizeof(number));
		if (!text.empty())
			text += ", ";
		text += part.name + " " + number;
	}
	return text;
}


std::string
EncodeParts(const std::vector<Part>& parts)
{
	std::string text;
	for (const Part& part : parts) {
		std::string name;
		for (char c : part.name) {
			if (c != '\t' && c != '\n')
				name += c;
		}
		text += name + "\t" + std::to_string(part.ng) + "\n";
	}
	return text;
}


std::vector<Part>
DecodeParts(const std::string& text)
{
	std::vector<Part> parts;
	size_t start = 0;
	while (start < text.size()) {
		size_t end = text.find('\n', start);
		if (end == std::string::npos)
			end = text.size();
		const std::string line = text.substr(start, end - start);
		const size_t tab = line.find('\t');
		if (tab != std::string::npos) {
			Part part;
			part.name = line.substr(0, tab);
			part.ng = strtoll(line.c_str() + tab + 1, NULL, 10);
			if (part.ng > 0)
				parts.push_back(part);
		}
		start = end + 1;
	}
	return parts;
}


int64_t
PartDoseNg(const Med& med, const Part& part)
{
	if (med.mix.vialNg <= 0)
		return 0;
	return MulDivRound(med.mix.doseNg, part.ng, med.mix.vialNg);
}


int64_t
PartsNg(const std::vector<Part>& parts)
{
	int64_t sum = 0;
	for (const Part& part : parts)
		sum += part.ng;
	return sum;
}


int64_t
DrawNlFor(const Mix& mix)
{
	if (mix.vialNg <= 0 || mix.waterNl <= 0 || mix.doseNg <= 0)
		return 0;
	return DrawNl(mix.vialNg, mix.waterNl, mix.doseNg);
}


int64_t
InsulinNl(int64_t amount, int32_t unitsPerMl)
{
	if (amount <= 0 || unitsPerMl <= 0)
		return 0;
	// amount / 100 units, / unitsPerMl mL, * 1000000 nL.
	return MulDivRound(amount, 10000, unitsPerMl);
}


// "8", "08:00" or "21:30".
static bool
ParseMinute(const std::string& text, int32_t& minute)
{
	const std::string trimmed = Trim(text);
	int hours;
	int minutes = 0;
	char extra;
	const int got = sscanf(trimmed.c_str(), "%2d:%2d%c", &hours, &minutes,
		&extra);
	if (got == 1) {
		if (sscanf(trimmed.c_str(), "%2d%c", &hours, &extra) != 1)
			return false;
	} else if (got != 2) {
		return false;
	}
	if (trimmed.empty() || trimmed[0] < '0' || trimmed[0] > '9')
		return false;
	if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59)
		return false;
	minute = hours * 60 + minutes;
	return true;
}


bool
ParseTimes(const char* text, std::vector<int32_t>& times)
{
	std::vector<int32_t> result;
	const std::string all = text != NULL ? text : "";
	if (Trim(all).empty()) {
		times.clear();
		return true;
	}
	size_t start = 0;
	while (start <= all.size()) {
		size_t comma = all.find(',', start);
		if (comma == std::string::npos)
			comma = all.size();
		int32_t minute;
		if (!ParseMinute(all.substr(start, comma - start), minute))
			return false;
		result.push_back(minute);
		start = comma + 1;
	}
	if (result.size() > static_cast<size_t>(kMaxTimesPerDay))
		return false;
	std::sort(result.begin(), result.end());
	for (size_t i = 1; i < result.size(); i++) {
		if (result[i] == result[i - 1])
			return false;
	}
	times.swap(result);
	return true;
}


void
FormatMinute(int32_t minute, char* buffer, size_t size)
{
	snprintf(buffer, size, "%02d:%02d", minute / 60, minute % 60);
}


std::string
FormatTimes(const std::vector<int32_t>& times)
{
	std::string text;
	for (int32_t minute : times) {
		char buffer[16];
		FormatMinute(minute, buffer, sizeof(buffer));
		if (!text.empty())
			text += ", ";
		text += buffer;
	}
	return text;
}


int32_t
DosesOn(const Med& med, int64_t dayNumber)
{
	if (!med.active || dayNumber < med.startDay)
		return 0;
	if (med.endDay >= 0 && dayNumber > med.endDay)
		return 0;
	int32_t times = med.times.empty() ? med.timesPerDay
		: static_cast<int32_t>(med.times.size());
	if (times < 1)
		times = 1;
	if (times > kMaxTimesPerDay)
		times = kMaxTimesPerDay;

	switch (med.repeat) {
		case kEveryNDays:
		{
			const int64_t every = med.everyDays < 1 ? 1 : med.everyDays;
			return (dayNumber - med.startDay) % every == 0 ? times : 0;
		}
		case kOnWeekdays:
			return (med.weekdays >> Weekday(dayNumber)) & 1 ? times : 0;
		default:
			return times;
	}
}


Totals
Scheduled(const Med& med, int64_t fromDay, int64_t toDay)
{
	Totals totals = {};
	for (int64_t dayNumber = fromDay; dayNumber < toDay; dayNumber++)
		totals.doses += DosesOn(med, dayNumber);
	if (med.kind == kVialMed) {
		totals.ng = totals.doses * med.mix.doseNg;
		totals.nl = totals.doses * DrawNlFor(med.mix);
	}
	return totals;
}


int32_t
TakenOn(const Book& book, int64_t medId, int64_t dayNumber)
{
	int32_t taken = 0;
	for (const Dose& dose : book.doses) {
		if (dose.medId == medId && LocalDay(dose.time) == dayNumber)
			taken++;
	}
	return taken;
}


int64_t
VialLeftNg(const Book& book, const Med& med)
{
	int64_t left = med.mix.vialNg;
	for (const Dose& dose : book.doses) {
		if (dose.medId == med.id && dose.time >= med.vialTime)
			left -= dose.doseNg;
	}
	return left > 0 ? left : 0;
}


int64_t
SupplyLeft(const Book& book, const Med& med)
{
	int64_t left = med.supply;
	for (const Dose& dose : book.doses) {
		if (dose.medId == med.id && dose.time >= med.vialTime)
			left -= dose.amount;
	}
	return left > 0 ? left : 0;
}


int64_t
DosesLeft(const Book& book, const Med& med)
{
	if (med.kind == kVialMed) {
		if (med.mix.doseNg <= 0)
			return 0;
		return VialLeftNg(book, med) / med.mix.doseNg;
	}
	if (med.amount <= 0)
		return 0;
	return SupplyLeft(book, med) / med.amount;
}


// The first day left doses cannot cover every dose due.
static int64_t
ShortDay(const Book& book, const Med& med, int64_t today, int64_t left)
{
	if (!med.active)
		return -1;
	for (int64_t offset = 0; offset < kLookAheadDays; offset++) {
		const int64_t dayNumber = today + offset;
		int64_t due = DosesOn(med, dayNumber);
		if (offset == 0) {
			due -= TakenOn(book, med.id, today);
			if (due < 0)
				due = 0;
		}
		if (due > left)
			return dayNumber;
		left -= due;
	}
	return -1;
}


int64_t
RunsOutDay(const Book& book, const Med& med, int64_t today)
{
	return ShortDay(book, med, today, DosesLeft(book, med));
}


int64_t
DosesPerContainer(const Med& med)
{
	if (med.kind == kVialMed)
		return med.mix.doseNg > 0 ? med.mix.vialNg / med.mix.doseNg : 0;
	return med.amount > 0 ? med.perContainer / med.amount : 0;
}


int64_t
DosesLeftWithStock(const Book& book, const Med& med)
{
	const int32_t stock = med.stock > 0 ? med.stock : 0;
	return DosesLeft(book, med) + stock * DosesPerContainer(med);
}


int64_t
StockRunsOutDay(const Book& book, const Med& med, int64_t today)
{
	return ShortDay(book, med, today, DosesLeftWithStock(book, med));
}


bool
SupplyKnown(const Med& med)
{
	return med.kind == kVialMed || med.supply > 0 || med.stock > 0;
}


bool
IsRunningLow(const Book& book, const Med& med, int64_t today)
{
	if (!med.active || med.warnDays <= 0 || !SupplyKnown(med))
		return false;
	if (med.endDay >= 0 && today > med.endDay)
		return false;
	const int64_t shortDay = StockRunsOutDay(book, med, today);
	return shortDay >= 0 && shortDay - today <= med.warnDays;
}


void
OpenNewContainer(const Book& book, Med& med, int64_t now)
{
	if (med.kind == kCountMed)
		med.supply = SupplyLeft(book, med) + med.perContainer;
	else if (med.kind == kInsulinMed && med.perContainer > 0)
		med.supply = med.perContainer;
	med.vialTime = now;
	if (med.stock > 0)
		med.stock--;
}


Med*
FindMed(Book& book, int64_t id)
{
	for (Med& med : book.meds) {
		if (med.id == id)
			return &med;
	}
	return NULL;
}


const Med*
FindMed(const Book& book, int64_t id)
{
	for (const Med& med : book.meds) {
		if (med.id == id)
			return &med;
	}
	return NULL;
}


static Med&
AddMed(Book& book, const std::string& name, int64_t now)
{
	if (book.nextId < 1)
		book.nextId = 1;
	Med med = {};
	med.id = book.nextId++;
	med.name = name;
	med.repeat = kEveryDay;
	med.everyDays = 2;
	med.weekdays = kAllWeekdays;
	med.timesPerDay = 1;
	med.amount = kAmountScale;
	med.unitsPerMl = kDefaultUnitsPerMl;
	med.warnDays = kDefaultWarnDays;
	med.startDay = LocalDay(now);
	med.endDay = -1;
	med.vialTime = now;
	med.active = true;
	book.meds.push_back(med);
	return book.meds.back();
}


Med&
AddVialMed(Book& book, const std::string& name, const Mix& mix, int64_t now)
{
	Med& med = AddMed(book, name, now);
	med.kind = kVialMed;
	med.mix = mix;
	return med;
}


Med&
AddCountMed(Book& book, const std::string& name,
	const std::string& doseLabel, int64_t now)
{
	Med& med = AddMed(book, name, now);
	med.kind = kCountMed;
	med.doseLabel = doseLabel;
	return med;
}


Med&
AddInsulinMed(Book& book, const std::string& name, int64_t now)
{
	Med& med = AddMed(book, name, now);
	med.kind = kInsulinMed;
	med.mix.syringe = kPenDevice;
	med.askAmount = true;
	return med;
}


void
RemoveMed(Book& book, int64_t id)
{
	for (size_t i = 0; i < book.meds.size(); i++) {
		if (book.meds[i].id == id) {
			book.meds.erase(book.meds.begin() + i);
			break;
		}
	}
	// A medication's doses go with it, as the database's cascade does.
	std::vector<Dose> kept;
	for (const Dose& dose : book.doses) {
		if (dose.medId != id)
			kept.push_back(dose);
	}
	book.doses.swap(kept);
}


static Dose&
NewDose(Book& book, const Med& med, int64_t now)
{
	if (book.nextId < 1)
		book.nextId = 1;
	Dose dose = {};
	dose.id = book.nextId++;
	dose.medId = med.id;
	dose.time = now;
	book.doses.push_back(dose);
	return book.doses.back();
}


Dose&
AddDose(Book& book, const Med& med, int64_t now)
{
	if (med.kind != kVialMed)
		return AddDoseOf(book, med, med.amount, now);
	Dose& dose = NewDose(book, med, now);
	dose.doseNg = med.mix.doseNg;
	dose.drawNl = DrawNlFor(med.mix);
	return dose;
}


Dose&
AddDoseOf(Book& book, const Med& med, int64_t amount, int64_t now)
{
	Dose& dose = NewDose(book, med, now);
	dose.amount = amount;
	if (med.kind == kInsulinMed)
		dose.drawNl = InsulinNl(amount, med.unitsPerMl);
	return dose;
}


void
RemoveDose(Book& book, int64_t id)
{
	for (size_t i = 0; i < book.doses.size(); i++) {
		if (book.doses[i].id == id) {
			book.doses.erase(book.doses.begin() + i);
			return;
		}
	}
}

bool
ParseGlucose(const char* text, bool mmol, int32_t& deciMgDl)
{
	int64_t value;
	if (mmol) {
		// Hundredths of mmol/L, then tenths of mg/dL: x 18.0182 / 10.
		if (!ParseFixed(text, 2, 100000, value))
			return false;
		value = MulDivRound(value, 180182, 100000);
	} else if (!ParseFixed(text, 1, kMaxGlucoseDeci, value)) {
		return false;
	}
	if (value <= 0 || value > kMaxGlucoseDeci)
		return false;
	deciMgDl = static_cast<int32_t>(value);
	return true;
}


void
FormatGlucose(int32_t deciMgDl, bool mmol, char* buffer, size_t size)
{
	if (mmol) {
		// Tenths of mmol/L: x 10 / 18.0182.
		FormatFixed(MulDivRound(deciMgDl, 10000, 180182), 1, buffer, size);
		return;
	}
	FormatFixed(MulDivRound(deciMgDl, 1, 10), 0, buffer, size);
}


const char*
TagName(int32_t tag)
{
	switch (tag) {
		case kTagFasting:
			return "Fasting";
		case kTagBeforeMeal:
			return "Before a meal";
		case kTagAfterMeal:
			return "After a meal";
		case kTagBedtime:
			return "Bedtime";
		case kTagSensor:
			return "Sensor";
		default:
			return "Other";
	}
}


Reading&
AddReading(Book& book, int64_t time, int32_t deciMgDl, int32_t tag,
	const std::string& note)
{
	if (book.nextId < 1)
		book.nextId = 1;
	Reading reading = {};
	reading.id = book.nextId++;
	reading.time = time;
	reading.deciMgDl = deciMgDl;
	reading.tag = tag >= 0 && tag < kTagCount ? tag : kTagOther;
	reading.note = note;
	// The book keeps readings oldest first: a reading entered for an
	// earlier time goes in its place.
	auto place = std::upper_bound(book.readings.begin(), book.readings.end(),
		reading, [](const Reading& a, const Reading& b) {
			return a.time < b.time;
		});
	return *book.readings.insert(place, reading);
}


void
RemoveReading(Book& book, int64_t id)
{
	for (size_t i = 0; i < book.readings.size(); i++) {
		if (book.readings[i].id == id) {
			book.readings.erase(book.readings.begin() + i);
			return;
		}
	}
}


ReadingStats
StatsBetween(const Book& book, int64_t fromTime, int64_t toTime,
	int32_t lowDeci, int32_t highDeci)
{
	ReadingStats stats = {};
	for (const Reading& reading : book.readings) {
		if (reading.time < fromTime || reading.time >= toTime)
			continue;
		const int32_t value = reading.deciMgDl;
		if (stats.count == 0 || value < stats.minDeci)
			stats.minDeci = value;
		if (stats.count == 0 || value > stats.maxDeci)
			stats.maxDeci = value;
		stats.count++;
		stats.sumDeci += value;
		if (value < lowDeci)
			stats.below++;
		else if (value > highDeci)
			stats.above++;
		else
			stats.inRange++;
	}
	return stats;
}


int32_t
AverageDeci(const ReadingStats& stats)
{
	if (stats.count == 0)
		return 0;
	return static_cast<int32_t>(MulDivRound(stats.sumDeci, 1, stats.count));
}


std::string
CsvField(const std::string& text)
{
	if (text.find_first_of(",\"\r\n") == std::string::npos)
		return text;
	std::string quoted = "\"";
	for (char c : text) {
		if (c == '"')
			quoted += '"';
		quoted += c;
	}
	return quoted + "\"";
}


static std::string
CsvTime(int64_t time)
{
	const time_t seconds = static_cast<time_t>(time);
	struct tm local;
	if (localtime_r(&seconds, &local) == NULL)
		return std::to_string(time);
	char buffer[32];
	strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &local);
	return buffer;
}


struct CsvRow {
	int64_t		time;
	std::string	line;
};


static std::string
DoseCsvLine(const Med& med, const Dose& dose)
{
	char amount[32];
	std::string unit;
	if (med.kind == kVialMed) {
		FormatFixed(MulDivRound(dose.doseNg, 1, kNgPerMcg), 3, amount,
			sizeof(amount));
		unit = "mg";
	} else {
		FormatFixed(dose.amount, 2, amount, sizeof(amount));
		unit = med.kind == kInsulinMed ? "units" : med.doseLabel;
	}
	return CsvTime(dose.time) + ",dose," + CsvField(med.name) + ","
		+ amount + "," + CsvField(unit) + ",,";
}


static std::string
ReadingCsvLine(const Reading& reading, bool mmol)
{
	char value[32];
	FormatGlucose(reading.deciMgDl, mmol, value, sizeof(value));
	return CsvTime(reading.time) + ",glucose,," + value + ","
		+ (mmol ? "mmol/L" : "mg/dL") + "," + CsvField(TagName(reading.tag))
		+ "," + CsvField(reading.note);
}


std::string
ExportCsv(const Book& book, bool mmol)
{
	std::vector<CsvRow> rows;
	for (const Dose& dose : book.doses) {
		const Med* med = FindMed(book, dose.medId);
		if (med != NULL)
			rows.push_back({dose.time, DoseCsvLine(*med, dose)});
	}
	for (const Reading& reading : book.readings)
		rows.push_back({reading.time, ReadingCsvLine(reading, mmol)});
	std::stable_sort(rows.begin(), rows.end(),
		[](const CsvRow& a, const CsvRow& b) { return a.time < b.time; });
	std::string text = "time,what,name,amount,unit,tag,note\n";
	for (const CsvRow& row : rows)
		text += row.line + "\n";
	return text;
}

}	// namespace dose
