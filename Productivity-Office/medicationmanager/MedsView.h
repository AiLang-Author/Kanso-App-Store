/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * The Medications tab: the list of medications and, beside it, the one
 * chosen: its dose, schedule, vial or supply, and Take dose now.
 */
#ifndef PEPTIDE_DOSE_MEDS_VIEW_H
#define PEPTIDE_DOSE_MEDS_VIEW_H

#include <GroupView.h>

#include <vector>

#include "Tracker.h"

class BButton;
class BCheckBox;
class BListView;
class BMenuField;
class BStringView;
class BTextControl;
class BTextView;
class TrackerHost;

class MedsView : public BGroupView {
public:
							MedsView(TrackerHost* host);

	virtual	void			AttachedToWindow();
	virtual	void			MessageReceived(BMessage* message);

	// Shows the book again, keeping the chosen medication.
			void			Refresh();
	// Chooses a medication, as clicking it in the list does.
			void			Select(int64_t medId);

private:
			BButton*		_Button(const char* label, uint32 what);
			BTextControl*	_Field(const char* name, const char* label,
								uint32 what);
			void			_BuildLayout();
			void			_RefreshList();
			void			_ShowSelected();
			void			_ShowStatus(const dose::Med& med);
			void			_SetField(BTextControl* field, const char* text);
			void			_EnableEditor(const dose::Med* med);
			void			_ShowIf(BView* view, bool show);
			bool			_Selected(dose::Med& med) const;
			void			_Apply(const dose::Med& med);
			void			_AddFromCalculator();
			void			_AddOther();
			void			_AddInsulin();
			bool			_ReadAmount(BTextControl* field,
								const char* what, int64_t& amount);
			void			_AskDelete();
			void			_Delete(int64_t medId);
			void			_ApplyField(uint32 what);
			void			_ApplyMenu(BMessage* message);
			void			_ApplyWeekday(BMessage* message);
			void			_UseCalculator();
			void			_NewVial();
			void			_TakeDose();

			TrackerHost*	fHost;
			std::vector<int64_t> fListIds;
			int64_t			fSelectedId;

			BListView*		fList;
			BButton*		fAddVial;
			BButton*		fAddOther;
			BButton*		fAddInsulin;
			BButton*		fDelete;

			BTextControl*	fName;
			BTextControl*	fDoseLabel;
			BTextControl*	fParts;
			BTextControl*	fAmount;
			BCheckBox*		fAskAmount;
			BMenuField*		fDevice;
			BTextControl*	fConcentration;
			BTextControl*	fClock;
			BButton*		fUseCalculator;
			BMenuField*		fRepeat;
			BTextControl*	fEveryDays;
			BCheckBox*		fWeekdays[7];
			BMenuField*		fTimes;
			BTextControl*	fStart;
			BTextControl*	fEnd;
			BTextControl*	fSupply;
			BTextControl*	fStock;
			BStringView*	fStockUnit;
			BTextControl*	fPerContainer;
			BStringView*	fPerUnit;
			BTextControl*	fWarnDays;
			BStringView*	fDaysLabel;
			BGroupView*		fWeekdayRow;
			BCheckBox*		fActive;
			BTextView*		fStatus;
			BButton*		fNewVial;
			BButton*		fTake;
};

#endif	// PEPTIDE_DOSE_MEDS_VIEW_H
