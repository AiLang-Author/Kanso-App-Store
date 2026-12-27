#include "Options.h"
#include "Paths.h"

#include <mutex>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static std::mutex sLock;

Options::Options()
	:
	undoSteps(100),
	recentSessions(10),
	backup(true),
	scanPlugins(true),
	clickAccent(true),
	clickOnlyRecording(false),
	hearArmed(false),
	bufferSize(256),
	projects(paths().projects),
	samples(paths().samples),
	plugins(paths_user_plugins())
{
}

static std::string
options_file()
{
	return paths().settings + "/options";
}

static void
tidy(Options* chosen)
{
	Options fresh;
	if (chosen->undoSteps < 1)
		chosen->undoSteps = 1;
	if (chosen->undoSteps > 200)
		chosen->undoSteps = 200;
	if (chosen->recentSessions < 1)
		chosen->recentSessions = 1;
	if (chosen->recentSessions > 50)
		chosen->recentSessions = 50;
	int size = 64;
	while (size < chosen->bufferSize && size < 4096)
		size *= 2;
	chosen->bufferSize = size;
	if (chosen->projects.empty())
		chosen->projects = fresh.projects;
	if (chosen->samples.empty())
		chosen->samples = fresh.samples;
	if (chosen->plugins.empty())
		chosen->plugins = fresh.plugins;
}

// One "name value" on a line. Folders that are the default are not written,
// so they follow the home folder.
static Options
read_options()
{
	Options found;
	FILE* file = fopen(options_file().c_str(), "r");
	if (file == NULL)
		return found;
	char line[8192];
	while (fgets(line, sizeof(line), file) != NULL) {
		line[strcspn(line, "\n")] = '\0';
		char* value = strchr(line, ' ');
		if (value == NULL)
			continue;
		*value++ = '\0';
		int number = atoi(value);
		if (strcmp(line, "undo") == 0)
			found.undoSteps = number;
		else if (strcmp(line, "recent") == 0)
			found.recentSessions = number;
		else if (strcmp(line, "backup") == 0)
			found.backup = number != 0;
		else if (strcmp(line, "scan") == 0)
			found.scanPlugins = number != 0;
		else if (strcmp(line, "accent") == 0)
			found.clickAccent = number != 0;
		else if (strcmp(line, "click-recording") == 0)
			found.clickOnlyRecording = number != 0;
		else if (strcmp(line, "monitor-armed") == 0)
			found.hearArmed = number != 0;
		else if (strcmp(line, "buffer") == 0)
			found.bufferSize = number;
		else if (strcmp(line, "audio-output") == 0)
			found.audioOutput = value;
		else if (strcmp(line, "audio-input") == 0)
			found.audioInput = value;
		else if (strcmp(line, "projects") == 0)
			found.projects = value;
		else if (strcmp(line, "samples") == 0)
			found.samples = value;
		else if (strcmp(line, "plugins") == 0)
			found.plugins = value;
	}
	fclose(file);
	tidy(&found);
	return found;
}

static Options&
current()
{
	static Options chosen = read_options();
	return chosen;
}

Options
options()
{
	std::lock_guard<std::mutex> guard(sLock);
	return current();
}

bool
options_set(const Options& chosen)
{
	std::lock_guard<std::mutex> guard(sLock);
	Options& now = current();
	now = chosen;
	tidy(&now);
	Options fresh;
	std::string path = options_file();
	std::string next = path + ".new";
	FILE* file = fopen(next.c_str(), "w");
	if (file == NULL) {
		fprintf(stderr, "ui: options not saved %s\n", strerror(errno));
		return false;
	}
	fprintf(file, "undo %d\nrecent %d\nbackup %d\nscan %d\naccent %d\n"
		"click-recording %d\nmonitor-armed %d\nbuffer %d\n", now.undoSteps,
		now.recentSessions, now.backup, now.scanPlugins, now.clickAccent,
		now.clickOnlyRecording, now.hearArmed, now.bufferSize);
	if (!now.audioOutput.empty())
		fprintf(file, "audio-output %s\n", now.audioOutput.c_str());
	if (!now.audioInput.empty())
		fprintf(file, "audio-input %s\n", now.audioInput.c_str());
	if (now.projects != fresh.projects)
		fprintf(file, "projects %s\n", now.projects.c_str());
	if (now.samples != fresh.samples)
		fprintf(file, "samples %s\n", now.samples.c_str());
	if (now.plugins != fresh.plugins)
		fprintf(file, "plugins %s\n", now.plugins.c_str());
	bool ok = ferror(file) == 0;
	if (fclose(file) != 0)
		ok = false;
	if (ok && rename(next.c_str(), path.c_str()) != 0)
		ok = false;
	if (!ok) {
		fprintf(stderr, "ui: options not saved %s\n", strerror(errno));
		unlink(next.c_str());
	}
	return ok;
}
