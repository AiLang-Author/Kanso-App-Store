/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "ReadingsView.h"

#include <Alert.h>
#include <Button.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>

#include <ctime>

#include "Format.h"
#include "GlucoseChart.h"
#include "SensorImport.h"
#include "TrackerHost.h"

using namespace dose;

enum {
	kMsgRecord = 'rrec',
	kMsgTag = 'rtag',
	kMsgPeriod = 'rper',
	kMsgEarlier = 'rear',
	kMsgToday = 'rtdy',
	kMsgLater = 'rlat',
	kMsgUnits = 'runi',
	kMsgRange = 'rrng',
	kMsgSelect = 'rsel',
	kMsgRemove = 'rrem',
	kMsgRemoveAnswer = 'rrma',
	kMsgExport = 'rexp',
	kMsgExportTo = 'rext',
	kMsgImport = 'rimp',
	kMsgImportFrom = 'rimf'
};

// A sensor file of more than this is not a few months of readings.
static const off_t kMaxImportBytes = 64 * 1024 * 1024;


static int64_t
Now()
{
	return static_cast<int64_t>(time(NULL));
}


ReadingsView::ReadingsView(TrackerHost* host, const BMessage& settings)
	:
	BGroupView("Readings", B_VERTICAL),
	fHost(host),
	fMmol(false),
	fLow(kDefaultLowDeci),
	fHigh(kDefaultHighDeci),
	fPeriod(kPeriodWeek),
	fFirstDay(0),
	fTag(kTagOther),
	fSavePanel(NULL),
	fOpenPanel(NULL)
{
	_Restore(settings);
	_BuildLayout();
	fFirstDay = PeriodStart(fPeriod, LocalDay(Now()));
}


ReadingsView::~ReadingsView()
{
	delete fSavePanel;
	delete fOpenPanel;
}


void
ReadingsView::_Restore(const BMessage& settings)
{
	bool mmol;
	if (settings.FindBool("glucose_mmol", &mmol) == B_OK)
		fMmol = mmol;
	int32 low;
	int32 high;
	if (settings.FindInt32("glucose_low", &low) == B_OK
		&& settings.FindInt32("glucose_high", &high) == B_OK
		&& low > 0 && low < high && high <= kMaxGlucoseDeci) {
		fLow = low;
		fHigh = high;
	}
	int32 period;
	if (settings.FindInt32("readings_period", &period) == B_OK
		&& period >= kPeriodDay && period <= kPeriodMonth)
		fPeriod = period;
}


void
ReadingsView::SaveTo(BMessage& settings) const
{
	settings.AddBool("glucose_mmol", fMmol);
	settings.AddInt32("glucose_low", fLow);
	settings.AddInt32("glucose_high", fHigh);
	settings.AddInt32("readings_period", fPeriod);
}


