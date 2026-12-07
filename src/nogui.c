#include "dplay.h"

int main_nogui(FilePathList fp, char *music_folder) {
    #ifdef BUILD_NOGUI
        bool loop = true;
        if (fp.count <= 0) {
            printf("Error: Directory empty!\n");
            return 1;
        }

        printf("Playing songs from %s\n", music_folder);
        do {
            for (unsigned int i = 0; i < fp.count; i++) {
                char *songnname = basename(fp.paths[i]);
                pthread_t thread;
                struct song_data sd = {0};
                sd.song_name = fp.paths[i];
                sd.duration = 0.0f;
                sd.played = 0.0f;
                sd.ready = false;
                sd.paused = false;
                sd.loop = false;
                sd.shoud_play = false;
                sd.stop = false;
                pthread_mutex_init(&sd.lock, NULL);
                int rc = pthread_create(&thread, NULL, playsong, &sd);
                assert(!rc);
                
                while (true) {
                    pthread_mutex_lock(&sd.lock);
                    bool ready = sd.ready;
                    pthread_mutex_unlock(&sd.lock);
                    if (ready) break;
                    sleep_ms(5);
                }
                printf("Now playing: %s, Duration (%s)\n", songnname, sectomin(sd.duration));

                while (true) {
                    pthread_mutex_lock(&sd.lock);
                        if (!sd.shoud_play) {
                            pthread_mutex_unlock(&sd.lock);
                            break;
                        }
                    pthread_mutex_unlock(&sd.lock);
                    char prompt[TEXT_MAXLEN];
                    snprintf(prompt, TEXT_MAXLEN -1, "%s (Song %d/%d) | > ", songnname, i + 1, fp.count);
                    char *input = readline(prompt);
                    add_history(input);

                    //parse input
                    if (strcmp("h", input) == 0 || strcmp("help", input) == 0) {
                        printf("available commands:\n");
                        printf("h/help:         print this message\n");
                        printf("e/exit:         exit the program\n");
                        printf("r/reset:        reset the program and reshuffle the songs\n");
                        printf("i/info:         print song info\n");
                        printf("p/pause:        pause current song\n");
                        printf("c/continiue:    unpause current song\n");
                        printf("n/next:         skip current song\n");
                        printf("l/loop:         loop current song (default false)\n");
                        printf("ll/looplist:    loop the playlist (default true)\n");
                    } else if (strcmp("e", input) == 0 || strcmp("exit", input) == 0) {
                        return 0;
                    } else if (strcmp("i", input) == 0 || strcmp("info", input) == 0) {
                        pthread_mutex_lock(&sd.lock);
                            printf("Now playing: %s, Duration: (%s/%s), looping: %s, Path: '%s'\n", songnname, sectomin(sd.played), sectomin(sd.duration), sd.loop ? "yes": "no" ,sd.song_name);
                        pthread_mutex_unlock(&sd.lock);
                    } else if (strcmp("p", input) == 0 || strcmp("pause", input) == 0) {
                        pthread_mutex_lock(&sd.lock);
                            sd.paused = true;
                        pthread_mutex_unlock(&sd.lock);
                    } else if (strcmp("c", input) == 0 || strcmp("continiue", input) == 0) {
                        pthread_mutex_lock(&sd.lock);
                            sd.paused = false;
                        pthread_mutex_unlock(&sd.lock);
                    } else if (strcmp("n", input) == 0 || strcmp("next", input) == 0) {
                        free(input);
                        pthread_mutex_lock(&sd.lock);
                            sd.stop = true;
                        pthread_mutex_unlock(&sd.lock);
                        break;
                    } else if (strcmp("l", input) == 0 || strcmp("loop", input) == 0) {
                        pthread_mutex_lock(&sd.lock);
                            sd.loop = !sd.loop;
                            printf("Song looping: %s\n", sd.loop ? "yes": "no");
                        pthread_mutex_unlock(&sd.lock);
                    } else if (strcmp("ll", input) == 0 || strcmp("looplist", input) == 0) {
                        loop = !loop;
                        printf("Playlist looping: %s\n", loop ? "yes": "no");
                    } else if (strcmp("r", input) == 0 || strcmp("reset", input) == 0) {
                        free(input);
                        pthread_mutex_lock(&sd.lock);
                            sd.stop = true;
                        pthread_mutex_unlock(&sd.lock);
                        pthread_join(thread, NULL);
                        return -1;
                    }
                    free(input);
                }
                rc = pthread_join(thread, NULL);
                assert(!rc);
            }
        } while (loop);
        printf("done");
        return 0;
    #else 
        return 1;
    #endif
}