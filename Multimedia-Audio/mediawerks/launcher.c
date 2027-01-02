/*
 * /usr/bin/MediaWerks, the program behind the menu entry. The real one is in
 * its own folder with the engine. This is a program and not a script because
 * the icon is kept inside it, and a script has no room for one.
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define PROGRAM "/usr/lib/kanso/mediawerks/bin/MediaWerks"

int
main(int argc, char** argv)
{
	(void)argc;
	execv(PROGRAM, argv);
	fprintf(stderr, "MediaWerks: cannot start %s: %s\n", PROGRAM,
		strerror(errno));
	return 127;
}
