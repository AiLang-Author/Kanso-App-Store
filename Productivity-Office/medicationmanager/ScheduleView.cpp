/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "ScheduleView.h"

#include <Button.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <StringView.h>
#include <TextView.h>

#include <ctime>

#include "Format.h"
#include "TrackerHost.h"

using namespace dose;

enum {
	kMsgPeriod = 'sper',
	kMsgEarlier = 'sear',
	kMsgToday = 'stdy',
	kMsgLater = 'slat'
};


static int64_t
Today()
{
	return LocalDay(static_cast<int64_t>(time(NULL)));
}


ScheduleView::ScheduleView(TrackerHost* host)
	:
	BGroupView("Schedule", B_VERTICAL),
	fHost(host),
	fPeriod(kWeek),
	fFirstDay(0),
	fShownToday(-1)
{
	SetFlags(Flags() | B_PULSE_NEEDED);

	BPopUpMenu* periodMenu = new BPopUpMenu("period");
	const char* periods[] = { "Day", "Week", "Month" };
	for (int32 i = 0; i < 3; i++) {
		BMessage* message = new BMessage(kMsgPeriod);
		message->AddInt32("period", i);
		BMenuItem* item = new BMenuItem(periods[i], message);
		item->SetMarked(i == fPeriod);
		periodMenu->AddItem(item);
	}
	fPeriodField = new BMenuField("period", "Show:", periodMenu);
	fEarlier = new BButton("earlier", "Earlier", new BMessage(kMsgEarlier));
	fToday = new BButton("today", "Today", new BMessage(kMsgToday));
	fLater = new BButton("later", "Later", new BMessage(kMsgLater));
	fRangeLabel = new BStringView("range", "");

	fText = new BTextView("schedule");
	fText->MakeEditable(false);
	fText->SetWordWrap(false);
	fText->SetStylable(true);
	fText->AdoptSystemColors();
	fText->SetTabWidth(be_plain_font->StringWidth("m") * 14);
	BScrollView* scroll = new BScrollView("schedule_scroll", fText, 0, false,
		true);
	font_height height;
	be_plain_font->GetHeight(&height);
	scroll->SetExplicitMinSize(BSize(be_plain_font->StringWidth("m") * 50,
		(height.ascent + height.descent + height.leading) * 16));

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGroup(B_HORIZONTAL)
			.Add(fPeriodField)
			.Add(fEarlier)
			.Add(fToday)
			.Add(fLater)
			.Add(fRangeLabel)
			.AddGlue()
		.End()
		.Add(scroll);

	_GoToday();
}


void
ScheduleView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fPeriodField->Menu()->SetTargetForItems(this);
	fEarlier->SetTarget(this);
	fToday->SetTarget(this);
	fLater->SetTarget(this);
	Refresh();
}


void
ScheduleView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgPeriod:
		{
			int32 period;
			if (message->FindInt32("period", &period) == B_OK)
				SetPeriod(period);
			break;
		}
		case kMsgEarlier:
			_Move(-1);
			break;
		case kMsgToday:
			_GoToday();
			Refresh();
			break;
		case kMsgLater:
			_Move(1);
			break;
		default:
			BGroupView::MessageReceived(message);
			break;
	}
}


// At midnight the "today" marks move: show the schedule again.
void
ScheduleView::Pulse()
{
	if (Today() != fShownToday)
		fHost->BookChanged();
}


void
ScheduleView::SetPeriod(int32 period)
{
	if (period < kDay || period > kMonth)
		period = kWeek;
	fPeriod = period;
	BMenuItem* item = fPeriodField->Menu()->ItemAt(period);
	if (item != NULL)
		item->SetMarked(true);
	_GoToday();
	Refresh();
}


void
ScheduleView::_GoToday()
{
	fFirstDay = PeriodStart(fPeriod, Today());
}


void
ScheduleView::_Move(int32 steps)
{
	fFirstDay = PeriodMove(fPeriod, fFirstDay, steps);
	Refresh();
}


void
ScheduleView::_Range(int64_t& from, int64_t& to) const
{
	from = fFirstDay;
	to = PeriodEnd(fPeriod, fFirstDay);
}


void
ScheduleView::_AppendBold(BString& text, const BString& part)
{
	Bold bold;
	bold.start = text.Length();
	text << part;
	bold.end = text.Length();
	fBold.push_back(bold);
}


void
ScheduleView::_AppendDay(BString& text, int64_t day, int64_t today)
{
	const Book& book = fHost->Meds().Data();
	BString heading;
	AppendDay(heading, day);
	if (day == today)
		heading << "  (today)";
	_AppendBold(text, heading);
	text << "\n";

	bool any = false;
	for (const Med& med : book.meds) {
		const int32 due = DosesOn(med, day);
		const int32 taken = day <= today ? TakenOn(book, med.id, day) : 0;
		if (due == 0 && taken == 0)
			continue;
		any = true;
		// The short columns first, so the long dose text ends the line.
		text << "  " << med.name.c_str() << "\t";
		if (day <= today)
			text << taken << " of " << due << " taken";
		else
			text << "due";
		text << "\t";
		// Clock times say how many; otherwise the count does.
		if (due > 1 && med.times.empty())
			text << due << " times: ";
		AppendMedDose(text, med);
		if (!med.times.empty())
			text << " at " << FormatTimes(med.times).c_str();
		if (day == med.endDay)
			text << "  (last day of the cycle)";
		text << "\n";
	}
	if (!any)
		text << "  Nothing due\n";
}


