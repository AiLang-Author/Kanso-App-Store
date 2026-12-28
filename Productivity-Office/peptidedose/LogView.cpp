/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "LogView.h"

#include <Alert.h>
#include <Button.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <ScrollView.h>

#include <ctime>

#include "Format.h"
#include "TrackerHost.h"

using namespace dose;

enum {
	kMsgMed = 'lmed',
	kMsgTake = 'ltak',
	kMsgSelect = 'lsel',
	kMsgRemove = 'lrem',
	kMsgRemoveAnswer = 'lran'
};


LogView::LogView(TrackerHost* host)
	:
	BGroupView("Log", B_VERTICAL),
	fHost(host),
	fMedId(-1)
{
	fMedField = new BMenuField("med", "Medication:",
		new BPopUpMenu("Choose"));
	fTake = new BButton("take", "Take dose now", new BMessage(kMsgTake));
	fTake->SetToolTip("Records one dose of the chosen medication now.");
	fList = new BListView("doses");
	fList->SetSelectionMessage(new BMessage(kMsgSelect));
	BScrollView* scroll = new BScrollView("log_scroll", fList, 0, false,
		true);
	font_height height;
	be_plain_font->GetHeight(&height);
	scroll->SetExplicitMinSize(BSize(be_plain_font->StringWidth("m") * 40,
		(height.ascent + height.descent + height.leading) * 12));
	fRemove = new BButton("remove", "Remove" B_UTF8_ELLIPSIS,
		new BMessage(kMsgRemove));
	fRemove->SetToolTip("Removes the chosen dose, for one recorded by "
		"mistake.");

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGroup(B_HORIZONTAL)
			.Add(fMedField)
			.Add(fTake)
			.AddGlue()
		.End()
		.Add(scroll)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(fRemove)
		.End();
}


void
LogView::AttachedToWindow()
{
	BGroupView::AttachedToWindow();
	fTake->SetTarget(this);
	fList->SetTarget(this);
	fRemove->SetTarget(this);
	Refresh();
}


void
LogView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgMed:
		{
			int64 medId;
			if (message->FindInt64("med", &medId) == B_OK)
				fMedId = medId;
			break;
		}
		case kMsgTake:
			_TakeDose();
			break;
		case kMsgSelect:
			fRemove->SetEnabled(fList->CurrentSelection() >= 0);
			break;
		case kMsgRemove:
			_AskRemove();
			break;
		case kMsgRemoveAnswer:
		{
			int32 which = 1;
			int64 doseId = -1;
			message->FindInt32("which", &which);
			message->FindInt64("dose", &doseId);
			if (which == 0)
				_Remove(doseId);
			break;
		}
		default:
			BGroupView::MessageReceived(message);
			break;
	}
}


void
LogView::Refresh()
{
	_RefreshMenu();
	_RefreshList();
}


void
LogView::_RefreshMenu()
{
	const Book& book = fHost->Meds().Data();
	if (FindMed(book, fMedId) == NULL)
		fMedId = book.meds.empty() ? -1 : book.meds.front().id;

	BMenu* menu = fMedField->Menu();
	while (menu->CountItems() > 0)
		delete menu->RemoveItem(menu->CountItems() - 1);
	for (const Med& med : book.meds) {
		BMessage* message = new BMessage(kMsgMed);
		message->AddInt64("med", med.id);
		BString label(med.name.c_str());
		label << ": ";
		AppendMedDose(label, med);
		BMenuItem* item = new BMenuItem(label.String(), message);
		item->SetTarget(this);
		item->SetMarked(med.id == fMedId);
		menu->AddItem(item);
	}
	fTake->SetEnabled(fMedId >= 0);
}


void
LogView::_RefreshList()
{
	const Book& book = fHost->Meds().Data();
	fList->DeselectAll();
	while (fList->CountItems() > 0)
		delete fList->RemoveItem(fList->CountItems() - 1);
	fListIds.clear();

	// The book keeps doses oldest first; the log shows newest first.
	for (size_t i = book.doses.size(); i-- > 0;) {
		const Dose& dose = book.doses[i];
		const Med* med = FindMed(book, dose.medId);
		BString text;
		AppendTime(text, dose.time);
		text << "    " << (med != NULL ? med->name.c_str() : "?") << "    ";
		if (med != NULL && med->kind == kVialMed) {
			AppendReading(text, kSyringes[med->mix.syringe], dose.drawNl);
			text << " (";
			AppendMass(text, dose.doseNg);
			AppendParts(text, *med, dose.doseNg);
			text << ")";
		} else if (med != NULL) {
			AppendMedDose(text, *med);
		}
		fList->AddItem(new BStringItem(text.String()));
		fListIds.push_back(dose.id);
	}
	fRemove->SetEnabled(false);
}


void
LogView::_TakeDose()
{
	if (fMedId < 0)
		return;
	std::string error;
	if (!fHost->Meds().TakeDose(fMedId, static_cast<int64_t>(time(NULL)),
			error))
		fHost->ShowError("The dose was not recorded.", error);
	fHost->BookChanged();
}


void
LogView::_AskRemove()
{
	const int32 index = fList->CurrentSelection();
	if (index < 0 || index >= static_cast<int32>(fListIds.size()))
		return;
	BStringItem* item = dynamic_cast<BStringItem*>(fList->ItemAt(index));
	BString text("Remove this dose from the log?\n\n");
	if (item != NULL)
		text << item->Text();
	text << "\n\nIt no longer counts as taken, and goes back into the vial "
		"or supply count.";
	BAlert* alert = new BAlert("Remove dose", text.String(), "Remove",
		"Cancel", NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(1, B_ESCAPE);
	BMessage* answer = new BMessage(kMsgRemoveAnswer);
	answer->AddInt64("dose", fListIds[index]);
	alert->Go(new BInvoker(answer, this));
}


void
LogView::_Remove(int64_t doseId)
{
	std::string error;
	if (!fHost->Meds().RemoveDose(doseId, error))
		fHost->ShowError("The dose was not removed.", error);
	fHost->BookChanged();
}
