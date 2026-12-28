/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "DoseWindow.h"

#include <Alert.h>
#include <Application.h>
#include <LayoutBuilder.h>
#include <MenuBar.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Path.h>
#include <Screen.h>
#include <SeparatorView.h>
#include <StringView.h>
#include <TabView.h>
#include <TextControl.h>
#include <TextView.h>

#include <cstring>
#include <ctime>

#include "AmountWindow.h"
#include "Format.h"
#include "LogView.h"
#include "MedsView.h"
#include "ReadingsView.h"
#include "ScheduleView.h"
#include "Settings.h"
#include "SyringeView.h"

using namespace dose;

enum {
	kMsgChanged = 'chng',
	kMsgMode = 'mode',
	kMsgSyringe = 'syrg',
	kMsgDoseUnit = 'dunt',
	kMsgReset = 'rset',
	kMsgAbout = 'abut'
};

static const char* kNote = "Medication Manager does arithmetic only. Check every "
	"dose against the product's label and your clinician's instructions "
	"before you draw it.";


DoseWindow::DoseWindow(const BMessage& settings)
	:
	BWindow(BRect(0, 0, 0, 0), "Medication Manager", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE
			| B_ASYNCHRONOUS_CONTROLS),
	fMode(kSolveDraw),
	fSyringe(2),
	fDoseInMg(false),
	fWarnedDay(-1)
{
	const int32 savedMode = settings.FindInt32("mode");
	if (savedMode == kSolveWater || savedMode == kSolveStrength)
		fMode = static_cast<Mode>(savedMode);
	int32 syringe;
	if (settings.FindInt32("syringe", &syringe) == B_OK
		&& syringe >= 0 && syringe < kSyringeCount)
		fSyringe = syringe;
	settings.FindBool("dose_mg", &fDoseInMg);

	fModeField = new BMenuField("mode", "Work out:", _BuildModeMenu());
	fSyringeField = new BMenuField("syringe", "Syringe:", _BuildSyringeMenu());
	fVialControl = _BuildNumberField("vial", "Peptide in the vial:");
	fWaterControl = _BuildNumberField("water", "Bacteriostatic water:");
	fDoseControl = _BuildNumberField("dose", "Dose:");
	fDoseUnitField = new BMenuField("dose_unit", NULL, _BuildDoseUnitMenu());
	fTargetControl = _BuildNumberField("target", "Draw for each dose:");
	fTargetUnit = new BStringView("target_unit", "units");
	fWaterUnit = new BStringView("water_unit", "mL");
	fWaterUnit->SetToolTip("The water as the chosen syringe measures it.");
	fStrengthControl = _BuildNumberField("strength", "Each unit holds:");
	fStrengthUnit = new BStringView("strength_unit", "mcg");
	fStrengthControl->SetToolTip("How much peptide one unit of the syringe "
		"should hold after mixing, in mcg.");

	fVialControl->SetToolTip("The amount printed on the vial, in mg.");
	fWaterControl->SetToolTip("The water you add to the vial, in mL.");
	fTargetControl->SetToolTip(
		"How much each dose should fill the syringe.");

	fSyringeView = new SyringeView();

	fAnswer = new BTextView("answer");
	fAnswer->MakeEditable(false);
	fAnswer->SetWordWrap(true);
	fAnswer->SetStylable(true);
	fAnswer->AdoptSystemColors();
	font_height height;
	be_plain_font->GetHeight(&height);
	const float line = height.ascent + height.descent + height.leading;
	fAnswer->SetExplicitMinSize(BSize(be_plain_font->StringWidth("m") * 40,
		line * 12));

	// The mix ratio for each common amount of water, beside the answer.
	fMixTable = new BTextView("mix_table");
	fMixTable->MakeEditable(false);
	fMixTable->SetWordWrap(false);
	fMixTable->SetStylable(true);
	fMixTable->AdoptSystemColors();
	fMixTable->SetTabWidth(be_plain_font->StringWidth("2.5 mL (250 units)  "));
	fMixTable->SetExplicitMinSize(BSize(
		be_plain_font->StringWidth("m") * 26, line * 9));

	_OpenDatabase();
	fMedsView = new MedsView(this);
	fScheduleView = new ScheduleView(this);
	fLogView = new LogView(this);
	fReadingsView = new ReadingsView(this, settings);

	fTabs = new BTabView("tabs", B_WIDTH_FROM_LABEL);
	fTabs->AddTab(_BuildCalculator());
	fTabs->AddTab(fMedsView);
	fTabs->AddTab(fScheduleView);
	fTabs->AddTab(fLogView);
	fTabs->AddTab(fReadingsView);
	fTabs->SetBorder(B_NO_BORDER);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(_BuildMenuBar())
		.Add(fTabs);

	int32 tab;
	if (settings.FindInt32("tab", &tab) == B_OK && tab >= 0
		&& tab < fTabs->CountTabs())
		fTabs->Select(tab);
	int32 period;
	if (settings.FindInt32("period", &period) == B_OK)
		fScheduleView->SetPeriod(period);
	// The schedule checks once a minute whether the day has changed.
	SetPulseRate(60 * 1000000);

	_Restore(settings);
	_UpdateModeControls();
	_UpdateUnitLabels();
	_Recalculate();
	fVialControl->MakeFocus(true);
	if (!fOpenError.empty()) {
		ShowError("The medication tracker cannot open its database. The "
			"calculator works; medications and doses are not saved.",
			fOpenError);
	}
	fWarnedDay = -1;
	_WarnLow();
}


