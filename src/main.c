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
                char *ipath = readline("Enter the path to your playlist folder > ");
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