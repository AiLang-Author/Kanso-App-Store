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
// Peptide Dose's files. Peptide Dose is still its own app, so CopyOldFiles
// copies them once and leaves them for it.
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


// Copies one file of the settings folder when the new name is free. A
// copy cut short is removed, so the next start tries again.
static void
CopyOne(const BPath& folder, const char* oldName, const char* newName)
{
	BPath from(folder);
	BPath to(folder);
	if (from.Append(oldName) != B_OK || to.Append(newName) != B_OK)
		return;
	struct stat info;
	if (stat(to.Path(), &info) == 0 || stat(from.Path(), &info) != 0)
		return;
	BFile source(from.Path(), B_READ_ONLY);
	BFile target(to.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_FAIL_IF_EXISTS);
	if (source.InitCheck() != B_OK || target.InitCheck() != B_OK)
		return;
	char buffer[16384];
	bool copied = true;
	for (;;) {
		const ssize_t got = source.Read(buffer, sizeof(buffer));
		if (got == 0)
			break;
		if (got < 0 || target.Write(buffer, got) != got) {
			copied = false;
			break;
		}
	}
	target.Unset();
	if (!copied)
		remove(to.Path());
}


void
CopyOldFiles()
{
	BPath folder;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &folder, true) != B_OK)
		return;
	CopyOne(folder, kOldSettingsName, kSettingsName);
	CopyOne(folder, kOldDatabaseName, kDatabaseName);
}
