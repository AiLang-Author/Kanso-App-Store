/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "MedsView.h"

#include <Alert.h>
#include <Button.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>

#include <cstdlib>
#include <cstring>
#include <ctime>

#include "Format.h"
#include "TrackerHost.h"

using namespace dose;

enum {
	kMsgSelect = 'msel',
	kMsgAddVial = 'madv',
	kMsgAddOther = 'mado',
	kMsgDelete = 'mdel',
	kMsgDeleteAnswer = 'mdan',
	kMsgName = 'mnam',
	kMsgDoseLabel = 'mlab',
	kMsgParts = 'mprt',
	kMsgUseCalculator = 'mcal',
	kMsgRepeat = 'mrep',
	kMsgEveryDays = 'mevr',
	kMsgWeekday = 'mwdy',
	kMsgTimes = 'mtim',
	kMsgStart = 'mstr',
	kMsgEnd = 'mend',
	kMsgSupply = 'msup',
	kMsgActive = 'mact',
	kMsgNewVial = 'mvia',
	kMsgTake = 'mtak',
	kMsgAddInsulin = 'mins',
	kMsgAmount = 'mamt',
	kMsgAskAmount = 'mask',
	kMsgDevice = 'mdev',
	kMsgConcentration = 'mcon',
	kMsgClock = 'mclk',
	kMsgStock = 'mstk',
	kMsgPerContainer = 'mper',
	kMsgWarnDays = 'mwrn'
};

static const char* kWeekdayLetters[] = {
	"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
};


static int64_t
Now()
{
	return static_cast<int64_t>(time(NULL));
}


MedsView::MedsView(TrackerHost* host)
	:
	BGroupView("Medications", B_HORIZONTAL),
	fHost(host),
	fSelectedId(-1)
{
	_BuildLayout();
}


BButton*
MedsView::_Button(const char* label, uint32 what)
{
	return new BButton(label, label, new BMessage(what));
}


BTextControl*
MedsView::_Field(const char* name, const char* label, uint32 what)
{
	return new BTextControl(name, label, "", new BMessage(what));
}


