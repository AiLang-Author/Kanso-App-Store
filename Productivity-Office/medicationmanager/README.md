# Medication Manager

A medication tracker with a schedule, a dose log and glucose readings, and a dose and mixing calculator. It keeps pills (an antibiotic course, a daily tablet), insulin by units, and peptide vials mixed with bacteriostatic water. It charts glucose readings with insulin doses and exports everything as CSV. The calculator works out how much to draw into a syringe for a dose from a mixed vial, or how much water to mix so that each dose fills a chosen amount of the syringe.

It grew out of Peptide Dose, which is still its own app in the store (`Productivity-Office/peptidedose`). The first time Medication Manager starts, it copies Peptide Dose's settings and database, if there are any, and works on the copy; Peptide Dose keeps its own. (Version 1.1.0 moved them instead; 1.1.1 copies.)

- Upstream: native Kanso app
- Licence: MIT, file `LICENSE`
- Store category: Productivity-Office; Deskbar section: Productivity
- Status: works with gaps

## What it does

Pick what to work out:

- **How much to draw.** You know the water. Enter the peptide in the vial (mg), the bacteriostatic water you added (mL) and the dose (mcg or mg). It tells you the units or mL to draw.
- **How much water to mix (I know the units per dose).** Enter the vial, the dose and how much each dose should fill the syringe. It tells you the water to add.
- **How much water to mix (I know the mcg per unit).** Enter the vial and how much peptide one unit of the syringe should hold (0.01 mL on a syringe marked in mL). It tells you the water to add, for example 10 mg at 50 mcg per unit is 2 mL (200 units).

Beside the water field, the water shows in the chosen syringe's units as you type: on a U-100 syringe "mL = 200 units" for 2 mL. When the app works the water out, it fills the field with it. Every water amount in the answer and the table is given in mL and, on an insulin syringe, in units.

Syringes: U-100 insulin 0.3, 0.5 and 1 mL; U-40 insulin 1 mL; tuberculin 1 mL (0.01 mL marks); Luer 3 mL and 5 mL. The window draws the chosen syringe with its marks, filled to the dose.

Beside the answer, the **mix ratio** table lists, for the vial, what each amount of water gives: 0.5 to 5 mL (with the units on an insulin syringe), what one unit holds (0.01 mL on a syringe marked in mL), and how many units your dose is. Your own mix is the bold row. The answer repeats it in one line, for example "Mix ratio: 5 mg in 2 mL of water, 1 unit holds 25 mcg."

The answer also gives:

- the strength in mg per mL, and what one mark on the syringe holds;
- how many doses the vial holds, and what is left over;
- how to measure the water with the same syringe (full syringes plus a remainder);
- when the dose falls between marks, the nearest mark and the dose it gives;
- when the dose is more than one syringe, how many draws it takes;
- when the dose is under two marks, too small to measure well, how much water makes it bigger.

It does arithmetic only. The window says so, and so does the About box.

## Medication tracker

The window has five tabs: Calculator, Medications, Schedule, Log and Readings.

- **Medications.** Three kinds, each showing only its own fields:
  - *Add from calculator* saves the vial, water, dose and syringe in the Calculator tab as a peptide. A vial can be a blend: write each peptide and its mg in the vial, "CJC-1295 5, Ipamorelin 5", and every dose shows each peptide's share. *New vial mixed now* starts a full vial.
  - *Add pills or other* adds tablets, capsules, drops and the like: what one of them is ("500 mg capsule"), how many per dose (2, or 0.5 for half a tablet) and how many are on hand.
  - *Add insulin* adds an insulin taken by units: its strength (units per mL, 100 for U-100), a pen or a syringe, the units a dose, and the units left in the pen or vial. With *Ask the units each time*, *Take dose now* asks how many units were taken. With a syringe made for another strength, the dose also shows in mL and in the syringe's marks.

  Each medication has a schedule: every day, every few days, or chosen weekdays, 1 to 6 times a day or at given times of day ("06:00, 14:00, 22:00"), from a start day, and can be paused. A course or cycle can end: give the last day, or a number of days ("10", "60") counted from the start; after it no doses are due. The status shows today's doses taken, what is left in the vial or supply, and the day to mix a new vial, start a new pen or restock. *Take dose now* records a dose.

  **Stock.** *In stock* is the unopened vials, pens or bottles besides the one in use; *Each holds* is what one pen or bottle holds (a stock vial is the same as the vial in use). The status then counts every dose left, stock and all, and the day it runs out. *New vial mixed now*, *Started a new pen* or *Opened a new bottle* starts the next one and takes it from the stock. *Warn me* (3 days to start, 0 for off) marks a medication as running low that many days before it runs out: the Schedule tab lists it at the top under *Running low*, and a message says so when the app opens and at midnight.
