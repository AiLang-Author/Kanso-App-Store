#include "Paths.h"

#include <FindDirectory.h>

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

static std::string
known_folder(directory_which which, const char* fallback)
{
	char path[PATH_MAX];
	if (find_directory(which, -1, false, path, sizeof(path)) == B_OK
		&& path[0] == '/')
		return path;
	return fallback;
}

// The prefix is the parent of the folder the program is in.
static std::string
program_prefix()
{
	char path[PATH_MAX];
	ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
	if (length <= 0)
		return "/usr";
	path[length] = '\0';
	for (int i = 0; i < 2; i++) {
		char* slash = strrchr(path, '/');
		if (slash == NULL || slash == path)
			return "/usr";
		*slash = '\0';
	}
	return path;
}

static bool
is_folder(const std::string& path)
{
	struct stat st;
	return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

// The projects folder. One from before the rename moves to the new name.
// If it cannot, it stays in use, so no project drops out of sight.
static std::string
own_projects(const std::string& own)
{
	std::string now = own + "/Projects";
	std::string old = own + "/Songs";
	if (!is_folder(now) && is_folder(old)
		&& rename(old.c_str(), now.c_str()) != 0) {
		fprintf(stderr, "paths: cannot rename %s\n", old.c_str());
		return old;
	}
	return now;
}

static Paths
make_paths()
{
	Paths p;
	const char* env = getenv("HOME");
	std::string home = known_folder(B_USER_DIRECTORY,
		env != NULL && env[0] == '/' ? env : "/tmp");
	std::string own = home + "/MediaWerks";
	p.projects = own_projects(own);
	p.files = own + "/Files";
	p.samples = own + "/Samples";
	p.stems = own + "/Stems";
	p.midi = own + "/MIDI";
	p.vst = own + "/VST";

	p.settings = known_folder(B_USER_SETTINGS_DIRECTORY,
		(home + "/.config").c_str()) + "/MediaWerks";
	p.data = p.settings + "/data";
	p.cache = known_folder(B_USER_CACHE_DIRECTORY,
		(home + "/.cache").c_str()) + "/MediaWerks";
	p.temp = p.cache + "/temp";

	std::string prefix = program_prefix();
	p.engineLib = prefix + "/lib/ardour9";
	p.engineShare = prefix + "/share/ardour9";
	p.engineEtc = prefix + "/etc/ardour9";
	p.engineLocale = prefix + "/share/locale";
	p.lv2Core = prefix + "/lib/lv2";
	p.preview = prefix + "/bin/ardour-preview";
	return p;
}

const Paths&
paths()
{
	static const Paths all = make_paths();
	return all;
}

static bool
make_folder(const std::string& path)
{
	for (size_t at = path.find('/', 1); ; at = path.find('/', at + 1)) {
		std::string part = path.substr(0, at);
		if (mkdir(part.c_str(), 0755) != 0 && errno != EEXIST) {
			// A parent we may not write to is fine when it is there.
			struct stat st;
			if (stat(part.c_str(), &st) != 0) {
				fprintf(stderr, "paths: cannot create %s\n", part.c_str());
				return false;
			}
		}
		if (at == std::string::npos)
			return true;
	}
}

void
paths_create()
{
	const Paths& p = paths();
	const std::string* all[] = { &p.projects, &p.files, &p.samples, &p.stems,
		&p.midi, &p.vst, &p.settings, &p.data, &p.cache, &p.temp };
	for (const std::string* path : all)
		make_folder(*path);
	// The plug-in folders from before VST. rmdir leaves one with files in it.
	std::string own = p.vst.substr(0, p.vst.rfind('/'));
	rmdir((own + "/Effects").c_str());
	rmdir((own + "/Instruments").c_str());
}

std::string
paths_user_plugins()
{
	const std::string& vst = paths().vst;
	std::string all = vst;
	std::string own = vst.substr(0, vst.rfind('/'));
	const char* old[] = { "/Effects", "/Instruments" };
	for (const char* leaf : old) {
		if (is_folder(own + leaf))
			all += ":" + own + leaf;
	}
	return all;
}

std::string
paths_system_plugins(const char* format)
{
	return known_folder(B_SYSTEM_ADDONS_DIRECTORY, "/usr/lib/kanso/add-ons")
		+ "/media/" + format;
}

bool
paths_noexec(const std::string& folder)
{
	struct statvfs st;
	return statvfs(folder.c_str(), &st) == 0 && (st.f_flag & ST_NOEXEC) != 0;
}

static std::string
last_session_file()
{
	return paths().settings + "/last-session";
}

static bool
read_line(FILE* file, std::string* out)
{
	char line[PATH_MAX];
	if (fgets(line, sizeof(line), file) == NULL)
		return false;
	line[strcspn(line, "\n")] = '\0';
	*out = line;
	return !out->empty();
}

bool
paths_last_session(std::string* folder, std::string* name)
{
	FILE* file = fopen(last_session_file().c_str(), "r");
	if (file == NULL)
		return false;
	bool ok = read_line(file, folder) && read_line(file, name);
	fclose(file);
	// Written before Songs was renamed to Projects.
	const std::string& now = paths().projects;
	std::string old = now.substr(0, now.rfind('/')) + "/Songs/";
	if (ok && folder->compare(0, old.size(), old) == 0 && !is_folder(*folder))
		*folder = now + "/" + folder->substr(old.size());
	return ok;
}

void
paths_remember_session(const std::string& folder, const std::string& name)
{
	static std::string held;
	std::string text = folder + "\n" + name + "\n";
	if (text == held)
		return;
	std::string target = last_session_file();
	std::string fresh = target + ".new";
	FILE* file = fopen(fresh.c_str(), "w");
	if (file == NULL)
		return;
	bool ok = fputs(text.c_str(), file) >= 0;
	ok = fclose(file) == 0 && ok;
	if (ok && rename(fresh.c_str(), target.c_str()) == 0)
		held = text;
	else
		unlink(fresh.c_str());
}
