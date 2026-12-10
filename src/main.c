#include "dplay.h"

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