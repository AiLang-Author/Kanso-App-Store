/*
 * /usr/bin/LibreOffice for the libreoffice package.
 *
 * Qt comes from the qt6-base library package, which this package requires.
 * Everything else LibreOffice links is under program/ and extra/. This
 * launcher points Qt at qt6-base's plug-ins, preloads the BGLView stub that
 * the haiku plug-in needs, selects the haiku platform plug-in and
 * LibreOffice's Qt 6 VCL plug-in, and runs soffice.bin with the caller's
 * arguments.
 *
 * soffice.bin asks to be started again by exiting with 81 (it does this once,
 * after it sets up a new user profile) or with 79 (after a crash, without the
 * documents). Upstream's oosplash does that; without it the first start ends
 * with no window.
 *
 * Kanso sets no locale variables, and without one LibreOffice makes every page
 * A4. The launcher passes the region from the Locale preferences, for the
 * paper size only.
 *
 * Build: c++ -O2 -o LibreOffice launcher.cpp -lbe, with the Kanso headers
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <FormattingConventions.h>
#include <Locale.h>

#define PKG "/usr/lib/kanso/libreoffice"
#define QT "/usr/lib/kanso/lib/qt6-base"

enum { kRestartWithoutFiles = 79, kRestart = 81, kMaxRestarts = 5 };

static volatile sig_atomic_t sChild = 0;
static volatile sig_atomic_t sStop = 0;

static void
forward(int sig)
{
	sStop = 1;
	if (sChild > 0)
		kill((pid_t)sChild, sig);
}

static int
run(char** argv)
{
	int status;
	sigset_t block, old;
	pid_t pid;

	// No signal may land between fork() and sChild.
	sigemptyset(&block);
	sigaddset(&block, SIGTERM);
	sigaddset(&block, SIGINT);
	sigaddset(&block, SIGHUP);
	sigprocmask(SIG_BLOCK, &block, &old);
	pid = fork();
	if (pid == 0) {
		signal(SIGTERM, SIG_DFL);
		signal(SIGINT, SIG_DFL);
		signal(SIGHUP, SIG_DFL);
		sigprocmask(SIG_SETMASK, &old, NULL);
		execv(PKG "/program/soffice.bin", argv);
		fprintf(stderr, "LibreOffice: cannot start " PKG
			"/program/soffice.bin: %s\n", strerror(errno));
		_exit(127);
	}
	sChild = pid;
	sigprocmask(SIG_SETMASK, &old, NULL);
	if (pid < 0) {
		fprintf(stderr, "LibreOffice: cannot fork: %s\n", strerror(errno));
		return 127;
	}
	while (waitpid(pid, &status, 0) < 0) {
		if (errno != EINTR)
			return 127;
	}
	sChild = 0;
	return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

static void
set_paper_region()
{
	const char* const names[] = {"LC_ALL", "LC_PAPER", "LANG"};
	for (const char* name : names) {
		const char* value = getenv(name);
		if (value != NULL && *value != '\0')
			return;
	}
	BFormattingConventions conventions;
	if (BLocale::Default()->GetFormattingConventions(&conventions) != B_OK)
		return;
	const char* country = conventions.CountryCode();
	if (country == NULL || strlen(country) != 2)
		return;
	// LibreOffice reads only the country from this name.
	char value[16];
	snprintf(value, sizeof(value), "en_%s.UTF-8", country);
	setenv("LC_PAPER", value, 1);
}


int
main(int argc, char** argv)
{
	set_paper_region();
	setenv("LD_PRELOAD", PKG "/extra/libbglstub.so", 1);
	setenv("QT_PLUGIN_PATH", QT "/plugins", 1);
	setenv("QT_QPA_PLATFORM", "haiku", 1);
	setenv("SAL_USE_VCLPLUGIN", "qt6", 1);
	setenv("SAL_ENABLE_FILE_LOCKING", "1", 0);
	(void)argc;
	int code, i;
	struct sigaction action;
	// LibreOffice finds its install folder (fundamentalrc, unorc) from
	// argv[0], searching PATH for a bare name. "LibreOffice" would find
	// this launcher in /usr/bin and UNO would not bootstrap.
	argv[0] = (char*)PKG "/program/soffice.bin";
	memset(&action, 0, sizeof(action));
	action.sa_handler = forward;
	sigaction(SIGTERM, &action, NULL);
	sigaction(SIGINT, &action, NULL);
	sigaction(SIGHUP, &action, NULL);
	for (i = 0; i <= kMaxRestarts; i++) {
		code = run(argv);
		if (sStop || (code != kRestart && code != kRestartWithoutFiles))
			break;
		if (code == kRestartWithoutFiles)
			argv[1] = NULL;
	}
	return code;
}
