/* Deskbar launcher. Points Qt and the BGLView preload at the library
 * packages, then execs soffice.bin. BusyBox sh drops LD_LIBRARY_PATH,
 * so this stays a small program.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int
main(int argc, char **argv)
{
	const char *bin = "/usr/lib/kanso/libreoffice/program/soffice.bin";
	char **args;
	int i;

	if (setenv("LD_PRELOAD",
		"/usr/lib/kanso/lib/bglstub/lib/libbglstub.so", 1) != 0)
		return 127;
	if (setenv("QT_PLUGIN_PATH",
		"/usr/lib/kanso/lib/qt6-base/plugins", 1) != 0)
		return 127;
	if (setenv("QT_QPA_PLATFORM", "haiku", 1) != 0)
		return 127;
	if (setenv("SAL_USE_VCLPLUGIN", "qt6", 1) != 0)
		return 127;
	if (setenv("SAL_ENABLE_FILE_LOCKING", "1", 1) != 0)
		return 127;

	args = calloc((size_t)argc + 1, sizeof(char *));
	if (args == NULL)
		return 127;
	args[0] = (char *)bin;
	for (i = 1; i < argc; i++)
		args[i] = argv[i];
	execv(bin, args);
	perror("LibreOffice");
	return 127;
}
