#ifndef DPLAY_H_
#define DPLAY_H_

#define TEXT_MAXLEN 4096
#define T_LINUX 1
#define T_MINGW 3
#define T_WIN32 2

// config
#include "config.h"

// libc
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <time.h>
#include <unistd.h>
#include <libgen.h>
#include <limits.h>
#include <sys/stat.h>

// bs header to fix win32 namespace bs
#include "win32.h"

// Miniaudio
#include "../thirdparty/miniaudio.h"

#ifdef BUILD_GUI

// Raylib
#include "../thirdparty/raylib-6.2_linux_amd64/include/raylib.h"

// Tiny File Dialogs
#include "../thirdparty/tinyfiledialogs/tinyfiledialogs.h"

#endif

#ifdef BUILD_NOGUI

// Readline
#include <readline/readline.h>
#include <readline/history.h>

#endif

// Posix Thread library
#include <pthread.h>

struct song_data {
    char *song_name;
    double duration;
    double played;
    bool ready;
    bool shoud_play;
    bool paused;
    bool loop;
    bool stop;
    pthread_mutex_t lock;
};

void sleep_ms(long ms);
void shuffle(char **array, size_t n);
void usage(char **argv);
char *sectomin(double seconds);
void *playsong(void *args);
int main_nogui(FilePathList fp, char *music_folder);
int main_gui(char *music_folder);

#endif