void
ReadingsView::_BuildLayout()
{
	fValue = new BTextControl("value", "Glucose:", "", new BMessage(kMsgRecord));
	fValue->SetToolTip("The meter's reading. Press Enter or Record reading.");
	fUnitLabel = new BStringView("unit", fMmol ? "mmol/L" : "mg/dL");

	BPopUpMenu* tagMenu = new BPopUpMenu("tag");
	// Sensor readings come from an import, not from this menu.
	for (int32 tag = 0; tag < kTagSensor; tag++) {
		BMessage* message = new BMessage(kMsgTag);
		message->AddInt32("tag", tag);
		BMenuItem* item = new BMenuItem(TagName(tag), message);
		item->SetMarked(tag == fTag);
		tagMenu->AddItem(item);
	}
	fTagField = new BMenuField("tag", "When taken:", tagMenu);
	fWhen = new BTextControl("when", "Time:", "", NULL);
	fWhen->SetToolTip("Empty for now. Or a time today, as 07:30, or a day "
		"and time, as 2026-12-28 07:30.");
	fNote = new BTextControl("note", "Note:", "", NULL);
	fNote->SetToolTip("Anything to remember with it: a meal, exercise, "
		"feeling unwell.");
	fRecord = new BButton("record", "Record reading", new BMessage(kMsgRecord));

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
	fRangeLabel = new BStringView("range_label", "");

	BPopUpMenu* unitsMenu = new BPopUpMenu("units");
	const char* units[] = { "mg/dL", "mmol/L" };
	for (int32 i = 0; i < 2; i++) {
		BMessage* message = new BMessage(kMsgUnits);
		message->AddBool("mmol", i == 1);
		BMenuItem* item = new BMenuItem(units[i], message);
		item->SetMarked((i == 1) == fMmol);
		unitsMenu->AddItem(item);
	}
	fUnitsField = new BMenuField("units", "Units:", unitsMenu);
	fLowField = new BTextControl("low", "Target from:", "",
		new BMessage(kMsgRange));
	fHighField = new BTextControl("high", "to:", "", new BMessage(kMsgRange));
	fLowField->SetToolTip("The target range your clinician gave you. "
		"Readings inside it count as in range.");
	fHighField->SetToolTip("The top of the target range.");

	fStats = new BTextView("stats");
	fStats->MakeEditable(false);
	fStats->SetWordWrap(true);
	fStats->AdoptSystemColors();
	font_height height;
	be_plain_font->GetHeight(&height);
	const float line = height.ascent + height.descent + height.leading;
	fStats->SetExplicitMinSize(BSize(be_plain_font->StringWidth("m") * 30,
		line * 2));

	fChart = new GlucoseChart();

	fList = new BListView("readings_list");
	fList->SetSelectionMessage(new BMessage(kMsgSelect));
	BScrollView* listScroll = new BScrollView("readings_scroll", fList, 0,
		false, true);
	listScroll->SetExplicitMinSize(BSize(B_SIZE_UNSET, line * 5));
	fRemove = new BButton("remove", "Remove" B_UTF8_ELLIPSIS,
		new BMessage(kMsgRemove));
	fRemove->SetToolTip("Removes the chosen reading.");
	fExport = new BButton("export", "Export CSV" B_UTF8_ELLIPSIS,
		new BMessage(kMsgExport));
	fExport->SetToolTip("Saves every dose and reading as a CSV file, for a "
		"spreadsheet or to show your clinician.");
	fImport = new BButton("import", "Import sensor CSV" B_UTF8_ELLIPSIS,
		new BMessage(kMsgImport));
	fImport->SetToolTip("Adds the readings from a Dexcom Clarity or LibreView "
		"CSV export. Readings already here are skipped, so a newer export "
		"can be imported again.");

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGroup(B_HORIZONTAL)
			.Add(fValue)
			.Add(fUnitLabel)
			.Add(fTagField)
			.Add(fWhen)
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fNote, 3)
			.Add(fRecord)
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fPeriodField)
			.Add(fEarlier)
			.Add(fToday)
			.Add(fLater)
			.Add(fRangeLabel)
			.AddGlue()
			.Add(fUnitsField)
			.Add(fLowField)
			.Add(fHighField)
		.End()
		.Add(fStats)
		.Add(fChart, 3)
		.Add(listScroll, 1)
		.AddGroup(B_HORIZONTAL)
			.Add(fRemove)
			.AddGlue()
			.Add(fImport)
			.Add(fExport)
		.End();
	_ShowRangeFields();
}


void
ReadingsView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fValue->SetTarget(this);
	fTagField->Menu()->SetTargetForItems(this);
	fRecord->SetTarget(this);
	fPeriodField->Menu()->SetTargetForItems(this);
	fEarlier->SetTarget(this);
	fToday->SetTarget(this);
	fLater->SetTarget(this);
	fUnitsField->Menu()->SetTargetForItems(this);
	fLowField->SetTarget(this);
	fHighField->SetTarget(this);
	fList->SetTarget(this);
	fRemove->SetTarget(this);
	fExport->SetTarget(this);
	fImport->SetTarget(this);
	Refresh();
}


void
ReadingsView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgRecord:
			_Record();
			break;
		case kMsgTag:
			message->FindInt32("tag", &fTag);
			break;
		case kMsgPeriod:
		{
			int32 period;
			if (message->FindInt32("period", &period) == B_OK)
				_SetPeriod(period);
			break;
		}
		case kMsgEarlier:
			_Move(-1);
			break;
		case kMsgToday:
			fFirstDay = PeriodStart(fPeriod, LocalDay(Now()));
			Refresh();
			break;
		case kMsgLater:
			_Move(1);
			break;
		case kMsgUnits:
		{
			bool mmol;
			if (message->FindBool("mmol", &mmol) == B_OK)
				_SetUnits(mmol);
			break;
		}
		case kMsgRange:
			_ApplyRange();
			break;
		case kMsgSelect:
		{
			const int32 index = fList->CurrentSelection();
			fRemove->SetEnabled(index >= 0
				&& index < static_cast<int32>(fListIds.size())
				&& fListIds[index] >= 0);
			break;
		}
		case kMsgRemove:
			_AskRemove();
			break;
		case kMsgRemoveAnswer:
		{
			// Button 0 is Remove, button 1 Cancel.
			int32 which = 1;
			int64 readingId = -1;
			message->FindInt32("which", &which);
			message->FindInt64("reading", &readingId);
			if (which == 0)
				_Remove(readingId);
			break;
		}
		case kMsgExport:
			_AskExport();
			break;
		case kMsgExportTo:
			_Export(message);
			break;
		case kMsgImport:
			_AskImport();
			break;
		case kMsgImportFrom:
			_Import(message);
			break;
		default:
			BGroupView::MessageReceived(message);
			break;
	}
}


