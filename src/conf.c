#include "dplay.h"

char *get_sys_conf_dir(void) {
    #ifdef DISABLE_SYS_CONF_DIR
        return NULL;
    #else

        #if TARGET == T_LINUX || TARGET == T_FREEBSD
            return "/etc/dplay";
        #else
            return NULL;
        #endif
    #endif
    return NULL;
}

char *get_sys_bin_dir(void) {
    #ifdef DISABLE_SYS_CONF_DIR
        return NULL;
    #else

        #if TARGET == T_LINUX || TARGET == T_FREEBSD
            return "/usr/bin";
        #else
            return NULL;
        #endif
    #endif
    return NULL;
}

char *get_sys_data_dir(void) {
    #ifdef DISABLE_SYS_CONF_DIR
        return NULL;
    #else

        #if TARGET == T_LINUX || TARGET == T_FREEBSD
            return "/var/dplay";
        #else
            return NULL;
        #endif
    #endif
    return NULL;
}

char *get_user_conf_dir(void) {
    #if TARGET == T_MINGW || TARGET == T_WIN32
        return get_appdata_path();
    #else
        char buf[512];
        char buf2[512];
        char *home = getenv("HOME");
        if (home == NULL) return NULL;
        snprintf(buf, 512, "%s/.config", home);
        if (dir_exists(buf)) { 
            snprintf(buf2, 512, "%s/.config/dplay", home);
            return strdup(buf2);
        }
        snprintf(buf, 512, "%s/.dplay", home);
        if (dir_exists(buf)) { 
            snprintf(buf2, 512, "%s/.dplay/conf", home);
            return strdup(buf2);
        } else {
            #ifdef _WIN32
                mkdir(buf);
            #else
                if(mkdir(buf, 0755) != 0) {
                    printf("Could not create directory %s!: %s\n", buf, strerror(errno));
                    exit(3);
                };
            #endif
            snprintf(buf2, 512, "%s/.dplay/conf", home);
            return strdup(buf2);
        }
    #endif
}

char *get_user_bin_dir(void) {
    #if TARGET == T_MINGW || TARGET == T_WIN32
        return get_appdata_path();
    #else
        char buf[512];
        char buf2[512];
        char *home = getenv("HOME");
        if (home == NULL) return NULL;
        snprintf(buf, 512, "%s/.local/bin", home);
        if (dir_exists(buf)) { 
            snprintf(buf2, 512, "%s/.local/bin", home);
            return strdup(buf2);
        }
        snprintf(buf, 512, "%s/.dplay", home);
        if (dir_exists(buf)) { 
            snprintf(buf2, 512, "%s/.dplay/bin", home);
            return strdup(buf2);
        } else {
            #ifdef _WIN32
                mkdir(buf);
            #else
                if(mkdir(buf, 0755) != 0) {
                    printf("Could not create directory %s!: %s\n", buf, strerror(errno));
                    exit(3);
                };
            #endif
            snprintf(buf2, 512, "%s/.dplay/bin", home);
            return strdup(buf2);
        }
    #endif
}

char *get_user_data_dir(void) {
    #if TARGET == T_MINGW || TARGET == T_WIN32
        return get_appdata_path();
    #else
        char buf[512];
        char buf2[512];
        char *home = getenv("HOME");
        if (home == NULL) return NULL;
        snprintf(buf, 512, "%s/.local/share", home);
        if (dir_exists(buf)) { 
            snprintf(buf2, 512, "%s/.local/share/dplay", home);
            return strdup(buf2);
        }
        snprintf(buf, 512, "%s/.dplay", home);
        if (dir_exists(buf)) { 
            snprintf(buf2, 512, "%s/.dplay/data", home);
            return strdup(buf2);
        } else {
            #ifdef _WIN32
                mkdir(buf);
            #else
                if(mkdir(buf, 0755) != 0) {
                    printf("Could not create directory %s!: %s\n", buf, strerror(errno));
                    exit(3);
                };
            #endif
            snprintf(buf2, 512, "%s/.dplay/data", home);
            return strdup(buf2);
        }
    #endif
}

