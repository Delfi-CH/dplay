#ifndef DPLAY_WIN32_H_
#define DPLAY_WIN32_H_

#if TARGET == T_MINGW || TARGET == T_WIN32
char *strcasestr(const char *__haystack, const char *__needle);
#endif

#endif