void
ReadingsView::_Times(int64_t& from, int64_t& to) const
{
	from = LocalMidnight(fFirstDay);
	to = LocalMidnight(PeriodEnd(fPeriod, fFirstDay));
}


void
ReadingsView::Refresh()
{
	int64_t from;
	int64_t to;
	_Times(from, to);
	BString range;
	AppendDay(range, fFirstDay);
	const int64_t lastDay = PeriodEnd(fPeriod, fFirstDay) - 1;
	if (lastDay != fFirstDay) {
		range << " to ";
		AppendDay(range, lastDay);
	}
	fRangeLabel->SetText(range.String());
	_ShowStats(from, to);
	fChart->SetData(&fHost->Meds().Data(), fPeriod, from, to, fLow, fHigh,
		fMmol);
	_ShowList(from, to);
}


static void
AppendGlucose(BString& text, int32_t deci, bool mmol)
{
	char number[32];
	FormatGlucose(deci, mmol, number, sizeof(number));
	text << number;
}


void
ReadingsView::_ShowStats(int64_t from, int64_t to)
{
	const ReadingStats stats = StatsBetween(fHost->Meds().Data(), from, to,
		fLow, fHigh);
	const char* unit = fMmol ? " mmol/L" : " mg/dL";
	BString text;
	if (stats.count == 0) {
		text << "No readings in this period. Enter one above and press "
			"Record reading.";
		fStats->SetText(text.String());
		return;
	}
	text << stats.count << (stats.count == 1 ? " reading" : " readings")
		<< ". Average ";
	AppendGlucose(text, AverageDeci(stats), fMmol);
	text << unit << ", lowest ";
	AppendGlucose(text, stats.minDeci, fMmol);
	text << ", highest ";
	AppendGlucose(text, stats.maxDeci, fMmol);
	text << ".\nIn the target range (";
	AppendGlucose(text, fLow, fMmol);
	text << " to ";
	AppendGlucose(text, fHigh, fMmol);
	const int64_t percent = MulDivRound(stats.inRange, 100, stats.count);
	text << "): " << stats.inRange << " (" << percent << "%). Below: "
		<< stats.below << ". Above: " << stats.above << ".";
	fStats->SetText(text.String());
}


void
ReadingsView::_ShowList(int64_t from, int64_t to)
{
	const Book& book = fHost->Meds().Data();
	fList->DeselectAll();
	while (fList->CountItems() > 0)
		delete fList->RemoveItem(fList->CountItems() - 1);
	fListIds.clear();
	// Newest first, as the Log shows doses. A sensor reads every few
	// minutes: its readings show as one line a day, before that day's
	// meter readings.
	int64_t sensorDay = -1;
	for (size_t i = book.readings.size(); i-- > 0;) {
		const Reading& reading = book.readings[i];
		if (reading.time < from || reading.time >= to)
			continue;
		if (reading.tag == kTagSensor) {
			const int64_t day = LocalDay(reading.time);
			if (day != sensorDay) {
				sensorDay = day;
				_AppendSensorDay(day, from, to);
			}
			continue;
		}
		BString text;
		AppendTime(text, reading.time);
		text << "    ";
		AppendGlucose(text, reading.deciMgDl, fMmol);
		text << (fMmol ? " mmol/L" : " mg/dL") << "    "
			<< TagName(reading.tag);
		if (!reading.note.empty())
			text << "    " << reading.note.c_str();
		fList->AddItem(new BStringItem(text.String()));
		fListIds.push_back(reading.id);
	}
	fRemove->SetEnabled(false);
}