void
MedsView::_BuildLayout()
{
	fList = new BListView("med_list");
	fList->SetSelectionMessage(new BMessage(kMsgSelect));
	BScrollView* listScroll = new BScrollView("med_scroll", fList, 0, false,
		true);
	fAddVial = _Button("Add from calculator", kMsgAddVial);
	fAddVial->SetToolTip("Adds a peptide with the vial, water, dose and "
		"syringe now in the Calculator tab.");
	fAddOther = _Button("Add pills or other", kMsgAddOther);
	fAddOther->SetToolTip("Adds tablets, capsules, drops or any other "
		"medication you count: an antibiotic course, a daily vitamin.");
	fAddInsulin = _Button("Add insulin", kMsgAddInsulin);
	fAddInsulin->SetToolTip("Adds an insulin taken by units, from a pen or "
		"with a syringe.");
	fDelete = _Button("Delete" B_UTF8_ELLIPSIS, kMsgDelete);

	fName = _Field("name", "Name:", kMsgName);
	fDoseLabel = _Field("label", "Each one:", kMsgDoseLabel);
	fDoseLabel->SetToolTip("What one of them is, as the label says, for "
		"example \"500 mg capsule\".");
	fAmount = _Field("amount", "Per dose:", kMsgAmount);
	fAmount->SetToolTip("How many to take each time: 2, or 0.5 for half a "
		"tablet. For insulin, the units.");
	fAskAmount = new BCheckBox("ask", "Ask the units each time",
		new BMessage(kMsgAskAmount));
	fAskAmount->SetToolTip("Take dose now asks how many units you took. "
		"Per dose is then the usual amount, filled in for you.");
	BPopUpMenu* deviceMenu = new BPopUpMenu("device");
	BMessage* penMessage = new BMessage(kMsgDevice);
	penMessage->AddInt32("device", kPenDevice);
	deviceMenu->AddItem(new BMenuItem("Pen", penMessage));
	for (int32 i = 0; i < kSyringeCount; i++) {
		BMessage* message = new BMessage(kMsgDevice);
		message->AddInt32("device", i);
		deviceMenu->AddItem(new BMenuItem(kSyringes[i].name, message));
	}
	fDevice = new BMenuField("device", "Taken with:", deviceMenu);
	fConcentration = _Field("concentration", "Units per mL:",
		kMsgConcentration);
	fConcentration->SetToolTip("The insulin's strength: 100 for U-100, "
		"200 for U-200, 500 for U-500.");
	fClock = _Field("clock", "At:", kMsgClock);
	fClock->SetToolTip("Times of day, for example \"08:00, 21:00\" or "
		"\"6, 14, 22\" for every 8 hours. Empty for any time.");
	fParts = _Field("parts", "Blend:", kMsgParts);
	fParts->SetToolTip("For a vial with more than one peptide: each name "
		"and its mg in the vial, for example \"CJC-1295 5, Ipamorelin 5\". "
		"Leave empty for one peptide.");
	fUseCalculator = _Button("Use calculator values", kMsgUseCalculator);
	fUseCalculator->SetToolTip("Replaces this peptide's vial, water, dose "
		"and syringe with the ones in the Calculator tab.");

	BPopUpMenu* repeatMenu = new BPopUpMenu("repeat");
	const char* repeats[] = { "Every day", "Every few days", "On these days" };
	for (int32 i = 0; i < 3; i++) {
		BMessage* message = new BMessage(kMsgRepeat);
		message->AddInt32("repeat", i);
		repeatMenu->AddItem(new BMenuItem(repeats[i], message));
	}
	fRepeat = new BMenuField("repeat", "Repeat:", repeatMenu);

	fEveryDays = _Field("every", "Every:", kMsgEveryDays);
	fDaysLabel = new BStringView("days_label", "days");

	fWeekdayRow = new BGroupView(B_HORIZONTAL,
		B_USE_SMALL_SPACING);
	for (int32 day = 0; day < 7; day++) {
		BMessage* message = new BMessage(kMsgWeekday);
		message->AddInt32("day", day);
		fWeekdays[day] = new BCheckBox(kWeekdayLetters[day],
			kWeekdayLetters[day], message);
		fWeekdayRow->GroupLayout()->AddView(fWeekdays[day]);
	}

	BPopUpMenu* timesMenu = new BPopUpMenu("times");
	for (int32 i = 1; i <= kMaxTimesPerDay; i++) {
		BMessage* message = new BMessage(kMsgTimes);
		message->AddInt32("times", i);
		BString label;
		label << i << (i == 1 ? " time" : " times");
		timesMenu->AddItem(new BMenuItem(label.String(), message));
	}
	fTimes = new BMenuField("times", "A day:", timesMenu);

	fStart = _Field("start", "Starts:", kMsgStart);
	fStart->SetToolTip("The first day, as 2026-12-28.");
	fEnd = _Field("end", "Ends:", kMsgEnd);
	fEnd->SetToolTip("The last day of the cycle, as 2027-02-25, or a number "
		"of days such as 60 (counted from the start day). Empty for no "
		"end.");
	fSupply = _Field("supply", "On hand:", kMsgSupply);
	fSupply->SetToolTip("How many you have now: pills, or units left in the "
		"pen or vial. The count goes down with each dose taken.");
	fStock = _Field("stock", "In stock:", kMsgStock);
	fStock->SetToolTip("Unopened vials, pens or bottles besides the one in "
		"use. A stock vial is the same as the vial in use.");
	fStockUnit = new BStringView("stock_unit", "unopened");
	fPerContainer = _Field("per_container", "Each holds:", kMsgPerContainer);
	fPerContainer->SetToolTip("What one new bottle or pen holds: tablets in a "
		"bottle, or units in a pen (300 for a 3 mL U-100 pen).");
	fPerUnit = new BStringView("per_unit", "");
	fWarnDays = _Field("warn", "Warn me:", kMsgWarnDays);
	fWarnDays->SetToolTip("How many days before it runs out, stock and all, "
		"to show it as running low. 0 for no warning.");
	BStringView* warnUnit = new BStringView("warn_unit",
		"days before it runs out");
	fActive = new BCheckBox("active", "On the schedule",
		new BMessage(kMsgActive));

	fStatus = new BTextView("status");
	fStatus->MakeEditable(false);
	fStatus->SetWordWrap(true);
	fStatus->AdoptSystemColors();
	font_height height;
	be_plain_font->GetHeight(&height);
	const float line = height.ascent + height.descent + height.leading;
	fStatus->SetExplicitMinSize(BSize(be_plain_font->StringWidth("m") * 30,
		line * 4));

	fNewVial = _Button("New vial mixed now", kMsgNewVial);
	fNewVial->SetToolTip("Starts the next vial, pen or bottle now, and takes "
		"one from the stock if there is one.");
	fTake = _Button("Take dose now", kMsgTake);
	fTake->SetToolTip("Records one dose of this medication now, in the Log.");

	BLayoutBuilder::Group<>(this, B_HORIZONTAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGroup(B_VERTICAL, B_USE_SMALL_SPACING, 2)
			.Add(listScroll)
			.Add(fAddVial)
			.Add(fAddOther)
			.Add(fAddInsulin)
			.Add(fDelete)
		.End()
		.AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING, 3)
			.AddGrid(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
				.AddTextControl(fName, 0, 0)
				.AddTextControl(fDoseLabel, 0, 1)
				.AddTextControl(fParts, 0, 2)
				.AddTextControl(fAmount, 0, 3)
				.Add(fAskAmount, 1, 4, 2)
				.AddMenuField(fDevice, 0, 5)
				.AddTextControl(fConcentration, 0, 6)
				.AddMenuField(fRepeat, 0, 7)
				.AddTextControl(fEveryDays, 0, 8)
				.Add(fDaysLabel, 2, 8)
				.Add(fWeekdayRow, 1, 9, 2)
				.SetColumnWeight(1, 2.0f)
				.AddMenuField(fTimes, 0, 10)
				.AddTextControl(fClock, 0, 11)
				.AddTextControl(fStart, 0, 12)
				.AddTextControl(fEnd, 0, 13)
				.AddTextControl(fSupply, 0, 14)
				.AddTextControl(fStock, 0, 15)
				.Add(fStockUnit, 2, 15)
				.AddTextControl(fPerContainer, 0, 16)
				.Add(fPerUnit, 2, 16)
				.AddTextControl(fWarnDays, 0, 17)
				.Add(warnUnit, 2, 17)
			.End()
			.Add(fActive)
			.Add(fStatus)
			.AddGroup(B_HORIZONTAL)
				.Add(fUseCalculator)
				.Add(fNewVial)
				.AddGlue()
				.Add(fTake)
			.End()
		.End();

	// The fields keep a sensible width when the weekday row is hidden.
	const float fieldWidth = be_plain_font->StringWidth("m") * 22;
	BTextControl* fields[] = { fName, fDoseLabel, fParts, fAmount,
		fConcentration, fEveryDays, fClock, fStart, fEnd, fSupply, fStock,
		fPerContainer, fWarnDays };
	for (BTextControl* field : fields) {
		field->CreateTextViewLayoutItem()->SetExplicitMinSize(
			BSize(fieldWidth, B_SIZE_UNSET));
	}
	fRepeat->CreateMenuBarLayoutItem()->SetExplicitMinSize(
		BSize(fieldWidth, B_SIZE_UNSET));
	fTimes->CreateMenuBarLayoutItem()->SetExplicitMinSize(
		BSize(fieldWidth, B_SIZE_UNSET));
	fDevice->CreateMenuBarLayoutItem()->SetExplicitMinSize(
		BSize(fieldWidth, B_SIZE_UNSET));
}


void
MedsView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fList->SetTarget(this);
	fAddVial->SetTarget(this);
	fAddOther->SetTarget(this);
	fAddInsulin->SetTarget(this);
	fDelete->SetTarget(this);
	fAmount->SetTarget(this);
	fAskAmount->SetTarget(this);
	fDevice->Menu()->SetTargetForItems(this);
	fConcentration->SetTarget(this);
	fClock->SetTarget(this);
	fName->SetTarget(this);
	fDoseLabel->SetTarget(this);
	fParts->SetTarget(this);
	fUseCalculator->SetTarget(this);
	fRepeat->Menu()->SetTargetForItems(this);
	fEveryDays->SetTarget(this);
	for (int32 day = 0; day < 7; day++)
		fWeekdays[day]->SetTarget(this);
	fTimes->Menu()->SetTargetForItems(this);
	fStart->SetTarget(this);
	fEnd->SetTarget(this);
	fSupply->SetTarget(this);
	fStock->SetTarget(this);
	fPerContainer->SetTarget(this);
	fWarnDays->SetTarget(this);
	fActive->SetTarget(this);
	fNewVial->SetTarget(this);
	fTake->SetTarget(this);
	Refresh();
}