// What runs out within its warning days, stock and all, before the days.
void
ScheduleView::_AppendLow(BString& text, int64_t today)
{
	const Book& book = fHost->Meds().Data();
	bool any = false;
	for (const Med& med : book.meds) {
		if (!IsRunningLow(book, med, today))
			continue;
		if (!any) {
			_AppendBold(text, BString("Running low"));
			text << "\n";
			any = true;
		}
		text << "  ";
		AppendLowLine(text, book, med, today);
		text << "\n";
	}
	if (any)
		text << "\n";
}


void
ScheduleView::_AppendTotals(BString& text, int64_t from, int64_t to)
{
	const Book& book = fHost->Meds().Data();
	const char* name = fPeriod == kDay ? "the day"
		: fPeriod == kMonth ? "the month" : "the week";
	BString heading("Totals for ");
	heading << name;
	text << "\n";
	_AppendBold(text, heading);
	text << "\n";

	std::vector<int64_t> syringeNl(kSyringeCount, 0);
	for (const Med& med : book.meds) {
		const Totals totals = Scheduled(med, from, to);
		int64_t taken = 0;
		int64_t takenAmount = 0;
		for (const Dose& dose : book.doses) {
			const int64_t day = LocalDay(dose.time);
			if (dose.medId == med.id && day >= from && day < to) {
				taken++;
				takenAmount += dose.amount;
			}
		}
		if (totals.doses == 0 && taken == 0)
			continue;
		text << "  " << med.name.c_str() << "\t" << taken << " taken\t"
			<< totals.doses << (totals.doses == 1 ? " dose" : " doses")
			<< " due";
		if (med.kind == kVialMed && totals.doses > 0) {
			const Syringe& syringe = kSyringes[med.mix.syringe];
			text << ", ";
			AppendReading(text, syringe, totals.nl);
			text << ", ";
			AppendMass(text, totals.ng);
			AppendParts(text, med, totals.ng);
			const int64_t vials = med.mix.vialNg > 0
				? (totals.ng + med.mix.vialNg - 1) / med.mix.vialNg : 0;
			text << ", " << vials << (vials == 1 ? " vial" : " vials");
			if (med.mix.syringe >= 0 && med.mix.syringe < kSyringeCount)
				syringeNl[med.mix.syringe] += totals.nl;
		} else if (med.kind == kCountMed && totals.doses > 0) {
			text << ", ";
			AppendAmount(text, totals.doses * med.amount);
			if (!med.doseLabel.empty())
				text << " x " << med.doseLabel.c_str();
		} else if (med.kind == kInsulinMed) {
			if (!med.askAmount && totals.doses > 0) {
				text << ", ";
				AppendAmount(text, totals.doses * med.amount);
				text << " units due";
			}
			text << ", ";
			AppendAmount(text, takenAmount);
			text << " units taken";
		}
		text << "\n";
	}

	// All the peptides drawn with one kind of syringe, added up.
	bool heading2 = false;
	for (int32 i = 0; i < kSyringeCount; i++) {
		if (syringeNl[i] == 0)
			continue;
		if (!heading2) {
			text << "\n";
			_AppendBold(text, BString("All peptides, by syringe"));
			text << "\n";
			heading2 = true;
		}
		text << "  ";
		AppendReading(text, kSyringes[i], syringeNl[i]);
		text << " (";
		AppendMl(text, syringeNl[i]);
		text << ") on " << kSyringes[i].name << "\n";
	}
}


void
ScheduleView::_Show(const BString& text)
{
	fText->SetText(text.String());
	rgb_color color = ui_color(B_DOCUMENT_TEXT_COLOR);
	fText->SetFontAndColor(0, text.Length(), be_plain_font, B_FONT_ALL,
		&color);
	for (const Bold& bold : fBold) {
		fText->SetFontAndColor(bold.start, bold.end, be_bold_font, B_FONT_ALL,
			&color);
	}
}


void
ScheduleView::Refresh()
{
	int64_t from;
	int64_t to;
	_Range(from, to);
	const int64_t today = Today();
	fShownToday = today;

	BString range;
	AppendDay(range, from);
	if (to - from > 1) {
		range << " to ";
		AppendDay(range, to - 1);
	}
	fRangeLabel->SetText(range.String());

	// One tab stop wide enough for the longest name and the taken count.
	float column = fText->StringWidth("  0 of 4 taken   ");
	for (const Med& med : fHost->Meds().Data().meds) {
		const float width = fText->StringWidth(med.name.c_str())
			+ fText->StringWidth("    ");
		if (width > column)
			column = width;
	}
	fText->SetTabWidth(column);

	fBold.clear();
	BString text;
	if (fHost->Meds().Data().meds.empty()) {
		text << "No medications yet. Add them in the Medications tab.";
		_Show(text);
		return;
	}
	_AppendLow(text, today);
	for (int64_t day = from; day < to; day++)
		_AppendDay(text, day, today);
	_AppendTotals(text, from, to);
	_Show(text);
}
