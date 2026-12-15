#define TB_IMPL
#include "../dplay.h"
#define FPS 60

struct song_data sd = {0};
pthread_t thread;
int nogui_index = 0;
bool nogui_play_next = false;
struct dbus_data *dbus = NULL;
struct tb_event ev;

char *g_music_folder = NULL;
bool should_be_playing = false;
bool curr_song_has_meta = false;
bool has_playlist = false;
char *songname = "Song";
char *author = "Unknown";
char *genre = "Unknown";
int y = 0;
int max_song_count = 0;

extern struct dbus_player dp;

static int get_width() {
    struct winsize w;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
        return 80;
    }
    return w.ws_row;
} 

static void draw_line(int y, uintattr_t fg, uintattr_t bg, char c) {
    int width = tb_width();
    for (int i = 0; i < width; i++) {
        tb_printf(i, y, fg, bg, "%c", c);
    }
    return;
}

static void draw_line_stdout(int width, char c) {
    for (int i = 0; i < width; i++) {
        printf("%c", c);
    }
    printf("\n");
    return;
}

static char *open_dir_widget_stdout() {
    draw_line_stdout(get_width(), '=');
    char *input = readline("Path to your playlist folder: ");
    if (dir_exists(input)) {
        return input;
    } else {
        return NULL;
    }
}

static void draw_frame() {
    y = 0;
    draw_line(y++, TB_WHITE, 0, '=');
    tb_printf(0, y++, TB_GREEN, 0, "dplay");
    draw_line(y++, TB_WHITE, 0, '=');
    if (should_be_playing) {
        pthread_mutex_lock(&sd.lock);
        if (curr_song_has_meta) {
            tb_printf(0, y++, TB_GREEN, 0, "%s(%d/%d) Currently playing: %s by %s, Duration: (%s/%s), Genre: %s, looping: %s, Path: '%s'\n", sd.paused ? "(PAUSED) " : "", nogui_index, max_song_count, songname, author, sectomin(sd.played), sectomin(sd.duration), genre, sd.loop ? "yes": "no" ,sd.song_path);
        } else {
            tb_printf(0, y++, TB_GREEN, 0, "%s(%d/%d) Currently playing: %s, Duration: (%s/%s), looping: %s, Path: '%s'\n", sd.paused ? "(PAUSED) " : "", nogui_index, max_song_count, songname, sectomin(sd.played), sectomin(sd.duration), sd.loop ? "yes": "no" ,sd.song_path);
        }
        pthread_mutex_unlock(&sd.lock);
    } else {
        tb_printf(0, y++, TB_RED, 0, "Currently no song playing...");
    }
    tb_printf(0, y++, TB_WHITE, 0, "Music folder: %s", g_music_folder);
    draw_line(y++, TB_WHITE, 0, '=');
    tb_printf(0, y++, TB_GREEN, 0, "Controls:");
    tb_printf(0, y++, TB_WHITE, 0, "ESC: quit");
    return;
}

int main_nogui_tui(char *music_folder, struct playlist_conf *playlist) {
    g_music_folder = music_folder;
    while (g_music_folder == NULL) {
        char *input = open_dir_widget_stdout();
        g_music_folder = input;
    }
    
    struct filellist *audio_fp = get_directory_list(g_music_folder);
    assert(audio_fp != NULL);
    if (audio_fp->count != playlist->song_count) {
        printf("Song count not equal to amount of file in directory %s! Expected %d, got %d\n", g_music_folder, playlist->song_count, audio_fp->count);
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
            #if TARGET == T_LINUX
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
    max_song_count = song_list->count;

    dbus = dbus_init();

    if (playlist != NULL) {
        has_playlist = true;
    }
    if (song_list->count <= 0) {
        printf("Error: Audio directory empty!\n");
        return 1;
    }

    tb_init();

    bool thread_started = false;
    pthread_mutex_init(&sd.lock, NULL); 
    // main event loop
    for (;;) {
        pthread_mutex_lock(&sd.lock);
        should_be_playing = sd.shoud_play;
        pthread_mutex_unlock(&sd.lock);
        if (!should_be_playing) {
            if (thread_started) {
                pthread_join(thread, NULL);
                thread_started = false;
            }
            if ((unsigned int) nogui_index < song_list->count) {
                curr_song_has_meta = false;
                if (song_list->data[nogui_index]->exists) {
                    curr_song_has_meta = true;
                }
                if(!file_is_audio_file(song_list->paths[nogui_index])) {
                    nogui_index++;
                    continue;
                }
                songname = NULL;
                if (curr_song_has_meta) {
                    songname = song_list->data[nogui_index]->name;
                } else {
                    songname = basename(song_list->paths[nogui_index]);
                }
                sd.song_path = song_list->paths[nogui_index];
                sd.song_name = songname;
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
                thread_started = true;

                for (;;) {
                    pthread_mutex_lock(&sd.lock);
                    bool ready = sd.ready;
                    pthread_mutex_unlock(&sd.lock);
                    if (ready) {
                        should_be_playing = true;
                        break;
                    };
                    sleep_ms(5);
                }
                if (dbus != NULL) {
                    pthread_mutex_lock(&sd.lock);
                    if (curr_song_has_meta) {
                        dp.track_id = nogui_index;
                        dp.title = songname;
                        dp.artist = song_list->data[nogui_index]->author;
                        dp.position = 0;
                        dp.length_us = sd.duration * 1000000; // convert to us
                        dp.playback_status = "Playing";
                        #ifdef BUILD_DBUS
                            dbus_emit_metadata(dbus->bus);
                        #endif
                    } else {
                        dp.track_id = nogui_index;
                        dp.title = songname;
                        dp.artist = "Unknown";
                        dp.position = 0;
                        dp.length_us = sd.duration * 1000000; // convert to us
                        dp.playback_status = "Playing";
                        #ifdef BUILD_DBUS
                            dbus_emit_metadata(dbus->bus);
                        #endif
                    }
                    pthread_mutex_unlock(&sd.lock);
                }
                nogui_index++;
            }
        }
        #ifdef BUILD_DBUS
            if (dbus != NULL) 
            while (sd_bus_process(dbus->bus, NULL) > 0);
        #endif

        tb_peek_event(&ev, 1000 / FPS);
        if (ev.type == TB_EVENT_KEY) {
            if (ev.key == TB_KEY_ESC) {
                break;
            }
        }
        draw_frame();
        tb_present();
    }

    if (thread_started) {
        pthread_mutex_lock(&sd.lock);
        sd.stop = true;
        pthread_mutex_unlock(&sd.lock);
        pthread_join(thread, NULL);
    }
    pthread_mutex_destroy(&sd.lock);

    dbus_deinit(dbus);
    tb_shutdown();
    return 0;
}