#include <stdio.h>
#define FLAG_IMPLEMENTATION
#include "../thirdparty/flag.h"

#include "dplay.h"

void usage(FILE *stream)
{
    fprintf(stream, "Usage: ./configure [OPTIONS] [--] [ARGS]\n");
    fprintf(stream, "OPTIONS:\n");
    flag_print_options(stream);
}


union {
    void *obj;
    int (*main_tty)(struct playlist_conf *, struct song_meta_list *);
    int (*main_rl_gui)(char *music_folder);
} sym;

#if TARGET == T_LINUX

#include <dlfcn.h>

int main(int argc, char **argv) {
    bool path_set = false;
    char *music_folder = NULL;
    enum ui_mode set_mode = UNSET;

    char *conf_dir = get_user_conf_dir();
    if (conf_dir == NULL) {
        conf_dir = get_sys_conf_dir();
        if (conf_dir == NULL) {
            printf("Error: could not determine configuration directory!\n");
            exit(3);
        }
    }
    if (!dir_exists(conf_dir)) {
        #ifdef _WIN32
            mkdir(conf_dir);
        #else
            if(mkdir(conf_dir, 0755) != 0) {
                printf("Could not create directory %s!: %s\n", conf_dir, strerror(errno));
                exit(3);
            };
        #endif
    }
    char *data_dir = get_user_data_dir();
    if (data_dir == NULL) {
        data_dir = get_sys_data_dir();
        if (data_dir == NULL) {
            printf("Error: could not determine data directory!\n");
            exit(3);
        }
    }
    if (!dir_exists(data_dir)) {
        #ifdef _WIN32
            mkdir(data_dir);
        #else
            if(mkdir(data_dir, 0755) != 0) {
                printf("Could not create directory %s!: %s\n", data_dir, strerror(errno));
                exit(3);
            };
        #endif
    }
    
    bool *help = flag_bool("-help", false, "Print this message and exit.");
    bool *raylib = flag_bool("-raylib", false, "Start raylib interface");
    bool *gtk = flag_bool("-gtk", false, "Start gtk interface");
    bool *tty = flag_bool("-tty", false, "Start tty interface");
    bool *tui = flag_bool("-tui", false, "Start tui interface");
    char *conf_path = malloc(sizeof(char) * 8192);
    snprintf(conf_path, 8192, "%s/dplay.conf", get_user_conf_dir());
    flag_str_var(&conf_path, "-config", conf_path, "Use this configuration file");
    char **custom_dir = flag_str("-dir", NULL, "Use this path for playing music files");

    if (!flag_parse(argc, argv))
    {
        usage(stderr);
        flag_print_error(stderr);
        exit(1);
    }

    if (*help)
    {
        usage(stdout);
        exit(0);
    }

    struct dplay_conf *conf = parse_conf(conf_path);
    if (conf == NULL) {
        fprintf(stderr, "Failed to parse config file: '%s'\n", conf_path);
        exit(1);
    }

    if (*raylib) {
        set_mode = RAYLIB;
    }
    if (*gtk) {
        set_mode = GTK;
    }
    if (*tui) {
        set_mode = TUI;
    }
    if (*tty) {
        set_mode = TTY;
    }

    if (set_mode == UNSET) {
        if (conf->prefer_raylib) {
            set_mode = RAYLIB;
        }
        if (conf->prefer_gtk) {
            set_mode = GTK;
        }
        // why is this set to true???
        if (conf->prefer_tui) {
            // dirty hack
            set_mode = TTY;
        }
        if (conf->prefer_tty) {
            set_mode = TTY;
        }
        if (set_mode == UNSET) {
            // fall back to raylib if no mode set
            set_mode = RAYLIB;
        }
    }

    if (*custom_dir != NULL) {
        path_set = true;
        music_folder = *custom_dir;
    }

    struct playlist_conf *playlist = NULL;
    if (!path_set) {
        if (conf->enable_default_playlist) {
            playlist = parse_playlist(conf->default_playlist, conf);
        }
        if (playlist != NULL) {
            music_folder = playlist->audio_dir;
        }
    }

    switch (set_mode) {
        case UNSET: {
            fprintf(stderr, "Error: could not set a mode!\n");
            exit(6);
        }
        case TTY: {
            #ifdef BUILD_TTY
                printf("Using config file: %s\n", conf_path);
                void *ttyso = dlopen("./dplay-tty.so", RTLD_NOW);
                if (ttyso == NULL) {
                    fprintf(stderr, "Error: failed to open 'dplay-tty.so': %s", dlerror());
                    exit(2);
                }
                sym.obj = dlsym(ttyso, "main_nogui");
                if (sym.obj == NULL) {
                    fprintf(stderr, "Error: failed to find main_nogui in 'dplay-tty.so': %s", dlerror());
                    exit(2);
                }
                while (music_folder == NULL) {
                    char *ipath = readline("Path to your playlist folder> ");
                    struct stat st;
                    stat(ipath, &st);
                    if (S_ISDIR(st.st_mode)) {
                        music_folder = ipath;
                        break;
                    }
                    free(ipath);
                }            
                if (conf->enable_default_playlist) {
                    printf("Playing songs default playlist \"%s\"\n", playlist->name);
                } else {
                    printf("Playing songs from %s\n", music_folder);
                }
                struct filellist *audio_fp = get_directory_list(music_folder);
                assert(audio_fp != NULL);
                if (audio_fp->count != playlist->song_count) {
                    printf("Song count not equal to amount of file in directory %s! Expected %d, got %d\n", music_folder, playlist->song_count, audio_fp->count);
                    exit(1);
                }
                struct filellist *meta_fp = NULL;
                if (playlist != NULL) {
                    meta_fp = get_directory_list(playlist->meta_dir);
                    assert(meta_fp != NULL);
                }
                struct song_meta_list *song_list = malloc(sizeof(struct song_meta_list));
                assert(song_list != NULL);
                song_list->paths = audio_fp->paths;
                song_list->count = audio_fp->count;
                song_list->data = calloc(song_list->count, sizeof(struct song_conf *));
                if (meta_fp != NULL) {
                    for (unsigned int i = 0; i < song_list->count; i++) {
                        char buf[2048];
                        char *sname_no_ext = strndup(basename(song_list->paths[i]), strlen(basename(song_list->paths[i]))-strlen(strrchr(basename(song_list->paths[i]), '.')));
                        snprintf(buf, 2048, "%s/%s.conf",playlist->meta_dir, sname_no_ext);
                        struct song_conf *sc = parse_song_conf(buf); 
                        if (sc == NULL) {
                            sc = malloc(sizeof(struct song_conf));
                            assert(sc != 0);
                            sc->exists = false;
                        }
                        song_list->data[i] = sc;
                    }
                }
                srand(time(NULL));
                shuffle(song_list->paths,song_list->data, song_list->count);
                while (true) {
                    int rc = sym.main_tty(playlist, song_list);
                    if (rc != -1) {
                        return rc;
                    } else {
                        shuffle(song_list->paths, song_list->data, song_list->count);
                        continue;
                    }
                }
                return 0;
            #else
                printf("This program was built without tty support!\n");
                exit(2);
            #endif
            break;
        }
        case TUI: {
            #ifdef BUILD_TUI
                /*
                void *tuiso = dlopen("./dplay-tui.so", RTLD_NOW);
                assert(tuiso != NULL);
                */
                printf("TODO: implement tui support\n");
                exit(69);
            #else
                printf("This program was built without tui support!\n");
                exit(2);
            #endif
            break;
        }
        case GTK: {
            #ifdef BUILD_GTK
                /*
                void *gtkso = dlopen("./dplay-gtk.so", RTLD_NOW);
                assert(gtkso != NULL);
                */
                printf("TODO: implement gtk support\n");
                exit(69);
            #else
                printf("This program was built without gtk support!\n");
                exit(2);
            #endif
            break;
        }
        case RAYLIB: {
            #ifdef BUILD_RAYLIB
            void *raylibso = dlopen("./dplay-raylib.so", RTLD_NOW);
            if (raylibso == NULL) {
                fprintf(stderr, "Error: failed to open 'dplay-raylib.so': %s", dlerror());
                exit(2);
            }
            sym.obj = dlsym(raylibso, "main_gui");
            if (sym.obj == NULL) {
                fprintf(stderr, "Error: failed to find main_gui in 'dplay-tty.so': %s", dlerror());
                exit(2);
            }
            return sym.main_rl_gui(music_folder);
            #else
                printf("This program was built without raylib support!\n");
                exit(2);
            #endif
            break;
        }
    }
}
/*
int main(int argc, char **argv) {
    bool path_set = false;
    char *music_folder = NULL;
#if defined(BUILD_GUI) && !defined(BUILD_NOGUI)
    bool nogui = false;
#elif !defined(BUILD_GUI) && defined(BUILD_NOGUI)
    bool nogui = true;
#else
    bool nogui = false;
#endif

    char *conf_file_path = NULL;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp("-h", argv[i]) == 0 || strcmp("--help", argv[i]) == 0) {
            usage(argv);
            exit(1);
        }
        #if defined(BUILD_GUI) && defined(BUILD_NOGUI)
            else if (strcmp("-n", argv[i]) == 0 || strcmp("--nogui", argv[i]) == 0) {
                nogui = true;
            }
        #endif
        else if (strcmp("-c", argv[i]) == 0 || strcmp("--config", argv[i]) == 0) {
            if (argc < i + 1) {
                printf("Error, missing argument for config file.");
                exit(1);
            }
            conf_file_path = strdup(argv[i+1]);
            i++;
        } else {
            if (path_set) break;
            music_folder = strdup(argv[i]);
            path_set = true;
        }
    }

    if (conf_file_path == NULL) {
        conf_file_path = calloc(1024, sizeof(char));
        sprintf(conf_file_path, "%s/dplay.conf", conf_dir);   
    }

    struct dplay_conf *conf = parse_conf(conf_file_path);
    struct playlist_conf *playlist = NULL;
    if (conf == NULL) {
        printf("Error, failed to parse conf file '%s'!\n", conf_file_path);
        exit(4);
    }

    if (conf->enable_default_playlist) {
        playlist = parse_playlist(conf->default_playlist, conf);
    }

    #ifdef BUILD_NOGUI
        if (nogui == false && conf->prefer_nogui) {
            nogui = true;
        }
    #endif

    if (!nogui) {
        #ifdef BUILD_GUI
            return main_gui(music_folder);
        #else
            printf("This program was built without graphical support!\n");
            exit(2);
        #endif
    } else {
        #ifdef BUILD_NOGUI
            printf("Using config file: %s\n", conf_file_path);
            if (playlist != NULL) {
                music_folder = playlist->audio_dir;
            }
            while (music_folder == NULL) {
                char *ipath = readline("Path to your playlist folder> ");
                struct stat st;
                stat(ipath, &st);
                if (S_ISDIR(st.st_mode)) {
                    music_folder = ipath;
                    break;
                }
                free(ipath);
            }            
            if (conf->enable_default_playlist) {
                printf("Playing songs default playlist \"%s\"\n", playlist->name);
            } else {
                printf("Playing songs from %s\n", music_folder);
            }
            struct filellist *audio_fp = get_directory_list(music_folder);
            assert(audio_fp != NULL);
            if (audio_fp->count != playlist->song_count) {
                printf("Song count not equal to amount of file in directory %s! Expected %d, got %d\n", music_folder, playlist->song_count, audio_fp->count);
                exit(1);
            }
            struct filellist *meta_fp = NULL;
            if (playlist != NULL) {
                meta_fp = get_directory_list(playlist->meta_dir);
                assert(meta_fp != NULL);
            }
            struct song_meta_list *song_list = malloc(sizeof(struct song_meta_list));
            assert(song_list != NULL);
            song_list->paths = audio_fp->paths;
            song_list->count = audio_fp->count;
            song_list->data = calloc(song_list->count, sizeof(struct song_conf *));
            if (meta_fp != NULL) {
                for (unsigned int i = 0; i < song_list->count; i++) {
                    char buf[2048];
                    char *sname_no_ext = strndup(basename(song_list->paths[i]), strlen(basename(song_list->paths[i]))-strlen(strrchr(basename(song_list->paths[i]), '.')));
                    snprintf(buf, 2048, "%s/%s.conf",playlist->meta_dir, sname_no_ext);
                    struct song_conf *sc = parse_song_conf(buf); 
                    if (sc == NULL) {
                        sc = malloc(sizeof(struct song_conf));
                        assert(sc != 0);
                        sc->exists = false;
                    }
                    song_list->data[i] = sc;
                }
            }
            srand(time(NULL));
            shuffle(song_list->paths,song_list->data, song_list->count);
            while (true) {
                int rc = main_nogui(playlist, song_list);
                if (rc != -1) {
                    return rc;
                } else {
                    shuffle(song_list->paths, song_list->data, song_list->count);
                    continue;
                }
            }
            return 0;
        #else
            printf("This program was only built with graphical support!\n");
            exit(2);
        #endif
    }
}
*/

#else 

int main() {
    printf("Win32 Builds not currently not supported\n");
    return 1;
}

#endif