BView*
DoseWindow::_BuildCalculator()
{
	BGroupView* calculator = new BGroupView("Calculator", B_VERTICAL);
	BLayoutBuilder::Group<>(calculator, B_VERTICAL, 0)
		.AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_WINDOW_SPACING)
			.AddGrid(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
				.AddMenuField(fModeField, 0, 0, B_ALIGN_HORIZONTAL_UNSET, 2)
				.AddMenuField(fSyringeField, 0, 1, B_ALIGN_HORIZONTAL_UNSET, 2)
				.AddTextControl(fVialControl, 0, 2)
				.Add(new BStringView("vial_unit", "mg"), 2, 2)
				.AddTextControl(fWaterControl, 0, 3)
				.Add(fWaterUnit, 2, 3)
				.AddTextControl(fDoseControl, 0, 4)
				.Add(fDoseUnitField, 2, 4)
				.AddTextControl(fTargetControl, 0, 5)
				.Add(fTargetUnit, 2, 5)
				.AddTextControl(fStrengthControl, 0, 6)
				.Add(fStrengthUnit, 2, 6)
			.End()
			.Add(new BSeparatorView(B_HORIZONTAL))
			.Add(fSyringeView)
			.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
				.Add(fAnswer, 3)
				.Add(fMixTable, 2)
			.End()
		.End();
	return calculator;
}



DoseWindow::~DoseWindow()
{
}


void
DoseWindow::_OpenDatabase()
{
	BPath path;
	if (DatabasePath(path) != B_OK) {
		fOpenError = "The settings folder cannot be found.";
		return;
	}
	if (!fMedBook.Open(path.Path(), fOpenError) && fOpenError.empty())
		fOpenError = "The database cannot be opened.";
	else if (fMedBook.IsOpen())
		fOpenError.clear();
}


BMenuBar*
DoseWindow::_BuildMenuBar()
{
	BMenuBar* bar = new BMenuBar("menu");
	BMenu* file = new BMenu("File");
	file->AddItem(new BMenuItem("Clear values", new BMessage(kMsgReset)));
	file->AddSeparatorItem();
	file->AddItem(new BMenuItem("About Medication Manager" B_UTF8_ELLIPSIS,
		new BMessage(kMsgAbout)));
	file->AddSeparatorItem();
	file->AddItem(new BMenuItem("Close", new BMessage(B_QUIT_REQUESTED),
		'W'));
	BMenuItem* quit = new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED),
		'Q');
	quit->SetTarget(be_app);
	file->AddItem(quit);
	bar->AddItem(file);
	return bar;
}


BPopUpMenu*
DoseWindow::_BuildModeMenu()
{
	BPopUpMenu* menu = new BPopUpMenu("mode");
	const char* labels[] = {
		"How much to draw (I know the water)",
		"How much water to mix (I know the units per dose)",
		"How much water to mix (I know the mcg per unit)"
	};
	for (int32 i = 0; i < 3; i++) {
		BMessage* message = new BMessage(kMsgMode);
		message->AddInt32("mode", i);
		BMenuItem* item = new BMenuItem(labels[i], message);
		item->SetMarked(i == fMode);
		menu->AddItem(item);
	}
	return menu;
}


