#define T_LINUX 1
#define T_MINGW 3
#define T_WIN32 2
#include "config.h"

#if TARGET == T_MINGW || TARGET == T_WIN32

#include <shlwapi.h>

char *strcasestr(const char *__haystack, const char *__needle) {
    return StrStrIA(__haystack, __needle);
}

#endif