void
MedsView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgSelect:
		{
			const int32 index = fList->CurrentSelection();
			fSelectedId = index >= 0
				&& index < static_cast<int32>(fListIds.size())
				? fListIds[index] : -1;
			_ShowSelected();
			break;
		}
		case kMsgAddVial:
			_AddFromCalculator();
			break;
		case kMsgAddOther:
			_AddOther();
			break;
		case kMsgAddInsulin:
			_AddInsulin();
			break;
		case kMsgDelete:
			_AskDelete();
			break;
		case kMsgDeleteAnswer:
		{
			// Button 0 is Delete, button 1 Cancel.
			int32 which = 1;
			int64 medId = -1;
			message->FindInt32("which", &which);
			message->FindInt64("med", &medId);
			if (which == 0)
				_Delete(medId);
			break;
		}
		case kMsgName:
		case kMsgDoseLabel:
		case kMsgParts:
		case kMsgEveryDays:
		case kMsgStart:
		case kMsgEnd:
		case kMsgSupply:
		case kMsgActive:
		case kMsgAmount:
		case kMsgAskAmount:
		case kMsgConcentration:
		case kMsgClock:
		case kMsgStock:
		case kMsgPerContainer:
		case kMsgWarnDays:
			_ApplyField(message->what);
			break;
		case kMsgRepeat:
		case kMsgTimes:
		case kMsgDevice:
			_ApplyMenu(message);
			break;
		case kMsgWeekday:
			_ApplyWeekday(message);
			break;
		case kMsgUseCalculator:
			_UseCalculator();
			break;
		case kMsgNewVial:
			_NewVial();
			break;
		case kMsgTake:
			_TakeDose();
			break;
		default:
			BGroupView::MessageReceived(message);
			break;
	}
}