BPopUpMenu*
DoseWindow::_BuildSyringeMenu()
{
	BPopUpMenu* menu = new BPopUpMenu("syringe");
	for (int32 i = 0; i < kSyringeCount; i++) {
		BMessage* message = new BMessage(kMsgSyringe);
		message->AddInt32("syringe", i);
		BMenuItem* item = new BMenuItem(kSyringes[i].name, message);
		item->SetMarked(i == fSyringe);
		menu->AddItem(item);
	}
	return menu;
}


BPopUpMenu*
DoseWindow::_BuildDoseUnitMenu()
{
	BPopUpMenu* menu = new BPopUpMenu("dose_unit");
	BMessage* mcg = new BMessage(kMsgDoseUnit);
	mcg->AddBool("mg", false);
	BMessage* mg = new BMessage(kMsgDoseUnit);
	mg->AddBool("mg", true);
	BMenuItem* mcgItem = new BMenuItem("mcg", mcg);
	BMenuItem* mgItem = new BMenuItem("mg", mg);
	mcgItem->SetMarked(!fDoseInMg);
	mgItem->SetMarked(fDoseInMg);
	menu->AddItem(mcgItem);
	menu->AddItem(mgItem);
	return menu;
}


BTextControl*
DoseWindow::_BuildNumberField(const char* name, const char* label)
{
	BTextControl* control = new BTextControl(name, label, "",
		new BMessage(kMsgChanged));
	control->SetModificationMessage(new BMessage(kMsgChanged));
	control->SetAlignment(B_ALIGN_LEFT, B_ALIGN_RIGHT);
	BTextView* text = control->TextView();
	const char* allowed = "0123456789.,";
	for (int32 c = 0; c < 256; c++) {
		if (c >= ' ' && strchr(allowed, c) == NULL)
			text->DisallowChar(c);
	}
	return control;
}


void
DoseWindow::_Restore(const BMessage& settings)
{
	BRect frame;
	if (settings.FindRect("frame", &frame) == B_OK
		&& BScreen(this).Frame().Contains(frame.LeftTop())) {
		MoveTo(frame.LeftTop());
		ResizeTo(frame.Width(), frame.Height());
	} else {
		ResizeToPreferred();
		CenterOnScreen();
	}

	const char* text;
	if (settings.FindString("vial", &text) == B_OK)
		fVialControl->SetText(text);
	else
		fVialControl->SetText("5");
	if (settings.FindString("water", &text) == B_OK)
		fWaterControl->SetText(text);
	else
		fWaterControl->SetText("2");
	if (settings.FindString("dose", &text) == B_OK)
		fDoseControl->SetText(text);
	else
		fDoseControl->SetText("250");
	if (settings.FindString("target", &text) == B_OK)
		fTargetControl->SetText(text);
	else
		fTargetControl->SetText("10");
	if (settings.FindString("strength", &text) == B_OK)
		fStrengthControl->SetText(text);
	else
		fStrengthControl->SetText("25");
}


void
DoseWindow::_ResetValues()
{
	fVialControl->SetText("");
	fWaterControl->SetText("");
	fDoseControl->SetText("");
	fTargetControl->SetText("");
	fStrengthControl->SetText("");
	fVialControl->MakeFocus(true);
	_Recalculate();
}


void
DoseWindow::SaveTo(BMessage& settings) const
{
	settings.MakeEmpty();
	settings.AddRect("frame", Frame());
	settings.AddInt32("mode", fMode);
	settings.AddInt32("syringe", fSyringe);
	settings.AddBool("dose_mg", fDoseInMg);
	settings.AddString("vial", fVialControl->Text());
	settings.AddString("water", fWaterControl->Text());
	settings.AddString("dose", fDoseControl->Text());
	settings.AddString("target", fTargetControl->Text());
	settings.AddString("strength", fStrengthControl->Text());
	settings.AddInt32("tab", fTabs->Selection());
	settings.AddInt32("period", fScheduleView->CurrentPeriod());
	fReadingsView->SaveTo(settings);
}


bool
DoseWindow::QuitRequested()
{
	BMessage settings;
	SaveTo(settings);
	SaveSettings(settings);
	return true;
}


