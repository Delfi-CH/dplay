#define T_LINUX 1
#define T_MINGW 3
#define T_WIN32 2
#include "config.h"

#if TARGET == T_MINGW || TARGET == T_WIN32

#include <shlwapi.h>
#include <windows.h>
#include <shlobj.h>

char *strcasestr(const char *__haystack, const char *__needle) {
    return StrStrIA(__haystack, __needle);
}

char *get_appdata_path(void)
{
    char *path = malloc(MAX_PATH);

    if (path == NULL) {
        return NULL;
    }

    if (SUCCEEDED(SHGetFolderPathA(
        NULL,
        CSIDL_LOCAL_APPDATA,
        NULL,
        0,
        path
    ))) {
        return path;
    }

    free(path);
    return NULL;
}

#endif