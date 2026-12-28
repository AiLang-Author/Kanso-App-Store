/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "Format.h"

#include <cstdio>
#include <ctime>

using namespace dose;

static const char* kDayNames[] = {
	"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
};


void
AppendMass(BString& text, int64_t ng)
{
	char number[32];
	if (ng >= kNgPerMg) {
		FormatFixed(MulDivRound(ng, 1, kNgPerMcg), 3, number, sizeof(number));
		text << number << " mg";
		return;
	}
	FormatFixed(MulDivRound(ng, 1, 10), 2, number, sizeof(number));
	text << number << " mcg";
}


void
AppendMl(BString& text, int64_t nl)
{
	char number[32];
	FormatFixed(MulDivRound(nl, 1, 1000), 3, number, sizeof(number));
	text << number << " mL";
}


void
AppendReading(BString& text, const Syringe& syringe, int64_t nl)
{
	char reading[64];
	FormatOnSyringe(syringe, nl, reading, sizeof(reading));
	text << reading;
}


void
AppendDay(BString& text, int64_t dayNumber)
{
	char day[32];
	FormatDay(dayNumber, day, sizeof(day));
	text << kDayNames[Weekday(dayNumber)] << " " << day;
}


void
AppendTime(BString& text, int64_t time)
{
	AppendDay(text, LocalDay(time));
	const time_t seconds = static_cast<time_t>(time);
	struct tm local;
	if (localtime_r(&seconds, &local) == NULL)
		return;
	char clock[16];
	snprintf(clock, sizeof(clock), " %02d:%02d", local.tm_hour, local.tm_min);
	text << clock;
}


static const Syringe&
SyringeOf(const Mix& mix)
{
	const int32_t index = mix.syringe >= 0 && mix.syringe < kSyringeCount
		? mix.syringe : 0;
	return kSyringes[index];
}


void
AppendAmount(BString& text, int64_t amount)
{
	char number[32];
	FormatFixed(amount < 0 ? 0 : amount, 2, number, sizeof(number));
	text << number;
}


const char*
DeviceName(const Med& med)
{
	if (med.mix.syringe == kPenDevice)
		return "Pen";
	return SyringeOf(med.mix).name;
}


void
AppendInsulinDraw(BString& text, const Med& med, int64_t amount)
{
	if (med.mix.syringe == kPenDevice)
		return;
	const Syringe& syringe = SyringeOf(med.mix);
	// An insulin syringe made for this strength reads the units as they
	// are: nothing to add.
	if (syringe.unitsPerMl == med.unitsPerMl)
		return;
	const int64_t nl = InsulinNl(amount, med.unitsPerMl);
	text << " = ";
	AppendMl(text, nl);
	if (syringe.unitsPerMl > 0) {
		text << ", ";
		AppendReading(text, syringe, nl);
		text << " on the syringe";
	}
}


static void
AppendCount(BString& text, const Med& med, int64_t amount)
{
	AppendAmount(text, amount);
	if (!med.doseLabel.empty())
		text << " x " << med.doseLabel.c_str();
}


static void
AppendUnits(BString& text, int64_t amount)
{
	AppendAmount(text, amount);
	text << (amount == kAmountScale ? " unit" : " units");
}


void
AppendMedDose(BString& text, const Med& med)
{
	if (med.kind == kCountMed) {
		AppendCount(text, med, med.amount);
		return;
	}
	if (med.kind == kInsulinMed) {
		if (med.askAmount) {
			text << "units asked each time";
			if (med.amount > 0) {
				text << ", usually ";
				AppendUnits(text, med.amount);
			}
			return;
		}
		AppendUnits(text, med.amount);
		AppendInsulinDraw(text, med, med.amount);
		return;
	}
	AppendReading(text, SyringeOf(med.mix), DrawNlFor(med.mix));
	text << " (";
	AppendMass(text, med.mix.doseNg);
	AppendParts(text, med, med.mix.doseNg);
	text << ")";
}


const char*
ContainerName(const Med& med, int64_t count)
{
	const bool one = count == 1;
	if (med.kind == kVialMed)
		return one ? "vial" : "vials";
	if (med.kind == kInsulinMed)
		return one ? "pen" : "pens";
	return one ? "bottle" : "bottles";
}


void
AppendLowLine(BString& text, const Book& book, const Med& med, int64_t today)
{
	const int64_t shortDay = StockRunsOutDay(book, med, today);
	text << med.name.c_str() << ": ";
	if (shortDay <= today) {
		text << "not enough left for today's doses.";
	} else {
		const int64_t days = shortDay - today;
		text << "enough until ";
		AppendDay(text, shortDay - 1);
		text << ", " << days << (days == 1 ? " day" : " days") << " from now.";
	}
	if (med.stock > 0)
		text << " " << med.stock << " " << ContainerName(med, med.stock)
			<< " in stock.";
	else
		text << " None in stock.";
}


void
AppendTakenDose(BString& text, const Med& med, const Dose& dose)
{
	if (med.kind == kCountMed) {
		AppendCount(text, med, dose.amount);
		return;
	}
	if (med.kind == kInsulinMed) {
		AppendUnits(text, dose.amount);
		return;
	}
	AppendReading(text, SyringeOf(med.mix), dose.drawNl);
	text << " (";
	AppendMass(text, dose.doseNg);
	AppendParts(text, med, dose.doseNg);
	text << ")";
}


void
AppendParts(BString& text, const Med& med, int64_t doseNg)
{
	if (med.parts.size() < 2 || med.mix.vialNg <= 0)
		return;
	text << ": ";
	bool first = true;
	for (const Part& part : med.parts) {
		text << (first ? "" : " + ");
		AppendMass(text, MulDivRound(doseNg, part.ng, med.mix.vialNg));
		text << " " << part.name.c_str();
		first = false;
	}
}


void
AppendMixSummary(BString& text, const Mix& mix)
{
	AppendMass(text, mix.vialNg);
	text << " in ";
	AppendMl(text, mix.waterNl);
	text << ", ";
	AppendMass(text, mix.doseNg);
	text << " = ";
	AppendReading(text, SyringeOf(mix), DrawNlFor(mix));
	text << " on " << SyringeOf(mix).name;
}


void
AppendRepeat(BString& text, const Med& med)
{
	switch (med.repeat) {
		case kEveryNDays:
			text << "Every " << med.everyDays << " days";
			break;
		case kOnWeekdays:
		{
			bool first = true;
			for (int32 day = 0; day < 7; day++) {
				if (((med.weekdays >> day) & 1) == 0)
					continue;
				text << (first ? "" : ", ") << kDayNames[day];
				first = false;
			}
			if (first)
				text << "No days chosen";
			break;
		}
		default:
			text << "Every day";
			break;
	}
	if (!med.times.empty())
		text << " at " << FormatTimes(med.times).c_str();
	else if (med.timesPerDay > 1)
		text << " (" << med.timesPerDay << " a day)";
}
