/*
 * /usr/bin/VSCode, the program behind the menu entry: runs vscode.sh.
 *
 * Build: gcc -O2 -Wall -o VSCode VSCode.c
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define SCRIPT "/usr/lib/kanso/vs-code/vscode.sh"

int
main(int argc, char** argv)
{
	(void)argc;
	argv[0] = SCRIPT;
	execv(SCRIPT, argv);
	fprintf(stderr, "VSCode: cannot start %s: %s\n", SCRIPT, strerror(errno));
	return 127;
}