// "Mon 2026-12-28    Sensor: 288 readings, average 132, 82 to 210 mg/dL,
// 91% in range". Not a reading of its own: Remove leaves it alone.
void
ReadingsView::_AppendSensorDay(int64_t day, int64_t from, int64_t to)
{
	int64_t start = LocalMidnight(day);
	int64_t end = LocalMidnight(day + 1);
	start = start > from ? start : from;
	end = end < to ? end : to;
	ReadingStats stats = {};
	const Book& book = fHost->Meds().Data();
	for (const Reading& reading : book.readings) {
		if (reading.tag != kTagSensor || reading.time < start
			|| reading.time >= end)
			continue;
		if (stats.count == 0 || reading.deciMgDl < stats.minDeci)
			stats.minDeci = reading.deciMgDl;
		if (stats.count == 0 || reading.deciMgDl > stats.maxDeci)
			stats.maxDeci = reading.deciMgDl;
		stats.count++;
		stats.sumDeci += reading.deciMgDl;
		if (reading.deciMgDl >= fLow && reading.deciMgDl <= fHigh)
			stats.inRange++;
	}
	BString text;
	AppendDay(text, day);
	text << "    Sensor: " << stats.count
		<< (stats.count == 1 ? " reading" : " readings") << ", average ";
	AppendGlucose(text, AverageDeci(stats), fMmol);
	text << ", ";
	AppendGlucose(text, stats.minDeci, fMmol);
	text << " to ";
	AppendGlucose(text, stats.maxDeci, fMmol);
	text << (fMmol ? " mmol/L, " : " mg/dL, ")
		<< MulDivRound(stats.inRange, 100, stats.count) << "% in range";
	fList->AddItem(new BStringItem(text.String()));
	// No reading to remove for a summary line.
	fListIds.push_back(-1);
}


void
ReadingsView::_ShowRangeFields()
{
	BString low;
	AppendGlucose(low, fLow, fMmol);
	BString high;
	AppendGlucose(high, fHigh, fMmol);
	fLowField->SetText(low.String());
	fHighField->SetText(high.String());
	fUnitLabel->SetText(fMmol ? "mmol/L" : "mg/dL");
}


void
ReadingsView::_Record()
{
	int32_t deci;
	if (!ParseGlucose(fValue->Text(), fMmol, deci)) {
		fHost->ShowError("Enter the glucose reading.", fMmol
			? "A number in mmol/L, such as 5.8."
			: "A number in mg/dL, such as 104.");
		return;
	}
	int64_t when = Now();
	if (fWhen->Text()[0] != '\0'
		&& !ParseLocalTime(fWhen->Text(), LocalDay(Now()), when)) {
		fHost->ShowError("Enter the time of the reading.",
			"Leave it empty for now, or write 07:30, or 2026-12-28 07:30.");
		return;
	}
	std::string error;
	if (!fHost->Meds().AddReading(when, deci, fTag, fNote->Text(), error)) {
		fHost->ShowError("The reading was not saved.", error);
		fHost->BookChanged();
		return;
	}
	fValue->SetText("");
	fWhen->SetText("");
	fNote->SetText("");
	// Show the period the new reading is in.
	fFirstDay = PeriodStart(fPeriod, LocalDay(when));
	fHost->BookChanged();
	fValue->MakeFocus(true);
}


void
ReadingsView::_ApplyRange()
{
	int32_t low;
	int32_t high;
	if (!ParseGlucose(fLowField->Text(), fMmol, low)
		|| !ParseGlucose(fHighField->Text(), fMmol, high) || low >= high) {
		fHost->ShowError("Enter the target range.", fMmol
			? "Two numbers in mmol/L, the first lower, such as 3.9 to 10."
			: "Two numbers in mg/dL, the first lower, such as 70 to 180.");
		_ShowRangeFields();
		return;
	}
	fLow = low;
	fHigh = high;
	Refresh();
}


void
ReadingsView::_SetUnits(bool mmol)
{
	fMmol = mmol;
	_ShowRangeFields();
	Refresh();
}


void
ReadingsView::_SetPeriod(int32 period)
{
	if (period < kPeriodDay || period > kPeriodMonth)
		period = kPeriodWeek;
	fPeriod = period;
	fFirstDay = PeriodStart(fPeriod, LocalDay(Now()));
	Refresh();
}


void
ReadingsView::_Move(int32 steps)
{
	fFirstDay = PeriodMove(fPeriod, fFirstDay, steps);
	Refresh();
}


