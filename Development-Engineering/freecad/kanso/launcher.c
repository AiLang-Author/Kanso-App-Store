/*
 * /usr/bin/FreeCAD and /usr/bin/FreeCADCmd for the freecad package.
 *
 * Qt comes from the qt6-base and qt6-svg library packages, which this
 * package requires. The launcher points Qt at their plug-ins, asks Kanso's
 * window plug-in for OpenGL, which it leaves off for other programs, and
 * runs the program of the same name from the package.
 *
 * Python takes the encoding of file names from the locale, and Kanso sets no
 * locale variables. Without LC_CTYPE a file name with an accent fails.
 *
 * Build: gcc -O2 -o FreeCAD launcher.c
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PKG "/usr/lib/kanso/freecad"
#define LIB "/usr/lib/kanso/lib"

static int
is_set(const char* name)
{
	const char* value = getenv(name);
	return value != NULL && *value != '\0';
}

int
main(int argc, char** argv)
{
	const char* name = argc > 0 ? strrchr(argv[0], '/') : NULL;
	const char* program = PKG "/bin/FreeCAD";

	name = name != NULL ? name + 1 : argc > 0 ? argv[0] : "";
	if (strcmp(name, "FreeCADCmd") == 0)
		program = PKG "/bin/FreeCADCmd";

	setenv("QT_PLUGIN_PATH", LIB "/qt6-base/plugins:" LIB "/qt6-svg/plugins", 1);
	setenv("QT_QPA_PLATFORM", "haiku", 1);
	setenv("KANSO_QT_OPENGL", "1", 1);
	if (!is_set("LC_ALL") && !is_set("LC_CTYPE") && !is_set("LANG"))
		setenv("LC_CTYPE", "C.UTF-8", 1);

	execv(program, argv);
	fprintf(stderr, "%s: cannot start %s: %s\n", name, program, strerror(errno));
	return 127;
}
