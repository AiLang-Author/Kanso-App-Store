/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * Medication Manager: medications, their schedules, the doses taken and
 * glucose readings, with a calculator for how much to draw into a syringe
 * or how much
 * bacteriostatic water to mix, for a dose from a vial of powder.
 */
#include <Application.h>

#include "DoseWindow.h"
#include "Settings.h"

static const char* kSignature = "application/x-vnd.Kanso-MedicationManager";


class DoseApp : public BApplication {
public:
	DoseApp()
		:
		BApplication(kSignature)
	{
	}

	virtual void ReadyToRun()
	{
		MoveOldFiles();
		BMessage settings;
		LoadSettings(settings);
		DoseWindow* window = new DoseWindow(settings);
		window->Show();
	}
};


int
main()
{
	DoseApp app;
	app.Run();
	return 0;
}