void
MedsView::Refresh()
{
	_RefreshList();
	_ShowSelected();
}


void
MedsView::Select(int64_t medId)
{
	fSelectedId = medId;
	Refresh();
}


void
MedsView::_RefreshList()
{
	const Book& book = fHost->Meds().Data();
	if (FindMed(book, fSelectedId) == NULL)
		fSelectedId = book.meds.empty() ? -1 : book.meds.front().id;

	fList->DeselectAll();
	while (fList->CountItems() > 0)
		delete fList->RemoveItem(fList->CountItems() - 1);
	fListIds.clear();

	int32 selectIndex = -1;
	for (const Med& med : book.meds) {
		BString text(med.name.c_str());
		if (!med.active)
			text << " (paused)";
		if (med.id == fSelectedId)
			selectIndex = fList->CountItems();
		fList->AddItem(new BStringItem(text.String()));
		fListIds.push_back(med.id);
	}
	if (selectIndex >= 0)
		fList->Select(selectIndex);
}


// Replaces a field's text unless the user is typing in it.
void
MedsView::_SetField(BTextControl* field, const char* text)
{
	if (field->TextView()->IsFocus())
		return;
	if (strcmp(field->Text(), text) != 0)
		field->SetText(text);
}


// Shows or hides a field of one kind of medication only.
void
MedsView::_ShowIf(BView* view, bool show)
{
	if (show && view->IsHidden(view))
		view->Show();
	else if (!show && !view->IsHidden(view))
		view->Hide();
}


void
MedsView::_EnableEditor(const Med* med)
{
	const bool chosen = med != NULL;
	const bool vial = chosen && med->kind == kVialMed;
	const bool counted = chosen && med->kind == kCountMed;
	const bool insulin = chosen && med->kind == kInsulinMed;
	fDelete->SetEnabled(chosen);
	fName->SetEnabled(chosen);
	fDoseLabel->SetEnabled(counted);
	fAmount->SetEnabled(counted || insulin);
	fAskAmount->SetEnabled(insulin);
	fDevice->SetEnabled(insulin);
	fConcentration->SetEnabled(insulin);
	fClock->SetEnabled(chosen);
	// Fields of another kind of medication are not shown at all.
	_ShowIf(fDoseLabel, !chosen || counted);
	_ShowIf(fParts, !chosen || vial);
	_ShowIf(fAmount, !chosen || counted || insulin);
	_ShowIf(fAskAmount, insulin);
	_ShowIf(fDevice, insulin);
	_ShowIf(fConcentration, insulin);
	_ShowIf(fUseCalculator, !chosen || vial);
	// A vial counts what is left by mass: it has no supply to enter.
	_ShowIf(fSupply, !chosen || counted || insulin);
	_ShowIf(fPerContainer, counted || insulin);
	_ShowIf(fPerUnit, counted || insulin);
	// The repeat's own fields only for that repeat.
	_ShowIf(fEveryDays, chosen && med->repeat == kEveryNDays);
	_ShowIf(fDaysLabel, chosen && med->repeat == kEveryNDays);
	_ShowIf(fWeekdayRow, chosen && med->repeat == kOnWeekdays);
	fParts->SetEnabled(vial);
	fUseCalculator->SetEnabled(vial);
	fRepeat->SetEnabled(chosen);
	fEveryDays->SetEnabled(chosen && med->repeat == kEveryNDays);
	for (int32 day = 0; day < 7; day++)
		fWeekdays[day]->SetEnabled(chosen && med->repeat == kOnWeekdays);
	// Clock times set the count themselves.
	fTimes->SetEnabled(chosen && med->times.empty());
	fStart->SetEnabled(chosen);
	fEnd->SetEnabled(chosen);
	fSupply->SetEnabled(chosen && !vial);
	fActive->SetEnabled(chosen);
	fNewVial->SetEnabled(chosen);
	fStock->SetEnabled(chosen);
	fPerContainer->SetEnabled(counted || insulin);
	fWarnDays->SetEnabled(chosen);
	fTake->SetEnabled(chosen);
}


