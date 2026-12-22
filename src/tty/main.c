#include "../dplay.h"

struct song_data sd = {0};
pthread_t thread;
int nogui_index = 0;
bool nogui_play_next = false;
struct dbus_data *dbus = NULL;

extern struct dbus_player dp;

static int hook(void) {
    #ifdef BUILD_DBUS
    if (dbus != NULL) 
        while (sd_bus_process(dbus->bus, NULL) > 0);
    #endif
    pthread_mutex_lock(&sd.lock);
        bool finished = !sd.shoud_play;
    pthread_mutex_unlock(&sd.lock);
    if (finished || nogui_play_next) {
        nogui_play_next = true;
        rl_done = 1;
    }
    return 0;
}

int main_nogui(struct playlist_conf *playlist, struct song_meta_list *list) {
    #ifdef BUILD_TTY
        dbus = dbus_init();
        bool loop = true;
        bool has_playlist = false;
        if (playlist != NULL) {
            has_playlist = true;
        }
        if (list->count <= 0) {
            printf("Error: Audio directory empty!\n");
            return 1;
        }

        do {
            for (; (unsigned int) nogui_index < list->count; nogui_index++) {
                bool curr_song_has_meta = false;
                if (list->data[nogui_index]->exists) {
                    curr_song_has_meta = true;
                }
                if(!file_is_audio_file(list->paths[nogui_index])) {
                    printf("Error: %s is not an audio file! Skipping...\n", list->paths[nogui_index]);
                    break;
                }
                nogui_play_next = false;
                char *songnname = NULL;
                if (curr_song_has_meta) {
                    songnname = list->data[nogui_index]->name;
                } else {
                    songnname = basename(list->paths[nogui_index]);
                }
                sd.song_path = list->paths[nogui_index];
                sd.song_name = songnname;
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

                pthread_mutex_lock(&sd.lock);
                    if (curr_song_has_meta) {
                        printf("Now playing: %s by %s, Duration (%s), Genre: %s, Song %d/%d\n", songnname, list->data[nogui_index]->author, sectomin(sd.duration), list->data[nogui_index]->genre, nogui_index + 1, list->count);
                        if (dbus != NULL) {
                            dp.track_id = nogui_index;
                            dp.title = songnname;
                            dp.artist = list->data[nogui_index]->author;
                            dp.position = 0;
                            dp.length_us = sd.duration * 1000000; // convert to us
                            dp.playback_status = "Playing";
                            #ifdef BUILD_DBUS
                                dbus_emit_metadata(dbus->bus);
                            #endif
                        }
                    } else {
                        printf("Now playing: %s, Duration (%s), Song %d/%d\n", songnname, sectomin(sd.duration), nogui_index + 1, list->count);
                        if (dbus != NULL) {
                            dp.track_id = nogui_index;
                            dp.title = songnname;
                            dp.artist = "Unknown";
                            dp.position = 0;
                            dp.length_us = sd.duration * 1000000; // convert to us
                            dp.playback_status = "Playing";
                            #ifdef BUILD_DBUS
                                dbus_emit_metadata(dbus->bus);
                            #endif
                        }
                    }
                pthread_mutex_unlock(&sd.lock);

                while (true) {
                    char prompt[TEXT_MAXLEN] = "dplay> ";
                    rl_event_hook = hook;
                    char *input = readline(prompt);
                    if (nogui_play_next) break;
                    if (input == NULL) {
                        dbus_deinit(dbus);
                        return 0;
                    }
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
                        dbus_deinit(dbus);
                        return 0;
                    } else if (strcmp("i", input) == 0 || strcmp("info", input) == 0) {
                        if (has_playlist) {
                            printf("Playlist %s: Song count: %d, Playlist author: %s, Audio directory: %s, Metadata directory: %s\n", playlist->name, playlist->song_count, playlist->author, playlist->audio_dir, playlist->meta_dir);
                        }
                        pthread_mutex_lock(&sd.lock);
                            if (curr_song_has_meta) {
                                printf("Currently playing: %s by %s, Duration: (%s/%s), Genre: %s, looping: %s, Path: '%s'\n", songnname, list->data[nogui_index]->author, sectomin(sd.played), sectomin(sd.duration), list->data[nogui_index]->genre, sd.loop ? "yes": "no" ,sd.song_path);
                            } else {
                                printf("Currently playing: %s, Duration: (%s/%s), looping: %s, Path: '%s'\n", songnname, sectomin(sd.played), sectomin(sd.duration), sd.loop ? "yes": "no" ,sd.song_path);
                            }
                        pthread_mutex_unlock(&sd.lock);
                    } else if (strcmp("p", input) == 0 || strcmp("pause", input) == 0) {
                        pthread_mutex_lock(&sd.lock);
                            sd.paused = !sd.paused;
                        pthread_mutex_unlock(&sd.lock);
                        if (dbus != NULL) {
                            dp.playback_status = sd.paused ? "Paused" : "Playing";
                            #ifdef BUILD_DBUS
                                dbus_emit_status(dbus->bus);
                            #endif
                        }
                    } else if (strcmp("n", input) == 0 || strcmp("next", input) == 0) {
                        free(input);
                        pthread_mutex_lock(&sd.lock);
                            sd.stop = true;
                        pthread_mutex_unlock(&sd.lock);
                        break;
                    } else if (strcmp("pr", input) == 0 || strcmp("previous", input) == 0) {
                        if (nogui_index - 1 < 0) {
                            printf("Cannot go back from the previous song!\n");
                        } else {
                            free(input);
                            pthread_mutex_lock(&sd.lock);
                                sd.stop = true;
                            pthread_mutex_unlock(&sd.lock);
                            nogui_index -= 2;
                            break;
                        }
                        
                    } else if (strcmp("rr", input) == 0 || strcmp("rewind", input) == 0) {
                        free(input);
                        pthread_mutex_lock(&sd.lock);
                            sd.stop = true;
                        pthread_mutex_unlock(&sd.lock);
                        nogui_index--;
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
                        dbus_deinit(dbus);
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
                        for (unsigned int j = 0; j < list->count; j++) {
                            char *res = NULL;
                            if (list->data[j]->exists) {
                                res = strcasestr(list->data[j]->name, arg);
                            } else {
                                res = strcasestr(basename(list->paths[j]), arg);
                            }
                            if (res != NULL) {
                                if (list->data[j]->exists) {
                                    printf("found %s\n", list->data[j]->name);
                                } else {
                                    printf("found %s\n", basename(list->paths[j]));
                                }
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
                        for (unsigned int j = 0; j < list->count; j++) {
                            char *name = NULL;
                            if (list->data[j]->exists) {
                                name = list->data[j]->name;
                            } else {
                                name = basename(list->paths[j]);
                            }
                            if (strcasecmp(name, arg) == 0) {
                                printf("found %s\n", name);
                                pos = j;
                                break;
                            }
                        }
                        if (pos != UINT_MAX) {
                            pthread_mutex_lock(&sd.lock);
                                sd.stop = true;
                            pthread_mutex_unlock(&sd.lock);
                            nogui_index = pos -1;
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
        dbus_deinit(dbus);
        audio_shutdown();
        return 0;
    #else 
        return 1;
    #endif
}