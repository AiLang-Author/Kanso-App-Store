/*
 * Copyright 2026 Sean Collins, 2 Paws Machine and Engineering
 * MIT License, see LICENSE.
 */
#include "Settings.h"

#include <File.h>
#include <FindDirectory.h>
#include <Path.h>

static const char* kSettingsName = "PeptideDose_settings";
static const char* kDatabaseName = "PeptideDose.sqlite";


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