void
MedsView::_ShowSelected()
{
	const Med* med = FindMed(fHost->Meds().Data(), fSelectedId);
	_EnableEditor(med);
	if (med == NULL) {
		_SetField(fName, "");
		_SetField(fDoseLabel, "");
		fStatus->SetText(fHost->Meds().Data().meds.empty()
			? "No medications yet. Work out a dose in the Calculator tab, "
				"then press Add from calculator. For a tablet or other "
				"medication, press Add other medication."
			: "");
		return;
	}

	_SetField(fName, med->name.c_str());
	_SetField(fDoseLabel, med->kind == kCountMed ? med->doseLabel.c_str() : "");
	_SetField(fParts, FormatParts(med->parts).c_str());
	BString amount;
	if (med->kind != kVialMed)
		AppendAmount(amount, med->amount);
	_SetField(fAmount, amount.String());
	fAskAmount->SetValue(med->kind == kInsulinMed && med->askAmount
		? B_CONTROL_ON : B_CONTROL_OFF);
	BString concentration;
	if (med->kind == kInsulinMed)
		concentration << med->unitsPerMl;
	_SetField(fConcentration, concentration.String());
	if (med->kind == kInsulinMed) {
		BMenuItem* device = fDevice->Menu()->ItemAt(
			med->mix.syringe == kPenDevice ? 0 : med->mix.syringe + 1);
		if (device != NULL)
			device->SetMarked(true);
	}
	_SetField(fClock, FormatTimes(med->times).c_str());
	fSupply->SetLabel(med->kind == kInsulinMed ? "Units left:" : "On hand:");
	fNewVial->SetLabel(med->kind == kVialMed ? "New vial mixed now"
		: med->kind == kInsulinMed ? "Started a new pen" : "Opened a new bottle");
	BString stockUnit("unopened ");
	stockUnit << ContainerName(*med, 2);
	fStockUnit->SetText(stockUnit.String());
	fPerUnit->SetText(med->kind == kInsulinMed ? "units"
		: med->doseLabel.empty() ? "each" : med->doseLabel.c_str());
	BString stock;
	stock << med->stock;
	_SetField(fStock, stock.String());
	BString per;
	if (med->kind != kVialMed && med->perContainer > 0)
		AppendAmount(per, med->perContainer);
	_SetField(fPerContainer, per.String());
	BString warn;
	warn << med->warnDays;
	_SetField(fWarnDays, warn.String());
	fAmount->SetLabel(med->kind == kInsulinMed ? "Units a dose:" : "Per dose:");

	BMenuItem* repeat = fRepeat->Menu()->ItemAt(
		med->repeat >= 0 && med->repeat <= kOnWeekdays ? med->repeat : 0);
	if (repeat != NULL)
		repeat->SetMarked(true);
	BString every;
	every << med->everyDays;
	_SetField(fEveryDays, every.String());
	for (int32 day = 0; day < 7; day++) {
		fWeekdays[day]->SetValue((med->weekdays >> day) & 1
			? B_CONTROL_ON : B_CONTROL_OFF);
	}
	BMenuItem* times = fTimes->Menu()->ItemAt(med->timesPerDay - 1);
	if (times != NULL)
		times->SetMarked(true);
	char start[32];
	FormatDay(med->startDay, start, sizeof(start));
	_SetField(fStart, start);
	char end[32] = "";
	if (med->endDay >= 0)
		FormatDay(med->endDay, end, sizeof(end));
	_SetField(fEnd, end);
	BString supply;
	if (med->kind != kVialMed)
		AppendAmount(supply, SupplyLeft(fHost->Meds().Data(), *med));
	_SetField(fSupply, supply.String());
	fActive->SetValue(med->active ? B_CONTROL_ON : B_CONTROL_OFF);
	_ShowStatus(*med);
}


