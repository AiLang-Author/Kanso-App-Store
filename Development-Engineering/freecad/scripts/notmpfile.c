/* Build-time only. In a bwrap sandbox linkat() cannot name an O_TMPFILE
   file, and PySide's generator then gets a temporary file with no name.
   Say that O_TMPFILE is not supported, and Qt makes an ordinary file. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#define WRAP(name) \
int name(const char* path, int flags, ...) { \
	static int (*real)(const char*, int, ...); mode_t mode = 0; va_list a; \
	if ((flags & O_TMPFILE) == O_TMPFILE) { errno = EOPNOTSUPP; return -1; } \
	if (flags & O_CREAT) { va_start(a, flags); mode = va_arg(a, mode_t); va_end(a); } \
	if (!real) real = dlsym(RTLD_NEXT, #name); \
	return real(path, flags, mode); }
WRAP(open)
WRAP(open64)
