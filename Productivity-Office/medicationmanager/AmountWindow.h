/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Asks how many units of insulin were taken, then sends the answer to
 * the main window as kMsgAmountTaken with "med" and "amount" (hundredths).
 */
#ifndef MEDICATION_MANAGER_AMOUNT_WINDOW_H
#define MEDICATION_MANAGER_AMOUNT_WINDOW_H

#include <Messenger.h>
#include <Window.h>

#include "Tracker.h"

class BButton;
class BStringView;
class BTextControl;

enum {
	kMsgAmountTaken = 'amtk'
};

class AmountWindow : public BWindow {
public:
							AmountWindow(BWindow* parent,
								const dose::Med& med, BMessenger target);

	virtual	void			MessageReceived(BMessage* message);

private:
			void			_Record();

			BMessenger		fTarget;
			int64_t			fMedId;
			BTextControl*	fUnits;
			BStringView*	fProblem;
			BButton*		fRecord;
};

#endif	// MEDICATION_MANAGER_AMOUNT_WINDOW_H