void
MedsView::_ShowStatus(const Med& med)
{
	const Book& book = fHost->Meds().Data();
	const int64_t today = LocalDay(Now());
	BString text;

	if (med.kind == kVialMed) {
		text << "Vial: ";
		AppendMixSummary(text, med.mix);
		text << ".\n";
	}
	text << "Dose: ";
	AppendMedDose(text, med);
	text << ". ";
	AppendRepeat(text, med);
	text << ".\n";

	if (med.endDay >= 0) {
		const int64_t length = med.endDay - med.startDay + 1;
		if (today > med.endDay) {
			text << "Cycle of " << length << " days ended ";
			AppendDay(text, med.endDay);
			text << ".\n";
		} else if (today >= med.startDay) {
			text << "Cycle: day " << today - med.startDay + 1 << " of "
				<< length << ", last day ";
			AppendDay(text, med.endDay);
			text << ".\n";
		} else {
			text << "Cycle of " << length << " days, ";
			AppendDay(text, med.startDay);
			text << " to ";
			AppendDay(text, med.endDay);
			text << ".\n";
		}
	}

	const int32 due = DosesOn(med, today);
	const int32 taken = TakenOn(book, med.id, today);
	text << "Today: " << taken << " taken";
	if (due > 0)
		text << " of " << due << " due";
	text << ".\n";

	const int64_t left = DosesLeft(book, med);
	if (med.kind == kVialMed) {
		text << "Vial mixed ";
		AppendTime(text, med.vialTime);
		text << ": ";
		AppendMass(text, VialLeftNg(book, med));
		text << " left, " << left << (left == 1 ? " dose" : " doses")
			<< ".\n";
	} else {
		BString on;
		AppendAmount(on, SupplyLeft(book, med));
		text << on << (med.kind == kInsulinMed ? " units left" : " on hand")
			<< ", " << left << (left == 1 ? " dose" : " doses");
		if (med.kind == kInsulinMed && med.askAmount)
			text << " at the usual amount";
		text << ".\n";
	}

	const int64_t shortDay = RunsOutDay(book, med, today);
	if (shortDay == today) {
		text << "Not enough left for the doses due today.";
	} else if (shortDay > today) {
		text << "Enough until ";
		AppendDay(text, shortDay - 1);
		text << ". ";
		text << (med.kind == kVialMed ? "Mix a new vial by "
			: med.kind == kInsulinMed ? "New pen or vial by " : "Restock by ");
		AppendDay(text, shortDay);
		text << ".";
	} else if (med.active) {
		text << "Enough for the next ten years at this schedule.";
	} else {
		text << "Paused: not on the schedule.";
	}

	if (med.stock > 0) {
		const int64_t all = DosesLeftWithStock(book, med);
		text << "\nWith " << med.stock << " " << ContainerName(med, med.stock)
			<< " in stock: " << all << (all == 1 ? " dose" : " doses");
		const int64_t stockShort = StockRunsOutDay(book, med, today);
		if (stockShort > today) {
			text << ", enough until ";
			AppendDay(text, stockShort - 1);
		}
		text << ".";
		if (med.kind != kVialMed && med.perContainer <= 0)
			text << " Enter what each one holds to count them.";
	}
	if (IsRunningLow(book, med, today)) {
		text << "\nRunning low: ";
		AppendLowLine(text, book, med, today);
	}
	fStatus->SetText(text.String());
}


bool
MedsView::_Selected(Med& med) const
{
	const Med* found = FindMed(fHost->Meds().Data(), fSelectedId);
	if (found == NULL)
		return false;
	med = *found;
	return true;
}


void
MedsView::_Apply(const Med& med)
{
	std::string error;
	if (!fHost->Meds().UpdateMed(med, error))
		fHost->ShowError("The change was not saved.", error);
	fHost->BookChanged();
}


void
MedsView::_AddFromCalculator()
{
	Mix mix;
	BString problem;
	if (!fHost->CalculatorMix(mix, problem)) {
		BString why("The Calculator tab has no dose to add yet: ");
		why << problem;
		fHost->ShowError("Nothing to add.", why.String());
		return;
	}
	BString name;
	name << "Peptide " << fHost->Meds().Data().meds.size() + 1;
	int64_t id;
	std::string error;
	if (!fHost->Meds().AddVialMed(name.String(), mix, Now(), id, error)) {
		fHost->ShowError("The medication was not saved.", error);
		return;
	}
	fSelectedId = id;
	fHost->BookChanged();
	fName->MakeFocus(true);
	fName->TextView()->SelectAll();
}


void
MedsView::_AddOther()
{
	BString name;
	name << "Medication " << fHost->Meds().Data().meds.size() + 1;
	int64_t id;
	std::string error;
	if (!fHost->Meds().AddCountMed(name.String(), "tablet", Now(), id,
			error)) {
		fHost->ShowError("The medication was not saved.", error);
		return;
	}
	fSelectedId = id;
	fHost->BookChanged();
	fName->MakeFocus(true);
	fName->TextView()->SelectAll();
}


