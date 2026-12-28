/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "Settings.h"

#include <File.h>
#include <FindDirectory.h>
#include <Path.h>

#include <cstdio>
#include <sys/stat.h>

static const char* kSettingsName = "MedicationManager_settings";
static const char* kDatabaseName = "MedicationManager.sqlite";
// The names before the app was renamed from Peptide Dose. MoveOldFiles
// renames them once.
static const char* kOldSettingsName = "PeptideDose_settings";
static const char* kOldDatabaseName = "PeptideDose.sqlite";


static status_t
SettingsPath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path, true);
	if (status != B_OK)
		return status;
	return path.Append(kSettingsName);
}


void
LoadSettings(BMessage& settings)
{
	settings.MakeEmpty();
	BPath path;
	if (SettingsPath(path) != B_OK)
		return;
	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return;
	if (settings.Unflatten(&file) != B_OK)
		settings.MakeEmpty();
}


status_t
SaveSettings(const BMessage& settings)
{
	BPath path;
	status_t status = SettingsPath(path);
	if (status != B_OK)
		return status;
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status = file.InitCheck();
	if (status != B_OK)
		return status;
	return settings.Flatten(&file);
}


status_t
DatabasePath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path, true);
	if (status != B_OK)
		return status;
	return path.Append(kDatabaseName);
}


// Renames one file of the settings folder when the new name is free.
static void
MoveOne(const BPath& folder, const char* oldName, const char* newName)
{
	BPath from(folder);
	BPath to(folder);
	if (from.Append(oldName) != B_OK || to.Append(newName) != B_OK)
		return;
	struct stat info;
	if (stat(to.Path(), &info) == 0 || stat(from.Path(), &info) != 0)
		return;
	rename(from.Path(), to.Path());
}


void
MoveOldFiles()
{
	BPath folder;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &folder, true) != B_OK)
		return;
	MoveOne(folder, kOldSettingsName, kSettingsName);
	MoveOne(folder, kOldDatabaseName, kDatabaseName);
}
