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

    printf("conf_dir = %s\n", conf_dir);
    printf("data_dir = %s\n", data_dir);
    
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
        else {
            if (path_set) break;
            music_folder = strdup(argv[i]);
            path_set = true;
        }
    }

    if (!nogui) {
        #ifdef BUILD_GUI
            return main_gui(music_folder);
        #else
            printf("This program was built without graphical support!\n");
            exit(2);
        #endif
    } else {
        #ifdef BUILD_NOGUI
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
            FilePathList fp =  LoadDirectoryFiles(music_folder);
            srand(time(NULL));
            shuffle(fp.paths, fp.count);
            while (true) {
                int rc = main_nogui(fp, music_folder);
                if (rc != -1) {
                    return rc;
                } else {
                    shuffle(fp.paths, fp.count);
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