void
MedsView::_AddInsulin()
{
	int64_t id;
	std::string error;
	if (!fHost->Meds().AddInsulinMed("Insulin", Now(), id, error)) {
		fHost->ShowError("The insulin was not saved.", error);
		return;
	}
	fSelectedId = id;
	fHost->BookChanged();
	fName->MakeFocus(true);
	fName->TextView()->SelectAll();
}


// Reads an amount in hundredths: "2", "0.5", "7.5".
bool
MedsView::_ReadAmount(BTextControl* field, const char* what, int64_t& amount)
{
	if (ParseFixed(field->Text(), 2, kMaxAmount, amount))
		return true;
	fHost->ShowError(what,
		"A number such as 2, 0.5 or 7.5, up to two decimals.");
	_ShowSelected();
	return false;
}


void
MedsView::_AskDelete()
{
	Med med;
	if (!_Selected(med))
		return;
	int32 doses = 0;
	for (const Dose& dose : fHost->Meds().Data().doses) {
		if (dose.medId == med.id)
			doses++;
	}
	BString text;
	text << "Delete " << med.name.c_str() << "?\n\nIts schedule and its "
		<< doses << (doses == 1 ? " recorded dose" : " recorded doses")
		<< " in the Log are deleted with it. This cannot be undone.";
	BAlert* alert = new BAlert("Delete medication", text.String(),
		"Delete", "Cancel", NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(1, B_ESCAPE);
	BMessage* answer = new BMessage(kMsgDeleteAnswer);
	answer->AddInt64("med", med.id);
	alert->Go(new BInvoker(answer, this));
}


void
MedsView::_Delete(int64_t medId)
{
	std::string error;
	if (!fHost->Meds().RemoveMed(medId, error))
		fHost->ShowError("The medication was not deleted.", error);
	fHost->BookChanged();
}


void
MedsView::_ApplyField(uint32 what)
{
	Med med;
	if (!_Selected(med))
		return;

	switch (what) {
		case kMsgName:
			if (fName->Text()[0] == '\0') {
				fName->SetText(med.name.c_str());
				return;
			}
			med.name = fName->Text();
			break;
		case kMsgDoseLabel:
			med.doseLabel = fDoseLabel->Text();
			break;
		case kMsgParts:
		{
			std::vector<Part> parts;
			if (!ParseParts(fParts->Text(), parts)) {
				fHost->ShowError("Enter the blend as names and mg.",
					"For example: CJC-1295 5, Ipamorelin 5");
				_ShowSelected();
				return;
			}
			if (!parts.empty() && PartsNg(parts) != med.mix.vialNg) {
				BString why("The parts add up to ");
				AppendMass(why, PartsNg(parts));
				why << ", and the vial holds ";
				AppendMass(why, med.mix.vialNg);
				why << ".";
				fHost->ShowError("The blend does not match the vial.",
					why.String());
				_ShowSelected();
				return;
			}
			med.parts = parts;
			break;
		}
		case kMsgEveryDays:
		{
			const long every = strtol(fEveryDays->Text(), NULL, 10);
			if (every < 1 || every > kMaxEveryDays) {
				fHost->ShowError("Enter every how many days.",
					"A number from 1 to 365.");
				_ShowSelected();
				return;
			}
			med.everyDays = static_cast<int32_t>(every);
			break;
		}
		case kMsgStart:
		{
			int64_t day;
			if (!ParseDay(fStart->Text(), day)) {
				fHost->ShowError("Enter the start day.",
					"Write it as year-month-day, for example 2026-12-28.");
				_ShowSelected();
				return;
			}
			med.startDay = day;
			break;
		}
		case kMsgEnd:
		{
			// A date, a number of days from the start, or empty.
			const char* text = fEnd->Text();
			char* rest = NULL;
			const long days = strtol(text, &rest, 10);
			int64_t day;
			if (text[0] == '\0') {
				med.endDay = -1;
			} else if (rest != text && *rest == '\0' && days >= 1
				&& days <= 3650) {
				med.endDay = med.startDay + days - 1;
			} else if (ParseDay(text, day) && day >= med.startDay) {
				med.endDay = day;
			} else {
				fHost->ShowError("Enter the last day of the cycle.",
					"A day on or after the start, as 2027-02-25, or a number "
					"of days such as 60. Leave it empty for no end.");
				_ShowSelected();
				return;
			}
			break;
		}
		case kMsgSupply:
		{
			int64_t supply;
			if (!_ReadAmount(fSupply, "Enter how many you have now.", supply))
				return;
			// The count is as of now: doses before now no longer count
			// against it.
			med.supply = supply;
			med.vialTime = Now();
			break;
		}
		case kMsgStock:
		{
			const long stock = strtol(fStock->Text(), NULL, 10);
			if (stock < 0 || stock > kMaxStock
				|| (fStock->Text()[0] < '0' || fStock->Text()[0] > '9')) {
				fHost->ShowError("Enter how many are in stock.",
					"A whole number from 0 to 1000: unopened vials, pens or "
					"bottles.");
				_ShowSelected();
				return;
			}
			med.stock = static_cast<int32_t>(stock);
			break;
		}
		case kMsgPerContainer:
		{
			int64_t per;
			if (!_ReadAmount(fPerContainer, "Enter what one holds.", per))
				return;
			med.perContainer = per;
			break;
		}
		case kMsgWarnDays:
		{
			const long days = strtol(fWarnDays->Text(), NULL, 10);
			if (days < 0 || days > kMaxWarnDays
				|| (fWarnDays->Text()[0] < '0' || fWarnDays->Text()[0] > '9')) {
				fHost->ShowError("Enter how many days ahead to warn.",
					"A whole number from 0 to 90. 0 turns the warning off.");
				_ShowSelected();
				return;
			}
			med.warnDays = static_cast<int32_t>(days);
			break;
		}
		case kMsgAmount:
		{
			int64_t amount;
			if (!_ReadAmount(fAmount, "Enter how many per dose.", amount))
				return;
			if (amount == 0 && !(med.kind == kInsulinMed && med.askAmount)) {
				fHost->ShowError("Enter how many per dose.",
					"A dose of 0 records nothing. Enter 1, 2, 0.5 and so on.");
				_ShowSelected();
				return;
			}
			med.amount = amount;
			break;
		}
		case kMsgAskAmount:
			med.askAmount = fAskAmount->Value() == B_CONTROL_ON;
			break;
		case kMsgConcentration:
		{
			const long units = strtol(fConcentration->Text(), NULL, 10);
			if (units < 1 || units > 1000) {
				fHost->ShowError("Enter the insulin's units per mL.",
					"100 for U-100, 200 for U-200, 500 for U-500.");
				_ShowSelected();
				return;
			}
			med.unitsPerMl = static_cast<int32_t>(units);
			break;
		}
		case kMsgClock:
		{
			std::vector<int32_t> times;
			if (!ParseTimes(fClock->Text(), times)) {
				fHost->ShowError("Enter the times of day.",
					"Hours and minutes, with commas between, for example "
					"08:00, 21:00. Up to six times a day.");
				_ShowSelected();
				return;
			}
			med.times = times;
			if (!times.empty())
				med.timesPerDay = static_cast<int32_t>(times.size());
			break;
		}
		case kMsgActive:
			med.active = fActive->Value() == B_CONTROL_ON;
			break;
	}
	_Apply(med);
}


void
MedsView::_ApplyMenu(BMessage* message)
{
	Med med;
	if (!_Selected(med))
		return;
	int32 value;
	if (message->what == kMsgRepeat
		&& message->FindInt32("repeat", &value) == B_OK)
		med.repeat = value;
	else if (message->what == kMsgTimes
		&& message->FindInt32("times", &value) == B_OK)
		med.timesPerDay = value;
	else if (message->what == kMsgDevice
		&& message->FindInt32("device", &value) == B_OK)
		med.mix.syringe = value;
	_Apply(med);
}


void
MedsView::_ApplyWeekday(BMessage* message)
{
	Med med;
	int32 day;
	if (!_Selected(med) || message->FindInt32("day", &day) != B_OK
		|| day < 0 || day > 6)
		return;
	if (fWeekdays[day]->Value() == B_CONTROL_ON)
		med.weekdays |= 1 << day;
	else
		med.weekdays &= ~(1 << day);
	_Apply(med);
}


void
MedsView::_UseCalculator()
{
	Med med;
	if (!_Selected(med) || med.kind != kVialMed)
		return;
	Mix mix;
	BString problem;
	if (!fHost->CalculatorMix(mix, problem)) {
		fHost->ShowError("The Calculator tab has no dose yet.",
			problem.String());
		return;
	}
	med.mix = mix;
	_Apply(med);
}


void
MedsView::_NewVial()
{
	Med med;
	if (!_Selected(med))
		return;
	OpenNewContainer(fHost->Meds().Data(), med, Now());
	_Apply(med);
}


void
MedsView::_TakeDose()
{
	Med med;
	if (!_Selected(med))
		return;
	fHost->TakeDose(med.id);
}