void
DoseWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgChanged:
			_Recalculate();
			break;

		case kMsgMode:
		{
			int32 mode;
			if (message->FindInt32("mode", &mode) == B_OK)
				fMode = mode == kSolveWater || mode == kSolveStrength
					? static_cast<Mode>(mode) : kSolveDraw;
			_UpdateModeControls();
			_Recalculate();
			break;
		}

		case kMsgSyringe:
		{
			int32 syringe;
			if (message->FindInt32("syringe", &syringe) == B_OK
				&& syringe >= 0 && syringe < kSyringeCount)
				fSyringe = syringe;
			_UpdateUnitLabels();
			_Recalculate();
			break;
		}

		case kMsgDoseUnit:
			message->FindBool("mg", &fDoseInMg);
			_Recalculate();
			break;

		case kMsgReset:
			_ResetValues();
			break;

		case kMsgAmountTaken:
			_TakeAmount(message);
			break;
		case kMsgAbout:
			_ShowAbout();
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
DoseWindow::_UpdateModeControls()
{
	fWaterControl->SetEnabled(fMode == kSolveDraw);
	fTargetControl->SetEnabled(fMode == kSolveWater);
	fStrengthControl->SetEnabled(fMode == kSolveStrength);
}


void
DoseWindow::_UpdateUnitLabels()
{
	const bool units = kSyringes[fSyringe].unitsPerMl > 0;
	fTargetUnit->SetText(units ? "units" : "mL");
	fStrengthControl->SetLabel(units ? "Each unit holds:"
		: "Each 0.01 mL holds:");
}


bool
DoseWindow::_ReadInput(Input& input, BString& error)
{
	const Syringe& syringe = kSyringes[fSyringe];
	input.mode = fMode;
	input.syringe = fSyringe;

	if (!ParseFixed(fVialControl->Text(), 6, kMaxMassNg, input.vialNg)
		|| input.vialNg == 0) {
		error = "Enter the peptide in the vial, in mg (up to 1000).";
		return false;
	}
	if (!ParseFixed(fDoseControl->Text(), fDoseInMg ? 6 : 3, kMaxMassNg,
			input.doseNg)
		|| input.doseNg == 0) {
		error = fDoseInMg ? "Enter the dose in mg." : "Enter the dose in mcg.";
		return false;
	}

	if (fMode == kSolveDraw) {
		if (!ParseFixed(fWaterControl->Text(), 3, kMaxVolumeNl / 1000,
				input.waterNl)
			|| input.waterNl == 0) {
			error = "Enter the bacteriostatic water in mL (up to 100).";
			return false;
		}
		// Thousandths of a mL to nanolitres.
		input.waterNl *= 1000;
		return true;
	}

	if (fMode == kSolveStrength) {
		if (!ParseFixed(fStrengthControl->Text(), 3, kMaxMassNg,
				input.ngPerUnit)
			|| input.ngPerUnit == 0) {
			error = syringe.unitsPerMl > 0
				? "Enter how many mcg each unit should hold."
				: "Enter how many mcg each 0.01 mL should hold.";
			return false;
		}
		return true;
	}

	if (syringe.unitsPerMl > 0) {
		// Hundredths of a unit; the limit is 100 mL of units.
		int64_t centiUnits;
		if (!ParseFixed(fTargetControl->Text(), 2,
				100 * syringe.unitsPerMl * 100, centiUnits)
			|| centiUnits == 0) {
			error = "Enter how many units each dose should be.";
			return false;
		}
		input.targetNl = MulDivRound(centiUnits, kNlPerMl,
			syringe.unitsPerMl * 100);
		return true;
	}
	if (!ParseFixed(fTargetControl->Text(), 3, kMaxVolumeNl / 1000,
			input.targetNl)
		|| input.targetNl == 0) {
		error = "Enter how many mL each dose should be.";
		return false;
	}
	input.targetNl *= 1000;
	return true;
}