- **Schedule.** A day, a week or a month: each day's doses, taken or due, with their times, and totals for the period: doses, units, mg (per peptide in a blend), vials needed, pills, insulin units due and taken, and the units for each kind of syringe added up.
- **Log.** Every dose taken, newest first. Take a dose of any medication now, or remove one recorded by mistake (it asks first).
- **Readings.** Glucose meter readings, in mg/dL or mmol/L: the value, when it was taken (fasting, before a meal, after a meal, bedtime, other), the time (now, or a time you give), and a note. For a day, a week or a month it shows the count, average, lowest and highest, and how many were in the target range you set (70 to 180 mg/dL to start). A chart draws the readings over the period against the target range, out-of-range readings marked, and insulin doses with their units along the bottom. *Export CSV* saves every dose and reading in one file for a spreadsheet or a clinician.

  **Sensors.** *Import sensor CSV* reads the file Dexcom Clarity or LibreView exports (Clarity: Export; LibreView: Download glucose data). It takes the sensor readings, in mg/dL or mmol/L, and skips readings already here, so a newer export can be imported again; rows where the sensor wrote Low or High instead of a number are left out and counted. The list shows a sensor's readings as one line a day (count, average, lowest to highest, time in range), the chart as a line broken where the sensor had a gap, with meter readings as ringed dots. Nothing is fetched from a Dexcom or Abbott account.

Medication Manager records and adds up. It does not suggest doses, and it does not work out insulin correction doses.

Everything is kept in a SQLite database, `MedicationManager.sqlite` in the user's settings folder, with `meds`, `doses` and `readings` tables. Version 2 of the database added the cycle end; version 3 added amounts in hundredths, times of day, insulin and the readings table; version 4 the stock, the pen or bottle size and the warning days. An older database is brought up to version 3 when opened, in one transaction, and keeps its rows; a counted supply of whole doses becomes the same count in hundredths. Deleting a medication deletes its doses (it asks first, with the count).

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_MedicationManager
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. SQLite (`libsqlite3.so.0`) and the Tracker kit (`libtracker.so`, for the CSV save panel) are part of the base system. No other packages.

## Test

The arithmetic has its own checks, built with the host compiler:

```sh
Productivity-Office/medicationmanager/tests/run_tests.sh
```

It prints `PASS: dose math`, `PASS: tracker` and `PASS: tracker store`. The store test needs `sqlite3.h`: a host without the SQLite development package uses the one in the Kanso Buildroot sysroot (`KANSO_BR_OUT`, default `~/kanso-br`).

The tracker checks cover the calendar, schedules, times of day, half tablets, an antibiotic course, insulin units and volumes, glucose parsing in both units, the period statistics, the CSV text, stock counts and the running-low warning, the Dexcom and LibreView readers (US and day-first dates, mg/dL and mmol/L, Low and High rows, importing the same file twice), and the database round trip with the version 1, 2 and 3 upgrades. It prints `PASS: sensor import` as well.

Then start Medication Manager. With the starting values (5 mg vial, 2 mL water, 250 mcg, U-100 1 mL syringe) the answer reads "Draw 10 units (0.1 mL) for 250 mcg", and the drawn syringe is filled to 10.

## What does not work

- Seen on the R4.1 test VM on 2026-12-28: the window opens; the calculator, the Medications tab for pills and for insulin, the Schedule, the Log and the Readings tab (week and month, mg/dL and mmol/L, with the chart) show a database filled by a test program; a version 2 database from 1.0.1 opened, moved to the new name and kept its schedule. The insulin units window was opened by a test program, and typing 7.5 and Enter sent 7.5 units. Typing into the main window's fields, clicking its buttons and the CSV save panel have not been recorded by hand yet.
- No reminders or notifications: the schedule shows what is due, it does not alert. Kanso OS has no notification server yet.
- Readings are glucose only; other measurements (blood pressure, weight) are not kept.
- The sensor readers follow the column layout of Clarity and LibreView exports as documented; they have not been tried on a real export yet. The import was run on the VM through a test program on a generated week of 5-minute Dexcom data (1847 readings, a second import added none), not through the file panel. A 90-day file of 23,728 readings imports in under half a second.
- The running-low message shows inside the app only; with the app closed nothing warns.
- No icon of its own yet.
- No BMessage scripting suite yet.

## Notes

All arithmetic is in whole numbers: masses in nanograms, volumes in nanolitres (see `DoseMath.h`). Input limits: up to 1000 mg in a vial, up to 100 mL of water. Pills and insulin units are kept in hundredths, glucose in tenths of mg/dL (1 mmol/L is 18.0182 mg/dL). Settings, the window frame, the open tab, the glucose units and the target range are kept in `MedicationManager_settings` in the user's settings folder. Days follow the local calendar; doses and readings are stored as Unix times.
