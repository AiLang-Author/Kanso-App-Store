// Kanso's libbe does not export Haiku's _debuggerAssert.
// engine/src/Config/Config.h sets DEBUG, so Sum-It ASSERT calls it.
#include <stdio.h>

extern "C" int
_debuggerAssert(const char* file, int line, const char* expr)
{
	fprintf(stderr, "Atomo123: assert %s:%d: %s\n",
		file != NULL ? file : "?", line, expr != NULL ? expr : "?");
	return 0;
}
