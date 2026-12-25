/* Deskbar launcher. Sets the Qt plug-in path, then execs Telegram.
 * The libraries are found from the binary's RUNPATH. BusyBox sh drops
 * LD_LIBRARY_PATH, so this stays a small program.
 *
 * The first run writes use-qt-rhi false. The Haiku platform presents the
 * OpenGL painter and does not present Qt RHI, which leaves a black window.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int
exists(const char *path)
{
	struct stat st;

	return stat(path, &st) == 0;
}

static int
join2(char *dst, size_t n, const char *a, const char *b)
{
	size_t la = strlen(a);
	size_t lb = strlen(b);

	if (la + lb + 1 > n)
		return -1;
	memcpy(dst, a, la);
	memcpy(dst + la, b, lb + 1);
	return 0;
}

static void
mkdir_p(char *path)
{
	char *p;

	for (p = path + 1; *p; p++) {
		if (*p != '/')
			continue;
		*p = 0;
		if (mkdir(path, 0755) != 0 && errno != EEXIST)
			return;
		*p = '/';
	}
	if (mkdir(path, 0755) != 0 && errno != EEXIST)
		return;
}

static void
ensure_qrhi_off(void)
{
	const char *home = getenv("HOME");
	const char *xdg;
	char base[4096];
	char path[4096];
	FILE *f;
	int old;

	if (home == NULL || home[0] == 0)
		return;

	if (join2(base, sizeof base, home, "/.TelegramDesktop") != 0)
		return;
	if (join2(path, sizeof path, base, "/tdata/settings0") != 0)
		return;
	old = exists(path);
	if (!old) {
		if (join2(path, sizeof path, base, "/tdata/settings1") != 0)
			return;
		old = exists(path);
	}
	if (!old) {
		if (join2(path, sizeof path, base, "/tdata/settingss") != 0)
			return;
		old = exists(path);
	}
	if (!old) {
		xdg = getenv("XDG_DATA_HOME");
		if (xdg != NULL && xdg[0] != 0) {
			if (join2(base, sizeof base, xdg, "/TelegramDesktop") != 0)
				return;
		} else if (join2(base, sizeof base, home,
				"/.local/share/TelegramDesktop") != 0) {
			return;
		}
	}

	if (join2(path, sizeof path, base, "/tdata/experimental_options.json") != 0)
		return;
	if (exists(path))
		return;

	if (join2(path, sizeof path, base, "/tdata") != 0)
		return;
	mkdir_p(path);
	if (join2(path, sizeof path, base, "/tdata/experimental_options.json") != 0)
		return;
	f = fopen(path, "w");
	if (f == NULL)
		return;
	fputs("{\n    \"use-qt-rhi\": false\n}\n", f);
	fclose(f);
}

int
main(int argc, char **argv)
{
	const char *bin = "/usr/lib/kanso/telegram/Telegram";
	char **args;
	int i;

	/* BGLView is only defined in libbglstub, and that file has no SONAME. */
	if (setenv("LD_PRELOAD",
		"/usr/lib/kanso/lib/bglstub/lib/libbglstub.so", 1) != 0)
		return 127;
	if (setenv("QT_PLUGIN_PATH",
		"/usr/lib/kanso/lib/qt6-base/plugins:"
		"/usr/lib/kanso/lib/qt6-svg/plugins:"
		"/usr/lib/kanso/lib/qt6-imageformats/plugins", 1) != 0)
		return 127;
	if (setenv("QT_QPA_PLATFORM", "haiku", 1) != 0)
		return 127;

	ensure_qrhi_off();

	args = calloc((size_t)argc + 1, sizeof(char *));
	if (args == NULL)
		return 127;
	args[0] = (char *)bin;
	for (i = 1; i < argc; i++)
		args[i] = argv[i];
	execv(bin, args);
	perror("Telegram");
	return 127;
}
