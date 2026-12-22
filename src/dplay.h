#ifndef DPLAY_H_
#define DPLAY_H_

#define TEXT_MAXLEN 4096
#define T_LINUX 1
#define T_MINGW 3
#define T_WIN32 2
#define T_FREEBSD 4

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
#include <errno.h>
#include <dirent.h>

// bs header to fix win32 namespace bs
#include "win32.h"

// date.h
#include "../thirdparty/date.h"

// Miniaudio
#include "../thirdparty/miniaudio.h"

#ifdef BUILD_MAGIC

// libmagic
#include <magic.h>

#endif

#ifdef BUILD_RAYLIB

// Raylib
#include "../thirdparty/raylib-6.2_linux_amd64/include/raylib.h"

// Tiny File Dialogs
#include "../thirdparty/tinyfiledialogs/tinyfiledialogs.h"

#endif

#ifdef BUILD_TUI

#include "../thirdparty/termbox2.h"

#if TARGET == T_LINUX
#include <sys/ioctl.h>
#endif

#endif

#if defined(BUILD_TTY) || defined(BUILD_TUI)

// Readline
#include <readline/readline.h>
#include <readline/history.h>

#endif

#ifdef BUILD_DBUS

// systemdeeznuts (sdbus)
#include <systemd/sd-bus.h>

#define MPRIS_PATH   "/org/mpris/MediaPlayer2"
#define MPRIS_ROOT   "org.mpris.MediaPlayer2"
#define MPRIS_PLAYER "org.mpris.MediaPlayer2.Player"
#define MPRIS_PLAYER_NAME "org.mpris.MediaPlayer2.dplay"

#define DBUS_OFFSET(f) offsetof(struct dbus_player, f)
#define DBUS_CHANGE SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE

struct dbus_data {
    sd_bus *bus;
    sd_bus_slot *s_root;
    sd_bus_slot *s_player;
};

#else 

struct dbus_data {
    void *bus;
    void *s_root;
    void *s_player;
};

#endif

// Posix Thread library
#include <pthread.h>

struct song_data {
    char *song_path;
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

struct dplay_conf {
    char *playlist_search_dir;
    char *default_playlist;
    bool enable_default_playlist;
    bool prefer_tty;
    bool prefer_tui;
    bool prefer_gtk;
    bool prefer_raylib;
    char *lib_search_dir;
};

struct playlist_conf {
    char *audio_dir;
    char *meta_dir;
    char *name;
    unsigned int song_count;
    char *author;
};

struct song_conf {
    // if true, this is an actual file
    bool exists;
    char *path;
    char *name;
    char *author;
    char *date_str;
    DH_DATE *date;
    char *genre;
};

struct song_meta_list {
    struct song_conf **data;
    char **paths;
    unsigned int count;
};

struct filellist {
    char **paths;
    unsigned int count;  
};

struct dbus_player {
    int can_quit;
    int can_raise;
    int has_track_list;
    int track_id;
    const char *identity;
    const char *playback_status;
    double rate;
    double min_rate;
    double max_rate;
    double volume;
    int64_t position; // in ms
    int can_go_next;
    int can_go_previous;
    int can_play;
    int can_pause;
    int can_seek;
    int can_control;
    const char *title;
    const char *artist;
    int64_t length_us;
    pthread_mutex_t lock;
};

enum ui_mode {
    UNSET = 0,
    TTY,
    TUI,
    GTK,
    RAYLIB
};

void sleep_ms(long ms);
void shuffle(char **array1, struct song_conf **array2, size_t n);
void shuffle_generic(char **array, size_t n);
char *sectomin(double seconds);
void *playsong(void *args);
void audio_shutdown(void);
int main_nogui(struct playlist_conf *playlist, struct song_meta_list *list);
int main_gui(char *music_folder);
bool file_exists(const char *file);
bool dir_exists(const char *dir);
char *get_sys_conf_dir(void);
char *get_user_conf_dir(void);
char *get_sys_data_dir(void);
char *get_user_data_dir(void);
struct dplay_conf *parse_conf(const char *conf_path);
struct playlist_conf *parse_playlist(const char *playlist_name, struct dplay_conf *conf);
struct song_conf *parse_song_conf(const char *conf_path);
bool file_is_audio_file(const char *filename);
struct filellist *get_directory_list(const char *directory);
void free_directory_list(struct filellist *list);
struct dbus_data *dbus_init();
void dbus_deinit(struct dbus_data *busdata);
#ifdef BUILD_DBUS
void dbus_emit_status(sd_bus *bus);
void dbus_emit_metadata(sd_bus *bus);
void dbus_emit_seeked(sd_bus *bus);
#endif

#ifdef LIBC_HAS_NOT_STRCASESTR
char *strcasestr(const char *h, const char *n);
#endif

#endif