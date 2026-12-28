/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * The one window: the mix and the dose on top, the syringe and the
 * answer below. Every keystroke recalculates.
 */
#ifndef PEPTIDE_DOSE_WINDOW_H
#define PEPTIDE_DOSE_WINDOW_H

#include <String.h>
#include <Window.h>

#include "DoseMath.h"
#include "MedBook.h"
#include "TrackerHost.h"

class BMenuBar;
class BMenuField;
class BPopUpMenu;
class BStringView;
class BTabView;
class LogView;
class MedsView;
class ReadingsView;
class ScheduleView;
class BTextControl;
class BTextView;
class SyringeView;

class DoseWindow : public BWindow, public TrackerHost {
public:
							DoseWindow(const BMessage& settings);
	virtual					~DoseWindow();

	virtual	void			MessageReceived(BMessage* message);
	virtual	bool			QuitRequested();

			void			SaveTo(BMessage& settings) const;

	// TrackerHost
	virtual	dose::MedBook&	Meds();
	virtual	bool			CalculatorMix(dose::Mix& mix,
								BString& problem);
	virtual	void			TakeDose(int64_t medId);
	virtual	void			BookChanged();
	virtual	void			ShowError(const char* what,
								const std::string& error);

private:
			BMenuBar*		_BuildMenuBar();
			BView*			_BuildCalculator();
			void			_OpenDatabase();
			BPopUpMenu*		_BuildModeMenu();
			BPopUpMenu*		_BuildSyringeMenu();
			BPopUpMenu*		_BuildDoseUnitMenu();
			BTextControl*	_BuildNumberField(const char* name,
								const char* label);
			void			_Restore(const BMessage& settings);
			void			_ResetValues();
			void			_UpdateModeControls();
			void			_UpdateUnitLabels();
			bool			_ReadInput(dose::Input& input, BString& error);
			void			_Recalculate();
			void			_Show(const char* heading, const char* body);
			void			_DescribeResult(const dose::Input& input,
								const dose::Result& result, BString& heading,
								BString& body) const;
			void			_ShowMixTable(const dose::Input& input,
								int64_t yourWaterNl);
			void			_ClearMixTable();
			void			_ShowWater(int64_t waterNl);
			void			_ShowAbout();
			void			_TakeAmount(BMessage* message);
			void			_WarnLow();

			dose::Mode		fMode;
			int32_t			fSyringe;
			bool			fDoseInMg;

			BMenuField*		fModeField;
			BMenuField*		fSyringeField;
			BTextControl*	fVialControl;
			BTextControl*	fWaterControl;
			BStringView*	fWaterUnit;
			BTextControl*	fDoseControl;
			BMenuField*		fDoseUnitField;
			BTextControl*	fTargetControl;
			BStringView*	fTargetUnit;
			BTextControl*	fStrengthControl;
			BStringView*	fStrengthUnit;
			SyringeView*	fSyringeView;
			BTextView*		fAnswer;
			BTextView*		fMixTable;

			dose::MedBook	fMedBook;
			std::string		fOpenError;
			BTabView*		fTabs;
			MedsView*		fMedsView;
			ScheduleView*	fScheduleView;
			LogView*		fLogView;
			ReadingsView*	fReadingsView;
			// The day the running-low alert was last shown.
			int64_t			fWarnedDay;
};

#endif	// PEPTIDE_DOSE_WINDOW_H
