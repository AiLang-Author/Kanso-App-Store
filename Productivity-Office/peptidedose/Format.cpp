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
AppendMedDose(BString& text, const Med& med)
{
	if (med.kind != kVialMed) {
		text << (med.doseLabel.empty() ? "1 dose" : med.doseLabel.c_str());
		return;
	}
	AppendReading(text, SyringeOf(med.mix), DrawNlFor(med.mix));
	text << " (";
	AppendMass(text, med.mix.doseNg);
	AppendParts(text, med, med.mix.doseNg);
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
	if (med.timesPerDay > 1)
		text << " (" << med.timesPerDay << " a day)";
}
