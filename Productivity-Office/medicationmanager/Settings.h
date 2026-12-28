/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 *
 * The window frame and the last values entered, kept as a flattened
 * BMessage in the user's settings folder.
 */
#ifndef PEPTIDE_DOSE_SETTINGS_H
#define PEPTIDE_DOSE_SETTINGS_H

#include <Message.h>

// Fills settings from the file. An absent or unreadable file leaves it
// empty, and the window starts from its defaults.
void LoadSettings(BMessage& settings);

status_t SaveSettings(const BMessage& settings);

class BPath;

// Moves the settings and database of Peptide Dose, the app's old name, to
// their new names, once. Call before LoadSettings.
void MoveOldFiles();

// The medication tracker's SQLite database, beside the settings file.
status_t DatabasePath(BPath& path);

#endif	// PEPTIDE_DOSE_SETTINGS_H
