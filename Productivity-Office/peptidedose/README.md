# Peptide Dose

A dose and mixing calculator, and a medication tracker with a schedule and a dose log. It works out how much to draw into a syringe for a dose from a vial of peptide powder mixed with bacteriostatic water. It can also work out how much water to mix so that each dose fills a chosen amount of the syringe.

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

The window has four tabs: Calculator, Medications, Schedule and Log.

- **Medications.** *Add from calculator* saves the vial, water, dose and syringe in the Calculator tab as a peptide. *Add other medication* adds a tablet, capsule or anything else, with its dose written out ("1 tablet, 50 mg") and a count of doses on hand. A peptide vial can be a blend: write each peptide and its mg in the vial, "CJC-1295 5, Ipamorelin 5", and every dose shows each peptide's share. Each medication has a schedule: every day, every few days, or chosen weekdays, 1 to 4 times a day, from a start day, and can be paused. A cycle can end: give the last day, or a number of days ("60") counted from the start; after it no doses are due, and the status shows the day of the cycle. Its status shows today's doses taken, what is left in the vial or supply, and the day to mix a new vial or restock. *Take dose now* records a dose; *New vial mixed now* starts a full vial.
- **Schedule.** A day, a week or a month: each day's doses, taken or due, and totals for the period: doses, units, mg (per peptide in a blend), vials needed, and the units for each kind of syringe added up.
- **Log.** Every dose taken, newest first. Take a dose of any medication now, or remove one recorded by mistake (it asks first).

Everything is kept in a SQLite database, `PeptideDose.sqlite` in the user's settings folder, with a `meds` table and a `doses` table. Version 2 of the database added the cycle end (`meds.end_day`); a version 1 database gains the column when opened. Deleting a medication deletes its doses (it asks first, with the count).

## Build

```sh
export KANSO_APP_STORE_DIR=/path/to/this/repository
cmake -S /path/to/Kanso-Operating-System -B build -DKANSO_BUILD_PORTS=ON
cmake --build build --target kanso_bin_PeptideDose
```

The kits come from the Kanso OS checkout; the compiler is the Kanso GCC 13.

## Dependencies

`kanso_base >= 2026.4`. SQLite (`libsqlite3.so.0`) is part of the base system. No other packages.

## Test

The arithmetic has its own checks, built with the host compiler:

```sh
Productivity-Office/peptidedose/tests/run_tests.sh
```

It prints `PASS: dose math`, `PASS: tracker` and `PASS: tracker store`. The store test needs `sqlite3.h`: a host without the SQLite development package uses the one in the Kanso Buildroot sysroot (`KANSO_BR_OUT`, default `~/kanso-br`).

Then start Peptide Dose. With the starting values (5 mg vial, 2 mL water, 250 mcg, U-100 1 mL syringe) the answer reads "Draw 10 units (0.1 mL) for 250 mcg", and the drawn syringe is filled to 10.

## What does not work

- Seen on the R4.1 test VM on 2026-12-28: the window opens, the answer, the mix ratio table and the syringe drawing appear, in the draw mode and the mcg-per-unit mode. The Medications, Schedule and Log tabs show a database filled by a test program. Typing into the fields, clicking the buttons and switching modes by hand have not been recorded yet.
- No reminders or notifications: the schedule shows what is due, it does not alert.
- No export of the log yet (the database can be read with any SQLite tool).
- No icon of its own yet.
- No BMessage scripting suite yet.

## Notes

All arithmetic is in whole numbers: masses in nanograms, volumes in nanolitres (see `DoseMath.h`). Input limits: up to 1000 mg in a vial, up to 100 mL of water. Settings, the window frame and the open tab are kept in `PeptideDose_settings` in the user's settings folder. Days follow the local calendar; doses are stored as Unix times.