void
DoseWindow::_Recalculate()
{
	Input input = {};
	BString error;
	if (fMode == kSolveDraw) {
		// The water in units shows as soon as it is typed, before the
		// other fields are filled in.
		int64_t thousandths = 0;
		if (ParseFixed(fWaterControl->Text(), 3, kMaxVolumeNl / 1000,
				thousandths))
			_ShowWater(thousandths * 1000);
		else
			_ShowWater(0);
	}
	if (!_ReadInput(input, error)) {
		_ClearMixTable();
		fSyringeView->SetFill(fSyringe, 0, false);
		_Show(error.String(), "");
		return;
	}

	Result result = Solve(input);
	if (result.problem == kNoProblem)
		_ShowMixTable(input, result.waterNl);
	else
		_ClearMixTable();
	switch (result.problem) {
		case kDoseOverVial:
			fSyringeView->SetFill(fSyringe, 0, false);
			_Show("The dose is more than the whole vial.",
				"Check the dose unit (mcg or mg) and the vial amount.");
			return;
		case kWaterTooMuch:
			fSyringeView->SetFill(fSyringe, 0, false);
			_Show("That needs more than 100 mL of water.",
				fMode == kSolveStrength
					? "Choose a stronger mix (more mcg per unit)."
					: "Choose a larger draw for each dose, or a smaller vial.");
			return;
		case kWaterTooLittle:
			fSyringeView->SetFill(fSyringe, 0, false);
			_Show("That is less water than one unit of the syringe.",
				"Each unit cannot hold more than the whole vial. Check the "
				"mcg per unit and the vial amount.");
			return;
		case kZeroInput:
			fSyringeView->SetFill(fSyringe, 0, false);
			_Show("Enter the values above.", "");
			return;
		case kNoProblem:
			break;
	}

	if (fMode != kSolveDraw)
		_ShowWater(result.waterNl);
	fSyringeView->SetFill(fSyringe, result.perDrawNl, result.draws > 1);
	BString heading;
	BString body;
	_DescribeResult(input, result, heading, body);
	_Show(heading.String(), body.String());
}


void
DoseWindow::_DescribeResult(const Input& input, const Result& result,
	BString& heading, BString& body) const
{
	const Syringe& syringe = kSyringes[fSyringe];

	if (input.mode == kSolveWater || input.mode == kSolveStrength) {
		heading << "Mix ";
		AppendMl(heading, result.waterNl);
		if (syringe.unitsPerMl > 0) {
			heading << " (";
			AppendReading(heading, syringe, result.waterNl);
			heading << ")";
		}
		heading << " of bacteriostatic water into the ";
		AppendMass(heading, input.vialNg);
		heading << " vial.";
		body << "Then draw ";
		AppendReading(body, syringe, result.drawNl);
		body << " for each ";
		AppendMass(body, input.doseNg);
		body << " dose.\n";
	} else {
		heading << "Draw ";
		AppendReading(heading, syringe, result.drawNl);
		if (syringe.unitsPerMl > 0) {
			heading << " (";
			AppendMl(heading, result.drawNl);
			heading << ")";
		}
		heading << " for ";
		AppendMass(heading, input.doseNg);
		heading << ".";
	}

	body << "Mix ratio: ";
	AppendMass(body, input.vialNg);
	body << " in ";
	AppendMl(body, result.waterNl);
	body << " of water, " << (syringe.unitsPerMl > 0 ? "1 unit" : "0.01 mL")
		<< " holds ";
	AppendMass(body, MulDivRound(input.vialNg, UnitNl(syringe),
		result.waterNl));
	body << ".\n";

	if (result.draws > 1) {
		body << "That is more than one full syringe: draw " << result.draws
			<< " times, ";
		AppendReading(body, syringe, result.perDrawNl);
		body << " each, or choose a larger syringe.\n";
	}
	if (result.offMark) {
		AppendReading(body, syringe, result.perDrawNl);
		body << " falls between marks. The nearest mark, ";
		AppendReading(body, syringe, result.markDrawNl);
		body << ", gives ";
		AppendMass(body, result.markDoseNg);
		body << ".\n";
	}
	if (result.tooSmall) {
		body << "The dose is under two marks on this syringe, too small to "
			"measure well.";
		if (result.suggestWaterNl > 0) {
			body << " Mixing the vial with ";
			AppendMl(body, result.suggestWaterNl);
			body << " of water makes it larger.";
		}
		body << "\n";
	}

	body << "\nStrength: ";
	AppendMass(body, result.concentrationNgPerMl);
	body << " per mL. Each mark (";
	AppendReading(body, syringe, syringe.markNl);
	body << ") holds ";
	AppendMass(body, result.ngPerMark);
	body << ".\n";

	body << "The vial holds " << result.dosesPerVial
		<< (result.dosesPerVial == 1 ? " dose" : " doses");
	if (result.leftoverNg > 0) {
		body << " and ";
		AppendMass(body, result.leftoverNg);
		body << " left over";
	}
	body << ".\n";

	// Measuring the water with the same syringe.
	body << "To measure ";
	AppendMl(body, result.waterNl);
	if (syringe.unitsPerMl > 0) {
		body << " (";
		AppendReading(body, syringe, result.waterNl);
		body << ")";
	}
	body << " of water with this syringe: ";
	if (result.waterFills > 0) {
		body << result.waterFills
			<< (result.waterFills == 1 ? " full syringe" : " full syringes");
		if (result.waterRestNl > 0)
			body << " and ";
	}
	if (result.waterRestNl > 0)
		AppendReading(body, syringe, result.waterRestNl);
	body << ".";
}


