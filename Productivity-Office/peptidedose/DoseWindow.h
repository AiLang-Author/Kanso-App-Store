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

class BMenuBar;
class BMenuField;
class BPopUpMenu;
class BStringView;
class BTextControl;
class BTextView;
class SyringeView;

class DoseWindow : public BWindow {
public:
							DoseWindow(const BMessage& settings);

	virtual	void			MessageReceived(BMessage* message);
	virtual	bool			QuitRequested();

			void			SaveTo(BMessage& settings) const;

private:
			BMenuBar*		_BuildMenuBar();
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
};

#endif	// PEPTIDE_DOSE_WINDOW_H
