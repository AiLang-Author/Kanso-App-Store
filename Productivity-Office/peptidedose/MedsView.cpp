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
	kMsgTake = 'mtak'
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
	fAddOther = _Button("Add other medication", kMsgAddOther);
	fAddOther->SetToolTip("Adds a tablet, capsule or other medication "
		"counted in doses.");
	fDelete = _Button("Delete" B_UTF8_ELLIPSIS, kMsgDelete);

	fName = _Field("name", "Name:", kMsgName);
	fDoseLabel = _Field("label", "Dose:", kMsgDoseLabel);
	fDoseLabel->SetToolTip("What one dose is, for example "
		"\"1 tablet, 50 mg\".");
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
	BStringView* daysLabel = new BStringView("days_label", "days");

	BGroupView* weekdayRow = new BGroupView(B_HORIZONTAL,
		B_USE_SMALL_SPACING);
	for (int32 day = 0; day < 7; day++) {
		BMessage* message = new BMessage(kMsgWeekday);
		message->AddInt32("day", day);
		fWeekdays[day] = new BCheckBox(kWeekdayLetters[day],
			kWeekdayLetters[day], message);
		weekdayRow->GroupLayout()->AddView(fWeekdays[day]);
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
	fSupply = _Field("supply", "Doses on hand:", kMsgSupply);
	fSupply->SetToolTip("How many doses you have now. The count goes down "
		"with each dose taken.");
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
	fNewVial->SetToolTip("Starts counting from a full vial from now.");
	fTake = _Button("Take dose now", kMsgTake);
	fTake->SetToolTip("Records one dose of this medication now, in the Log.");

	BLayoutBuilder::Group<>(this, B_HORIZONTAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGroup(B_VERTICAL, B_USE_SMALL_SPACING, 2)
			.Add(listScroll)
			.Add(fAddVial)
			.Add(fAddOther)
			.Add(fDelete)
		.End()
		.AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING, 3)
			.AddGrid(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
				.AddTextControl(fName, 0, 0)
				.AddTextControl(fDoseLabel, 0, 1)
				.AddTextControl(fParts, 0, 2)
				.AddMenuField(fRepeat, 0, 4)
				.AddTextControl(fEveryDays, 0, 5)
				.Add(daysLabel, 2, 5)
				.Add(weekdayRow, 1, 6, 2)
				.SetColumnWeight(1, 2.0f)
				.AddMenuField(fTimes, 0, 7)
				.AddTextControl(fStart, 0, 8)
				.AddTextControl(fEnd, 0, 9)
				.AddTextControl(fSupply, 0, 10)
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
}


void
MedsView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fList->SetTarget(this);
	fAddVial->SetTarget(this);
	fAddOther->SetTarget(this);
	fDelete->SetTarget(this);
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
			_ApplyField(message->what);
			break;
		case kMsgRepeat:
		case kMsgTimes:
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


void
MedsView::_EnableEditor(const Med* med)
{
	const bool chosen = med != NULL;
	const bool vial = chosen && med->kind == kVialMed;
	fDelete->SetEnabled(chosen);
	fName->SetEnabled(chosen);
	fDoseLabel->SetEnabled(chosen && !vial);
	fParts->SetEnabled(vial);
	fUseCalculator->SetEnabled(vial);
	fRepeat->SetEnabled(chosen);
	fEveryDays->SetEnabled(chosen && med->repeat == kEveryNDays);
	for (int32 day = 0; day < 7; day++)
		fWeekdays[day]->SetEnabled(chosen && med->repeat == kOnWeekdays);
	fTimes->SetEnabled(chosen);
	fStart->SetEnabled(chosen);
	fEnd->SetEnabled(chosen);
	fSupply->SetEnabled(chosen && !vial);
	fActive->SetEnabled(chosen);
	fNewVial->SetEnabled(vial);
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
	_SetField(fDoseLabel, med->kind == kVialMed ? "" : med->doseLabel.c_str());
	_SetField(fParts, FormatParts(med->parts).c_str());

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
		supply << DosesLeft(fHost->Meds().Data(), *med);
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
		text << left << (left == 1 ? " dose" : " doses") << " on hand.\n";
	}

	const int64_t shortDay = RunsOutDay(book, med, today);
	if (shortDay == today) {
		text << "Not enough left for the doses due today.";
	} else if (shortDay > today) {
		text << "Enough until ";
		AppendDay(text, shortDay - 1);
		text << ". ";
		text << (med.kind == kVialMed ? "Mix a new vial by " : "Restock by ");
		AppendDay(text, shortDay);
		text << ".";
	} else if (med.active) {
		text << "Enough for the next ten years at this schedule.";
	} else {
		text << "Paused: not on the schedule.";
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
	if (!fHost->Meds().AddCountMed(name.String(), "1 tablet", Now(), id,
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
			char* end = NULL;
			const long long supply = strtoll(fSupply->Text(), &end, 10);
			if (end == fSupply->Text() || *end != '\0' || supply < 0
				|| supply > 100000) {
				fHost->ShowError("Enter the doses on hand.",
					"A whole number from 0 to 100000.");
				_ShowSelected();
				return;
			}
			// The count is as of now: doses before now no longer count
			// against it.
			med.supply = supply;
			med.vialTime = Now();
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
	if (!_Selected(med) || med.kind != kVialMed)
		return;
	med.vialTime = Now();
	_Apply(med);
}


void
MedsView::_TakeDose()
{
	Med med;
	if (!_Selected(med))
		return;
	std::string error;
	if (!fHost->Meds().TakeDose(med.id, Now(), error))
		fHost->ShowError("The dose was not recorded.", error);
	fHost->BookChanged();
}