struct dplay_conf *parse_conf(const char *conf_path) {
    FILE *f = fopen(conf_path, "r");
    if (f == NULL) {
        printf("Failed to open file %s: %s\n", conf_path, strerror(errno));
        exit(1);
    }
    struct dplay_conf *conf = calloc(1, sizeof(struct dplay_conf));
    assert(conf != NULL);
    conf->prefer_gtk = false;
    conf->prefer_raylib = false;
    conf->prefer_tty = false;
    conf->prefer_tui = false;
    char line[2048];
    while (fgets(line, sizeof(line), f) != NULL) {
        if (line[strlen(line)- 1] == '\n') line[strlen(line)- 1] = '\0';
        if (strncmp("playlist_search_dir=", line, 20) == 0) {
            char *content = strstr(line, "=") + 1;
            if (strncmp("DEFAULT", content, 7) == 0) {
                char *data_dir = get_user_data_dir();
                if (data_dir == NULL) data_dir = get_sys_data_dir();
                if (data_dir == NULL) {
                    printf("Error: no default data directory available\n");
                    exit(5);
                }
                conf->playlist_search_dir = data_dir;
            } else if (content[0] != '/') {
                char buf[512] = {0};
                if (strcmp(".", content) == 0) {
                    snprintf(buf, 512, "%s", dirname(strdup(conf_path)));
                } else {
                    snprintf(buf, 512, "%s/%s", dirname(strdup(conf_path)), strdup(content + 1));
                }
                conf->playlist_search_dir = strdup(buf);
            } else {
                conf->playlist_search_dir = strdup(content);
            }
        }
        if (strncmp("default_playlist=", line, 17) == 0) {
            char *content = strstr(line, "=") + 1;
            conf->default_playlist = strdup(content);
        }
        if (strncmp("lib_search_dir=", line, 15) == 0) {
            char *content = strstr(line, "=") + 1;
            if (strncmp("DEFAULT", content, 7) == 0) {
                char *bin_dir = get_user_bin_dir();
                if (bin_dir == NULL) bin_dir = get_sys_bin_dir();
                if (bin_dir == NULL) {
                    printf("Error: no default binary directory available\n");
                    exit(5);
                }
                conf->playlist_search_dir = bin_dir;
            } else {
                conf->lib_search_dir = strdup(content);
            }
        }
        if (strncmp("enable_default_playlist=", line, 24) == 0) {
            char *content = strstr(line, "=") + 1;
            conf->enable_default_playlist = strncmp("true", content, 4) == 0 ? true : false;
        }
        if (strncmp("prefered_mode=", line, 13) == 0) {
            char *content = strstr(line, "=") + 1;
            if (strncmp("tty", content , 3)) {
                conf->prefer_tty = true;
            } else if (strncmp("tui", content , 3)) {
                conf->prefer_tui = true;
            } else if (strncmp("raylib", content , 6)) {
                conf->prefer_raylib = true;
            } else if (strncmp("gtk", content , 3)) {
                conf->prefer_gtk = true;
            }
        }
    }
    fclose(f);
    return conf;
}

struct playlist_conf *parse_playlist(const char *playlist_name, struct dplay_conf *conf) {
    char buf[512] = {0};
    snprintf(buf, 512,"%s/%s.conf", conf->playlist_search_dir, playlist_name);
    FILE *f = fopen(buf, "r");
    if (f == NULL) {
        printf("Failed to open file %s: %s\n", buf, strerror(errno));
        exit(1);
    }
    struct playlist_conf *playlist = calloc(1, sizeof(struct playlist_conf));
    assert(playlist != NULL);
    char line[2048];
    while (fgets(line, sizeof(line), f) != NULL) {
        if (line[strlen(line)- 1] == '\n') line[strlen(line)- 1] = '\0';
        if (strncmp("audio_dir=", line, 10) == 0) {
            char *content = strstr(line, "=") + 1;
            if (content[0] != '/') {
                char buf[512] = {0};
                if (content[0] == '.') {
                    snprintf(buf, 512, "%s%s", conf->playlist_search_dir, strdup(content + 1));
                } else {
                    snprintf(buf, 512, "%s/%s", conf->playlist_search_dir, strdup(content));
                }
                playlist->audio_dir = strdup(buf);
            } else {
                playlist->audio_dir = strdup(content);
            }
        }
        if (strncmp("meta_dir=", line, 9) == 0) {
            char *content = strstr(line, "=") + 1;
            if (content[0] != '/') {
                char buf[512] = {0};
                if (content[0] == '.') {
                    snprintf(buf, 512, "%s%s", conf->playlist_search_dir, strdup(content + 1));
                } else {
                    snprintf(buf, 512, "%s/%s", conf->playlist_search_dir, strdup(content));
                }
                playlist->meta_dir = strdup(buf);
            } else {
                playlist->meta_dir = strdup(content);
            }

        }
        if (strncmp("name=", line, 5) == 0) {
            char *content = strstr(line, "=") + 1;
            playlist->name = strdup(content);
        }
        if (strncmp("song_count=", line, 11) == 0) {
            char *content = strstr(line, "=") + 1;
            playlist->song_count = strtoul(content, NULL, 10);
        }
        if (strncmp("author=", line, 7) == 0) {
            char *content = strstr(line, "=") + 1;
            playlist->author = strdup(content);
        }
    }
    fclose(f);
    return playlist;
}

struct song_conf *parse_song_conf(const char *conf_path) {
    FILE *f = fopen(conf_path, "r");
    if (f == NULL) {
        //printf("Failed to open file %s: %s\n", conf_path, strerror(errno));
        return NULL;
    }
    struct song_conf *song = calloc(1, sizeof(struct song_conf));
    song->exists = true;
    assert(song != NULL);
    char line[2048];
    while (fgets(line, sizeof(line), f) != NULL) { 
        if (line[strlen(line)- 1] == '\n') line[strlen(line)- 1] = '\0';
        if (strncmp("path=", line, 5) == 0) {
            char *content = strstr(line, "=") + 1;
            song->path = strdup(content);
        }
        if (strncmp("name=", line, 5) == 0) {
            char *content = strstr(line, "=") + 1;
            song->name = strdup(content);
        }
        if (strncmp("author=", line, 7) == 0) {
            char *content = strstr(line, "=") + 1;
            song->author = strdup(content);
        }
        if (strncmp("date=", line, 5) == 0) {
            char *content = strstr(line, "=") + 1;
            DH_DATE *date = calloc(1, sizeof(DH_DATE));
            assert(date != NULL);
            if (!dh_strtodate(date, strdup(content), "-", DDMMYY)) exit(1);
            song->date = date;
        }
        if (strncmp("genre=", line, 6) == 0) {
            char *content = strstr(line, "=") + 1;
            song->genre = strdup(content);
        }
    }
    fclose(f);
    return song;
}