void
ReadingsView::_AskRemove()
{
	const int32 index = fList->CurrentSelection();
	if (index < 0 || index >= static_cast<int32>(fListIds.size())
		|| fListIds[index] < 0)
		return;
	BStringItem* item = dynamic_cast<BStringItem*>(fList->ItemAt(index));
	BString text("Remove this reading?\n\n");
	if (item != NULL)
		text << item->Text();
	text << "\n\nThis cannot be undone.";
	BAlert* alert = new BAlert("Remove reading", text.String(), "Remove",
		"Cancel", NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(1, B_ESCAPE);
	BMessage* answer = new BMessage(kMsgRemoveAnswer);
	answer->AddInt64("reading", fListIds[index]);
	alert->Go(new BInvoker(answer, this));
}


void
ReadingsView::_Remove(int64_t readingId)
{
	std::string error;
	if (!fHost->Meds().RemoveReading(readingId, error))
		fHost->ShowError("The reading was not removed.", error);
	fHost->BookChanged();
}


void
ReadingsView::_AskExport()
{
	if (fSavePanel == NULL) {
		BMessenger target(this);
		fSavePanel = new BFilePanel(B_SAVE_PANEL, &target, NULL, 0, false,
			new BMessage(kMsgExportTo));
	}
	char day[32];
	FormatDay(LocalDay(Now()), day, sizeof(day));
	BString name("Medication Manager ");
	name << day << ".csv";
	fSavePanel->SetSaveText(name.String());
	fSavePanel->Show();
}


void
ReadingsView::_Export(BMessage* message)
{
	entry_ref folder;
	const char* name = NULL;
	if (message->FindRef("directory", &folder) != B_OK
		|| message->FindString("name", &name) != B_OK)
		return;
	BDirectory directory(&folder);
	BFile file(&directory, name, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	const std::string csv = ExportCsv(fHost->Meds().Data(), fMmol);
	if (file.InitCheck() != B_OK
		|| file.Write(csv.data(), csv.size())
			!= static_cast<ssize_t>(csv.size())) {
		fHost->ShowError("The CSV file was not saved.",
			"The folder cannot be written to, or the disk is full.");
		return;
	}
	BNodeInfo info(&file);
	info.SetType("text/csv");
}


void
ReadingsView::_AskImport()
{
	if (fOpenPanel == NULL) {
		BMessenger target(this);
		fOpenPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL, B_FILE_NODE,
			false, new BMessage(kMsgImportFrom));
	}
	fOpenPanel->Show();
}


void
ReadingsView::_Import(BMessage* message)
{
	entry_ref ref;
	if (message->FindRef("refs", &ref) != B_OK)
		return;
	BFile file(&ref, B_READ_ONLY);
	off_t size = 0;
	if (file.InitCheck() != B_OK || file.GetSize(&size) != B_OK) {
		fHost->ShowError("The file cannot be opened.", "");
		return;
	}
	if (size > kMaxImportBytes) {
		fHost->ShowError("The file is too big to be a sensor export.",
			"Export a shorter period from Clarity or LibreView: up to a few "
			"months at a time.");
		return;
	}
	std::string text(static_cast<size_t>(size), '\0');
	if (file.Read(&text[0], text.size()) != static_cast<ssize_t>(size)) {
		fHost->ShowError("The file cannot be read.", "");
		return;
	}

	SensorFile sensor;
	std::string error;
	if (!ReadSensorCsv(text, sensor, error)) {
		fHost->ShowError("Nothing was imported.", error);
		return;
	}
	const std::vector<Reading> fresh = NewReadings(fHost->Meds().Data(),
		sensor.readings);
	if (!fresh.empty() && !fHost->Meds().AddReadings(fresh, error)) {
		fHost->ShowError("The readings were not saved.", error);
		fHost->BookChanged();
		return;
	}

	BString report;
	report << (sensor.format == kDexcomFormat ? "Dexcom" : "LibreView")
		<< " file: " << fresh.size() << " new "
		<< (fresh.size() == 1 ? "reading" : "readings") << " added";
	const int64_t known = static_cast<int64_t>(sensor.readings.size())
		- static_cast<int64_t>(fresh.size());
	if (known > 0)
		report << ", " << known << " already here";
	report << ".";
	if (sensor.skipped > 0) {
		report << "\n\n" << sensor.skipped << " rows were left out: the sensor "
			"wrote Low or High instead of a number, or the row did not read.";
	}
	if (!fresh.empty()) {
		// Show the period of the newest reading imported.
		fFirstDay = PeriodStart(fPeriod, LocalDay(fresh.back().time));
	}
	fHost->BookChanged();
	BAlert* alert = new BAlert("Import", report.String(), "OK", NULL, NULL,
		B_WIDTH_AS_USUAL, B_INFO_ALERT);
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
	alert->Go(NULL);
}
