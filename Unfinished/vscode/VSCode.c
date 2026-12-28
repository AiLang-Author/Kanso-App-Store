/*
 * The desktop program for VS Code: runs vscode.sh from its own folder.
 *
 * Build: gcc -O2 -Wall -o VSCode VSCode.c
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int
main(int argc, char** argv)
{
	char path[PATH_MAX];
	ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
	if (length < 0) {
		fprintf(stderr, "VSCode: cannot find myself: %s\n", strerror(errno));
		return 1;
	}
	path[length] = '\0';
	char* slash = strrchr(path, '/');
	if (slash == NULL
		|| (size_t)(slash - path) + sizeof("/vscode.sh") > sizeof(path)) {
		fprintf(stderr, "VSCode: bad path\n");
		return 1;
	}
	strcpy(slash, "/vscode.sh");
	(void)argc;
	argv[0] = path;
	execv(path, argv);
	fprintf(stderr, "VSCode: cannot start %s: %s\n", path, strerror(errno));
	return 127;
}
