#include "dplay.h"

char *get_sys_conf_dir(void) {
    #ifdef DISABLE_SYS_CONF_DIR
        return NULL;
    #else

        #if TARGET == T_LINUX
            return "/etc/dplay";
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

        #if TARGET == T_LINUX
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
            snprintf(buf2, 512, "%s/.dplay/data", home);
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

    return NULL;
}