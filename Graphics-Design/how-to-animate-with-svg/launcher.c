/*
 * /usr/bin/HowToAnimateSVG: show the how-to's folder, and the guide in the
 * text editor. A program and not a script: the menu opens a script as text.
 */
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

#define FOLDER "/usr/share/kanso/how-to-animate-with-svg"

extern char **environ;

static int
start(const char *program, const char *argument, int wait)
{
	pid_t pid;
	char *args[] = {(char *)program, (char *)argument, NULL};
	int error = posix_spawn(&pid, program, NULL, NULL, args, environ);
	if (error != 0) {
		fprintf(stderr, "HowToAnimateSVG: %s: %s\n", program,
			strerror(error));
		return 1;
	}
	if (wait)
		waitpid(pid, NULL, 0);
	return 0;
}

int
main(void)
{
	int failed = start("/usr/bin/open", FOLDER, 1);
	return failed | start("/usr/bin/StyledEdit", FOLDER "/HOWTO.md", 0);
}
