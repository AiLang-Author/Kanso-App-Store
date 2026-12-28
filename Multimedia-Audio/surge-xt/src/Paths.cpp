// Where the engine looks for folders. It stands in for upstream's paths_linux.cpp, which
// would make a "Surge Synth Team" folder in the documents. On Kanso everything of the user
// that belongs to MediaWerks is in one folder.

#include "filesystem/import.h"
#include "sst/plugininfra/paths.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <pwd.h>
#include <stdexcept>
#include <unistd.h>

namespace sst::plugininfra::paths {

fs::path homePath()
{
	const char* home = getenv("HOME");
	if (home != nullptr && home[0] == '/')
		return home;
	char buffer[4096];
	passwd entry;
	passwd* found = nullptr;
	if (getpwuid_r(geteuid(), &entry, buffer, sizeof(buffer), &found) == 0
		&& found != nullptr && found->pw_dir != nullptr && found->pw_dir[0] == '/')
		return found->pw_dir;
	throw std::runtime_error("There is no home folder.");
}

fs::path createTemporaryDirectory(const std::string& prefix)
{
	const char* folder = getenv("TMPDIR");
	std::string name = folder != nullptr && folder[0] == '/' ? folder : "/tmp";
	name += "/" + prefix + "-XXXXXX";
	if (mkdtemp(name.data()) == nullptr)
		throw std::runtime_error("No temporary folder: " + std::string(strerror(errno)));
	return name;
}

fs::path sharedLibraryBinaryPath()
{
	Dl_info info;
	if (dladdr(reinterpret_cast<const void*>(&sharedLibraryBinaryPath), &info) == 0
		|| info.dli_fname == nullptr)
		throw std::runtime_error("The plug-in cannot find its own file.");
	return info.dli_fname;
}

// The sounds, wavetables and settings of the user.
fs::path bestDocumentsVendorFolderPathFor(const std::string&, const std::string&)
{
	return homePath() / "MediaWerks" / "Presets" / "Surge XT";
}

// The engine gets the folder with its own data from the plug-in, and asks here only for
// the place of its settings.
fs::path bestLibrarySharedVendorFolderPathFor(const std::string& vendor,
	const std::string& product, bool)
{
	return bestDocumentsVendorFolderPathFor(vendor, product);
}

}	// namespace sst::plugininfra::paths