// Shows waterNl beside the water field in the chosen syringe's units:
// "mL = 200 units". When the water is worked out, it also goes in the
// field. The field sends a change message when its text changes, so the
// text is set only when it differs: the next pass finds it equal and stops.
void
DoseWindow::_ShowWater(int64_t waterNl)
{
	const Syringe& syringe = kSyringes[fSyringe];
	BString label("mL");
	if (waterNl > 0 && syringe.unitsPerMl > 0) {
		label << " = ";
		AppendReading(label, syringe, waterNl);
	}
	fWaterUnit->SetText(label.String());

	if (fMode == kSolveDraw || waterNl <= 0)
		return;
	char number[32];
	FormatFixed(MulDivRound(waterNl, 1, 1000), 3, number, sizeof(number));
	if (strcmp(fWaterControl->Text(), number) != 0)
		fWaterControl->SetText(number);
}


void
DoseWindow::_ClearMixTable()
{
	fMixTable->SetText("Mix ratio\n\nEnter the vial and the dose to "
		"see what each amount of water gives.");
	fMixTable->SetFontAndColor(0, 9, be_bold_font);
}


void
DoseWindow::_ShowMixTable(const Input& input, int64_t yourWaterNl)
{
	const Syringe& syringe = kSyringes[fSyringe];
	const bool units = syringe.unitsPerMl > 0;
	const int64_t unitNl = UnitNl(syringe);

	BString heading("Mix ratio for a ");
	AppendMass(heading, input.vialNg);
	heading << " vial";
	BString text(heading);
	text << "\nWater\t" << (units ? "1 unit holds" : "0.01 mL holds")
		<< "\tYour dose\n";

	// The common amounts, with yours in its place when it is not one.
	int64_t waters[kMixWaterCount + 1];
	int32 count = 0;
	int32 yours = -1;
	for (int32 i = 0; i < kMixWaterCount; i++) {
		if (yours < 0 && yourWaterNl <= kMixWaterNl[i]) {
			yours = count;
			waters[count++] = yourWaterNl;
			if (kMixWaterNl[i] == yourWaterNl)
				continue;
		}
		waters[count++] = kMixWaterNl[i];
	}
	if (yours < 0) {
		yours = count;
		waters[count++] = yourWaterNl;
	}

	for (int32 i = 0; i < count; i++) {
		AppendMl(text, waters[i]);
		if (units) {
			// The water as this syringe measures it.
			text << " (";
			AppendReading(text, syringe, waters[i]);
			text << ")";
		}
		text << "\t";
		AppendMass(text, MulDivRound(input.vialNg, unitNl, waters[i]));
		text << "\t";
		AppendReading(text, syringe, DrawNl(input.vialNg, waters[i],
			input.doseNg));
		text << "\n";
	}
	fMixTable->SetText(text.String());

	rgb_color color = ui_color(B_DOCUMENT_TEXT_COLOR);
	fMixTable->SetFontAndColor(0, text.Length(), be_plain_font, B_FONT_ALL,
		&color);
	fMixTable->SetFontAndColor(0, heading.Length(), be_bold_font, B_FONT_ALL,
		&color);
	// Your mix in bold. Lines 0 and 1 are the headings.
	const int32 start = fMixTable->OffsetAt(2 + yours);
	const int32 end = fMixTable->OffsetAt(3 + yours);
	fMixTable->SetFontAndColor(start, end, be_bold_font, B_FONT_ALL, &color);
}


