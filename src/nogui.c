#include "dplay.h"

static struct song_data sd = {0};
static bool play_next = false;

static int hook(void) {
    pthread_mutex_lock(&sd.lock);
        bool finished = !sd.shoud_play;
    pthread_mutex_unlock(&sd.lock);
    if (finished) {
        play_next = true;
        rl_done = 1;
    }
    return 0;
}

int main_nogui(struct filellist *audio_fp, struct filellist *meta_fp) {
    #ifdef BUILD_NOGUI
        bool loop = true;
        bool has_meta = false;
        if (meta_fp != NULL) {
            has_meta = true;
        }
        if (audio_fp->count <= 0) {
            printf("Error: Audio directory empty!\n");
            return 1;
        }
        if (meta_fp->count <= 0 && has_meta) {
            printf("Error: Metadata directory empty!\n");
            return 1;
        }

        do {
            for (unsigned int i = 0; i < audio_fp->count; i++) {
                if(!file_is_audio_file(audio_fp->paths[i])) {
                    printf("Error: %s is not an audio file! Skipping...\n", audio_fp->paths[i]);
                    break;
                }
                play_next = false;
                char *songnname = basename(audio_fp->paths[i]);
                pthread_t thread;
                sd.song_path = audio_fp->paths[i];
                sd.song_name = basename(audio_fp->paths[i]);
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
                printf("Now playing: %s, Duration (%s), Song %d/%d\n", songnname, sectomin(sd.duration), i + 1, audio_fp->count);

                while (true) {
                    char prompt[TEXT_MAXLEN] = "dplay> ";
                    rl_event_hook = hook;
                    char *input = readline(prompt);
                    if (play_next) break;
                    if (input == NULL) return 0;
                    add_history(input);

                    //parse input
                    if (strcmp("h", input) == 0 || strcmp("help", input) == 0) {
                        printf("available commands:\n");
                        printf("h/help:             print this message\n");
                        printf("e/exit:             exit the program\n");
                        printf("r/reset:            reset the program and reshuffle the songs\n");
                        printf("q/query <name>:     search for a song in the playlist\n");
                        printf("s/set <name>:       set the current song by the song name\n");
                        printf("i/info:             print song info\n");
                        printf("p/pause:            pause/unpause current song\n");
                        printf("rr/rewind:          restart the current song\n");
                        printf("n/next:             skip current song\n");
                        printf("pr/previous:        play previous song\n");
                        printf("l/loop:             loop current song (default false)\n");
                        printf("ll/looplist:        loop the playlist (default true)\n");
                    } else if (strcmp("e", input) == 0 || strcmp("exit", input) == 0) {
                        return 0;
                    } else if (strcmp("i", input) == 0 || strcmp("info", input) == 0) {
                        pthread_mutex_lock(&sd.lock);
                            printf("Now playing: %s, Duration: (%s/%s), looping: %s, Path: '%s'\n", songnname, sectomin(sd.played), sectomin(sd.duration), sd.loop ? "yes": "no" ,sd.song_path);
                        pthread_mutex_unlock(&sd.lock);
                    } else if (strcmp("p", input) == 0 || strcmp("pause", input) == 0) {
                        pthread_mutex_lock(&sd.lock);
                            sd.paused = !sd.paused;
                        pthread_mutex_unlock(&sd.lock);
                    } else if (strcmp("n", input) == 0 || strcmp("next", input) == 0) {
                        free(input);
                        pthread_mutex_lock(&sd.lock);
                            sd.stop = true;
                        pthread_mutex_unlock(&sd.lock);
                        break;
                    } else if (strcmp("pr", input) == 0 || strcmp("previous", input) == 0) {
                        free(input);
                        pthread_mutex_lock(&sd.lock);
                            sd.stop = true;
                        pthread_mutex_unlock(&sd.lock);
                        i -= 2;
                        break;
                    } else if (strcmp("rr", input) == 0 || strcmp("rewind", input) == 0) {
                        free(input);
                        pthread_mutex_lock(&sd.lock);
                            sd.stop = true;
                        pthread_mutex_unlock(&sd.lock);
                        i--;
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
                    } else if (strcmp("q", input) == 0 || strcmp("query", input) == 0 || strcmp("q ", input) == 0 || strcmp("query ", input) == 0) {
                        printf("Error: %s required one argument, got 0\n", input);
                    } else if (strncmp("q ", input, 2) == 0 || strncmp("query ", input, 6) == 0) {
                        char *arg = NULL;
                        if (strncmp("q ", input, 2) == 0) {
                            arg = input + 2;
                        } else {
                            arg = input + 6;
                        }
                        printf("Searching for %s...\n", arg);
                        int found = 0;
                        for (unsigned int j = 0; j < audio_fp->count; j++) {
                            char *res = NULL;
                            
                            
                            res = strcasestr(basename(audio_fp->paths[j]), arg);
                            if (res != NULL) {
                                printf("found %s\n", basename(audio_fp->paths[j]));
                                found++;
                            }
                        }
                        if (found > 0) {
                            printf("Found %d songs\n", found);
                        } else {
                            printf("No songs found\n");
                        }
                    } else if (strcmp("s", input) == 0 || strcmp("set", input) == 0 || strcmp("s ", input) == 0 || strcmp("set ", input) == 0) {
                        printf("Error: %s required one argument, got 0\n", input);
                    } else if (strncmp("s ", input, 2) == 0 || strncmp("set ", input, 4) == 0) {
                        char *arg = NULL;
                        if (strncmp("s ", input, 2) == 0) {
                            arg = input + 2;
                        } else {
                            arg = input + 4;
                        }
                        printf("Searching for %s...\n", arg);
                        unsigned int pos = UINT_MAX;
                        for (unsigned int j = 0; j < audio_fp->count; j++) {
                            if (strcasecmp(basename(audio_fp->paths[j]), arg) == 0) {
                                printf("found %s\n", basename(audio_fp->paths[j]));
                                pos = j;
                                break;
                            }
                        }
                        if (pos != UINT_MAX) {
                            pthread_mutex_lock(&sd.lock);
                                sd.stop = true;
                            pthread_mutex_unlock(&sd.lock);
                            i = pos -1;
                            free(input);
                            break;
                        } else {
                            printf("Did not find song %s\n", arg);
                        }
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