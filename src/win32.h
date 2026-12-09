#ifndef DPLAY_WIN32_H_
#define DPLAY_WIN32_H_

#if TARGET == T_MINGW || TARGET == T_WIN32
char *strcasestr(const char *__haystack, const char *__needle);
char *get_appdata_path(void);
#endif

#endif