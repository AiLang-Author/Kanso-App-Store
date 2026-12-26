#ifndef MEDIAWERKS_PATHS_H
#define MEDIAWERKS_PATHS_H

#include <string>

// Every folder MediaWerks uses. Nothing else in the code names a folder.
//
// The person's own work is in <home>/MediaWerks:
//   Projects     one folder per project, its recordings and mixdowns inside
//   Files        any other audio to use in a project
//   Samples      loops and one-shots
//   Stems        exported stems, one folder per project
//   MIDI         MIDI files
//   VST          plug-ins of any format
// Projects was named Songs, and VST was Effects and Instruments. An old
// Songs folder is renamed. Old plug-in folders are still searched.
// Kanso mounts home folders noexec, so a plug-in there loads only where
// running code from the home folder is allowed. Plug-ins from packages are
// in <system add-ons>/media and always load.
//
// The engine's own files are found relative to the program, so the whole
// prefix can be installed anywhere.
struct Paths {
	std::string		projects;
	std::string		files;
	std::string		samples;
	std::string		stems;
	std::string		midi;
	std::string		vst;

	std::string		settings;
	std::string		cache;
	std::string		data;
	std::string		temp;

	std::string		engineLib;
	std::string		engineShare;
	std::string		engineEtc;
	std::string		engineLocale;
	std::string		lv2Core;
	std::string		preview;
};

const Paths&	paths();

// Makes the folders above. Existing folders are left alone.
void			paths_create();

// Colon-separated: VST, and the older Effects and Instruments when they exist.
std::string		paths_user_plugins();
// Colon-separated: folders packages install one format in, such as "VST3".
std::string		paths_system_plugins(const char* format);
// True when programs in this folder may not run.
bool			paths_noexec(const std::string& folder);

// The session open at last quit. False when there was none.
bool			paths_last_session(std::string* folder, std::string* name);
void			paths_remember_session(const std::string& folder,
					const std::string& name);

#endif