void
DoseWindow::_Show(const char* heading, const char* body)
{
	BString text(heading);
	text << "\n" << body << "\n\n" << kNote;
	fAnswer->SetText(text.String());

	// The heading in bold, the rest plain. The whole text is set plain
	// first: new text takes the style last used.
	rgb_color color = ui_color(B_DOCUMENT_TEXT_COLOR);
	fAnswer->SetFontAndColor(0, text.Length(), be_plain_font, B_FONT_ALL,
		&color);
	fAnswer->SetFontAndColor(0, strlen(heading), be_bold_font, B_FONT_ALL,
		&color);
}


dose::MedBook&
DoseWindow::Meds()
{
	return fMedBook;
}


bool
DoseWindow::CalculatorMix(Mix& mix, BString& problem)
{
	Input input = {};
	if (!_ReadInput(input, problem))
		return false;
	Result result = Solve(input);
	if (result.problem != kNoProblem) {
		problem = "the calculator shows a problem with these values.";
		return false;
	}
	mix.syringe = fSyringe;
	mix.vialNg = input.vialNg;
	mix.waterNl = result.waterNl;
	mix.doseNg = input.doseNg;
	return true;
}


void
DoseWindow::BookChanged()
{
	fMedsView->Refresh();
	fScheduleView->Refresh();
	fLogView->Refresh();
	fReadingsView->Refresh();
	// At midnight the schedule refreshes the tabs: warn for the new day.
	if (LocalDay(static_cast<int64_t>(time(NULL))) != fWarnedDay)
		_WarnLow();
}


// Once a day, lists what runs out within its warning days.
void
DoseWindow::_WarnLow()
{
	const Book& book = fMedBook.Data();
	const int64_t today = LocalDay(static_cast<int64_t>(time(NULL)));
	fWarnedDay = today;
	BString text("Running low\n\n");
	bool any = false;
	for (const Med& med : book.meds) {
		if (!IsRunningLow(book, med, today))
			continue;
		AppendLowLine(text, book, med, today);
		text << "\n";
		any = true;
	}
	if (!any)
		return;
	text << "\nThe Schedule tab lists these at the top until there is "
		"enough again. Enter new stock in the Medications tab.";
	BAlert* alert = new BAlert("Running low", text.String(), "OK", NULL,
		NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
	alert->Go(NULL);
}


void
DoseWindow::TakeDose(int64_t medId)
{
	const Med* med = FindMed(fMedBook.Data(), medId);
	if (med == NULL)
		return;
	if (med->kind == kInsulinMed && med->askAmount) {
		AmountWindow* ask = new AmountWindow(this, *med, BMessenger(this));
		ask->Show();
		return;
	}
	std::string error;
	if (!fMedBook.TakeDose(medId, static_cast<int64_t>(time(NULL)), error))
		ShowError("The dose was not recorded.", error);
	BookChanged();
}


void
DoseWindow::_TakeAmount(BMessage* message)
{
	int64 medId;
	int64 amount;
	if (message->FindInt64("med", &medId) != B_OK
		|| message->FindInt64("amount", &amount) != B_OK)
		return;
	std::string error;
	if (!fMedBook.TakeDoseOf(medId, amount, static_cast<int64_t>(time(NULL)),
			error))
		ShowError("The dose was not recorded.", error);
	BookChanged();
}


void
DoseWindow::ShowError(const char* what, const std::string& error)
{
	BString text(what);
	if (!error.empty())
		text << "\n\n" << error.c_str();
	BAlert* alert = new BAlert("Medication Manager", text.String(), "OK", NULL,
		NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
	alert->Go(NULL);
}


void
DoseWindow::_ShowAbout()
{
	BAlert* alert = new BAlert("About Medication Manager",
		"Medication Manager\n\n"
		"Keeps your medications, their schedules and every dose you take: "
		"pills, insulin, and peptides mixed with bacteriostatic water. "
		"Records glucose readings and charts them with your insulin "
		"doses.\n\n"
		"The calculator works out how much to draw into a syringe for a "
		"dose from a mixed vial, or how much water to mix so a dose fills a "
		"chosen amount of the syringe.\n\n"
		"Copyright 2026 Sean Collins, 2 Paws Machine and Engineering. "
		"MIT License.\n\n"
		"Medication Manager does arithmetic and keeps records only. It is "
		"not medical advice.",
		"OK");
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
	alert->Go(NULL);
}
