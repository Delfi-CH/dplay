#define FLAG_IMPLEMENTATION
#include "../thirdparty/flag.h"

#include "dplay.h"

void usage(char **argv, FILE *stream)
{
    fprintf(stream, "Usage: %s [OPTIONS] [--] [ARGS]\n", argv[0]);
    fprintf(stream, "OPTIONS:\n");
    flag_print_options(stream);
}

union {
    void *obj;
    int (*main_tty)(struct playlist_conf *, struct song_meta_list *);
    int (*main_rl_gui)(char *music_folder);
    int (*main_gtk)(int argc, char **argv);
    int (*main_tui)(char *music_folder, struct playlist_conf *playlist);
    long long int (*win32func)(void); 
} sym;

#if TARGET == T_LINUX  || TARGET == T_FREEBSD

#include <dlfcn.h>

#elif TARGET == T_MINGW || TARGET == T_WIN32

#include <libloaderapi.h>

#endif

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
    bool *edit_conf = flag_bool("-edit-config", false, "Open configuration file in a text editor");
    char **custom_dir = flag_str("-dir", NULL, "Use this path for playing music files");

    if (!flag_parse(argc, argv))
    {
        usage(argv, stderr);
        flag_print_error(stderr);
        exit(1);
    }

    if (*help)
    {
        usage(argv, stdout);
        exit(0);
    }

    if (*edit_conf) {
        char *prefered_editor = getenv("EDITOR");
        if (prefered_editor == NULL) {
            fprintf(stderr, "Could not open editor: $EDITOR is not set!\n");
            exit(10);
        }
        char *args[] = {prefered_editor, conf_path, NULL };
        execvp(prefered_editor, args);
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
        if (conf->prefer_tui) {
            set_mode = TUI;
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

    char shared_name[8192] = {0};

    switch (set_mode) {
        case UNSET: {
            fprintf(stderr, "Error: could not set a mode!\n");
            exit(6);
        }
        case TTY: {
            #ifdef BUILD_TTY
                snprintf(shared_name, 8192, "%s/dplay-tty.so", conf->lib_search_dir);
                printf("Using config file: %s\n", conf_path);
                #if TARGET == T_LINUX || TARGET == T_FREEBSD
                    void *ttyso = dlopen(shared_name, RTLD_NOW);
                    if (ttyso == NULL) {
                        fprintf(stderr, "Error: failed to open '%s': %s\n", shared_name, dlerror());
                        exit(2);
                    }
                    sym.obj = dlsym(ttyso, "main_nogui");
                    if (sym.obj == NULL) {
                        fprintf(stderr, "Error: failed to find main_nogui in '%s': %s\n", shared_name, dlerror());
                        exit(2);
                    }
                #elif TARGET == T_MINGW || TARGET == T_WIN32 
                    snprintf(shared_name, 8192, "%s/dplay-tty.dll", conf->lib_search_dir);
                    void *ttydll = LoadLibraryA(shared_name);
                    if (ttydll == NULL) {
                        fprintf(stderr, "Error: failed to open '%s'\n", shared_name);
                        exit(2);
                    }
                    sym.win32func = GetProcAddress(ttydll, "main_nogui");
                    if (sym.obj == NULL) {
                        fprintf(stderr, "Error: failed to find main_nogui in '%s'\n", shared_name);
                        exit(2);
                    }
                #else 
                    fprintf(stderr, "This platform has no support for modules!\n");
                    exit(42);
                #endif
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
                        #if TARGET == T_LINUX  || TARGET == T_FREEBSD
                            char *sname_no_ext = strndup(basename(song_list->paths[i]), strlen(basename(song_list->paths[i]))-strlen(strrchr(basename(song_list->paths[i]), '.')));
                        #else 
                            char *sname_no_ext = calloc(2048, sizeof(char));
                            assert(sname_no_ext != NULL);
                            size_t len = strlen(basename(song_list->paths[i]))-strlen(strrchr(basename(song_list->paths[i]), '.'));
                            strncpy(sname_no_ext, basename(song_list->paths[i]), len);
                        #endif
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
                        #if TARGET == T_LINUX || TARGET == T_FREEBSD
                            dlclose(ttyso);
                        #elif TARGET == T_MINGW || TARGET == T_WIN32 
                            FreeLibrary(ttydll);
                        #else 
                            fprintf(stderr, "This platform has no support for modules!\n");
                            exit(42);
                        #endif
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
                #if TARGET == T_LINUX || TARGET == T_FREEBSD
                    snprintf(shared_name, 8192, "%s/dplay-tui.so", conf->lib_search_dir);
                    void *tuiso = dlopen(shared_name, RTLD_NOW);
                    if (tuiso == NULL) {
                        fprintf(stderr, "Error: failed to open '%s': %s\n", shared_name, dlerror());
                        exit(2);
                    }
                    sym.obj = dlsym(tuiso, "main_nogui_tui");
                    if (sym.obj == NULL) {
                        fprintf(stderr, "Error: failed to find main_nogui_tui in '%s': %s\n",shared_name, dlerror());
                        exit(2);
                    }
                #elif TARGET == T_MINGW || TARGET == T_WIN32 
                    snprintf(shared_name, 8192, "%s/dplay-tui.dll", conf->lib_search_dir);
                    void *tuidll = LoadLibraryA(shared_name);
                    if (tuidll == NULL) {
                        fprintf(stderr, "Error: failed to open '%s'\n", shared_name);
                        exit(2);
                    }
                    sym.win32func = GetProcAddress(tuidll, "main_nogui_tui");
                    if (sym.obj == NULL) {
                        fprintf(stderr, "Error: failed to find main_nogui_tui in '%s'\n", shared_name);
                        exit(2);
                    }
                #else 
                    fprintf(stderr, "This platform has no support for modules!\n");
                    exit(42);
                #endif
                int rc = sym.main_tui(music_folder, playlist);
                #if TARGET == T_LINUX || TARGET == T_FREEBSD
                    dlclose(tuiso);
                #elif TARGET == T_MINGW || TARGET == T_WIN32 
                    FreeLibrary(tuidll);
                #else 
                    fprintf(stderr, "This platform has no support for modules!\n");
                    exit(42);
                #endif
                return rc;
            #else
                printf("This program was built without tui support!\n");
                exit(2);
            #endif
            break;
        }
        case GTK: {
            #ifdef BUILD_GTK
                #if TARGET == T_LINUX || TARGET == T_FREEBSD
                snprintf(shared_name, 8192, "%s/dplay-gtk.so", conf->lib_search_dir);
                void *gtkso = dlopen(shared_name, RTLD_NOW);
                if (gtkso == NULL) {
                    fprintf(stderr, "Error: failed to open '%s': %s\n",shared_name, dlerror());
                    exit(2);
                }
                sym.obj = dlsym(gtkso, "main_gtk");
                if (sym.obj == NULL) {
                    fprintf(stderr, "Error: failed to find main_gtk in '%s': %s\n",shared_name, dlerror());
                    exit(2);
                }
            #elif TARGET == T_MINGW || TARGET == T_WIN32 
                snprintf(shared_name, 8192, "%s/dplay-gtk.dll", conf->lib_search_dir);
                void *rlmoddll = LoadLibraryA(shared_name);
                if (rlmoddll == NULL) {
                    fprintf(stderr, "Error: failed to open '%s'\n", shared_name);
                    exit(2);
                }
                sym.win32func = GetProcAddress(rlmoddll, "main_gtk");
                if (sym.obj == NULL) {
                    fprintf(stderr, "Error: failed to find main_nogui in '%s'\n", shared_name);
                    exit(2);
                }
            #else 
                fprintf(stderr, "This platform has no support for modules!\n");
                exit(42);
            #endif
            char **args = malloc(sizeof(char *) *1);
            assert(args != NULL);
            args[0] = "./dplay-gtk.so";
            //args[1] = music_folder;
            int rc = sym.main_gtk(1, args);
            #if TARGET == T_LINUX || TARGET == T_FREEBSD
                dlclose(gtkso);
            #elif TARGET == T_MINGW || TARGET == T_WIN32 
                FreeLibrary(rlmoddll);
            #else 
                fprintf(stderr, "This platform has no support for modules!\n");
                exit(42);
            #endif
            return rc;
            #else
                printf("This program was built without gtk support!\n");
                exit(2);
            #endif
            break;
        }
        case RAYLIB: {
            #ifdef BUILD_RAYLIB
            #if TARGET == T_LINUX || TARGET == T_FREEBSD
                snprintf(shared_name, 8192, "%s/dplay-raylib.so", conf->lib_search_dir);
                void *raylibso = dlopen(shared_name, RTLD_NOW);
                if (raylibso == NULL) {
                    fprintf(stderr, "Error: failed to open '%s': %s\n",shared_name, dlerror());
                    exit(2);
                }
                sym.obj = dlsym(raylibso, "main_gui");
                if (sym.obj == NULL) {
                    fprintf(stderr, "Error: failed to find main_gui in '%s': %s\n",shared_name, dlerror());
                    exit(2);
                }
            #elif TARGET == T_MINGW || TARGET == T_WIN32 
                snprintf(shared_name, 8192, "%s/dplay-raylib.dll", conf->lib_search_dir);
                void *rlmoddll = LoadLibraryA(shared_name);
                if (rlmoddll == NULL) {
                    fprintf(stderr, "Error: failed to open '%s'\n", shared_name);
                    exit(2);
                }
                sym.win32func = GetProcAddress(rlmoddll, "main_gui");
                if (sym.obj == NULL) {
                    fprintf(stderr, "Error: failed to find main_nogui in '%s'\n", shared_name);
                    exit(2);
                }
            #else 
                fprintf(stderr, "This platform has no support for modules!\n");
                exit(42);
            #endif
            int rc = sym.main_rl_gui(music_folder);
            #if TARGET == T_LINUX || TARGET == T_FREEBSD
                dlclose(raylibso);
            #elif TARGET == T_MINGW || TARGET == T_WIN32 
                FreeLibrary(rlmoddll);
            #else 
                fprintf(stderr, "This platform has no support for modules!\n");
                exit(42);
            #endif
            return rc;
            #else
                printf("This program was built without raylib support!\n");
                exit(2);
            #endif
            break;
        }
    }
}