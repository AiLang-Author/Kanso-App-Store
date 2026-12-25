/*
 * /usr/bin/KMyMoney for the shared Qt runtime.
 *
 * KMyMoney does not use Qt private symbols. Qt and the BGLView stub
 * come from the library packages. The program's own plug-ins stay
 * under its lib/plugins directory. Headers are the system ones.
 *
 * Build: gcc -O2 -o KMyMoney kmymoney.c
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int
main(int argc, char** argv)
{
	setenv("LD_PRELOAD",
		"/usr/lib/kanso/lib/bglstub/lib/libbglstub.so", 1);
	setenv("QT_PLUGIN_PATH",
		"/usr/lib/kanso/lib/qt6-base/plugins:"
		"/usr/lib/kanso/kmymoney/lib/plugins", 1);
	setenv("QT_QPA_PLATFORM", "haiku", 1);
	argv[0] = (char*)"kmymoney";
	(void)argc;
	execv("/usr/lib/kanso/kmymoney/bin/kmymoney", argv);
	fprintf(stderr, "KMyMoney: cannot start: %s\n", strerror(errno));
	return 127;
}
