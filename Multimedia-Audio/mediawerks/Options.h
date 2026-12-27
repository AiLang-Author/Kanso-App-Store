#ifndef ARDOUR_UI_OPTIONS_H
#define ARDOUR_UI_OPTIONS_H

#include <string>

// What the person chose in Options. It belongs to the person, not to a song:
// it is kept in the settings folder, and undo does not touch it.
struct Options {
	int			undoSteps;
	int			recentSessions;
	bool		backup;
	bool		scanPlugins;
	bool		clickAccent;
	bool		clickOnlyRecording;
	bool		hearArmed;
	int			bufferSize;
	// Cards as "hw:ID,0". Empty is the output Kanso uses, and no input.
	std::string	audioOutput;
	std::string	audioInput;
	std::string	projects;
	std::string	samples;
	std::string	plugins;

	Options();
};

// For the window threads. The file is read at the first call.
Options		options();
// Out of range numbers are clamped and empty folders get the default back.
// False when the file could not be written; the choice still holds.
bool		options_set(const Options& chosen);

#endif
