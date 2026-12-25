#pragma once
#define ALK_VERSION_MAJOR 8
#define ALK_VERSION_MINOR 2
#define ALK_VERSION_RELEASE 1
#define ALK_VERSION_STRING "8.2.1"
#define ALK_VERSION_CHECK(a, b, c) (((a) << 16) | ((b) << 8) | (c))
#define ALK_VERSION ALK_VERSION_CHECK(ALK_VERSION_MAJOR, ALK_VERSION_MINOR, ALK_VERSION_RELEASE)
inline const char* alkVersionString() { return ALK_VERSION_STRING; }
