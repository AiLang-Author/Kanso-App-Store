/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "AmountWindow.h"

#include <Button.h>
#include <LayoutBuilder.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>

#include "Format.h"

using namespace dose;

enum {
	kMsgRecord = 'arec',
	kMsgCancel = 'acan'
};


AmountWindow::AmountWindow(BWindow* parent, const Med& med, BMessenger target)
	:
	BWindow(BRect(0, 0, 100, 100), "Take insulin",
		B_FLOATING_WINDOW_LOOK, B_MODAL_SUBSET_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fTarget(target),
	fMedId(med.id)
{
	AddToSubset(parent);

	BString question;
	question << "How many units of " << med.name.c_str() << " now?";
	BStringView* label = new BStringView("question", question.String());

	BString usual;
	if (med.amount > 0)
		AppendAmount(usual, med.amount);
	fUnits = new BTextControl("units", "Units:", usual.String(), NULL);
	fUnits->SetToolTip("The units you took, for example 6 or 7.5. "
		"Medication Manager records them; it does not suggest a dose.");
	fProblem = new BStringView("problem", "");

	fRecord = new BButton("record", "Record dose", new BMessage(kMsgRecord));
	BButton* cancel = new BButton("cancel", "Cancel",
		new BMessage(kMsgCancel));

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.Add(label)
		.Add(fUnits)
		.Add(fProblem)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(cancel)
			.Add(fRecord)
		.End();

	SetDefaultButton(fRecord);
	fUnits->MakeFocus(true);
	fUnits->TextView()->SelectAll();
	CenterIn(parent->Frame());
}


void
AmountWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgRecord:
			_Record();
			break;
		case kMsgCancel:
			Quit();
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
AmountWindow::_Record()
{
	int64_t amount;
	if (!ParseFixed(fUnits->Text(), 2, kMaxAmount, amount) || amount <= 0) {
		fProblem->SetText("Enter the units as a number, such as 6 or 7.5.");
		return;
	}
	BMessage answer(kMsgAmountTaken);
	answer.AddInt64("med", fMedId);
	answer.AddInt64("amount", amount);
	fTarget.SendMessage(&answer);
	Quit();
}
