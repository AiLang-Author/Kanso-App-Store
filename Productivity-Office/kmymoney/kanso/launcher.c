/* Deskbar launcher. BusyBox sh drops LD_LIBRARY_PATH, so the
 * executable and its plugins find libraries from their RUNPATH. Qt comes
 * from the shared packages qt6-base and qt6-svg.
 */
#include <stdlib.h>
#include <unistd.h>

int
main(int argc, char **argv)
{
	const char *bin = "/usr/lib/kanso/kmymoney/bin/kmymoney";
	char **args;
	int i;

	if (setenv("QT_PLUGIN_PATH",
			"/usr/lib/kanso/lib/qt6-base/plugins:"
			"/usr/lib/kanso/lib/qt6-svg/plugins", 1) != 0)
		return 127;
	if (setenv("QT_QPA_PLATFORM", "haiku", 1) != 0)
		return 127;

	args = calloc((size_t)argc + 1, sizeof(char *));
	if (args == NULL)
		return 127;
	args[0] = (char *)bin;
	for (i = 1; i < argc; i++)
		args[i] = argv[i];
	execv(bin, args);
	return 127;
}
