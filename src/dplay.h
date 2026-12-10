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
        bool prefer_nogui;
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

    void sleep_ms(long ms);
    void shuffle(char **array1, struct song_conf **array2, size_t n);
    void shuffle_generic(char **array, size_t n);
    void usage(char **argv);
    char *sectomin(double seconds);
    void *playsong(void *args);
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

    #endif