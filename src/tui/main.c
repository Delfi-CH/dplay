#define TB_IMPL
#include "../dplay.h"
#define FPS 30

// characters & formatting
#define CHAR_TOP_LEFT_CORNER 9487
#define CHAR_TOP_RIGHT_CORNER 9491
#define CHAR_BOTTOM_LEFT_CORNER 9495
#define CHAR_BOTTOM_RIGHT_CORNER 9499
#define CHAR_HORIZONTAL 9473
#define CHAR_VERTICAL 9475
#define CHAR_T_JUNCTION_LEFT 9507
#define CHAR_BLOCK 9608
#define CHAR_T_JUNCTION_RIGHT 9515
#define CHAR_UNFILLED_HORIZONTAL 9552

#define DPLAY_BLACK 16
#define DPLAY_WHITE 15
#define DPLAY_GREEN 10
#define DPLAY_RED 9
#define DPLAY_BRAND_GREEN 47 | TB_BOLD

#define DPLAY_LOGO_WIDTH 35
#define DPLAY_LOGO_HEIGHT 7
unsigned char logo[245] =
{
	0x20, 0x20, 0x20, 0x20, 0x20, 0x23, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x22, 
	0x22, 0x23, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x6d, 0x6d, 
	0x6d, 0x23, 0x20, 0x20, 0x6d, 0x6d, 0x6d, 0x6d, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x23, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x6d, 0x6d, 0x6d, 0x20, 0x20, 
	0x20, 0x6d, 0x20, 0x20, 0x20, 0x6d, 0x20, 
	0x20, 0x23, 0x22, 0x20, 0x22, 0x23, 0x20, 0x20, 
	0x23, 0x22, 0x20, 0x22, 0x23, 0x20, 0x20, 0x20, 
	0x20, 0x23, 0x20, 0x20, 0x20, 0x20, 0x22, 0x20, 
	0x20, 0x20, 0x23, 0x20, 0x20, 0x22, 0x6d, 0x20, 
	0x6d, 0x22, 0x20, 0x20, 0x23, 0x20, 0x20, 
	0x20, 0x23, 0x20, 0x20, 0x23, 0x20, 0x20, 0x20, 
	0x23, 0x20, 0x20, 0x20, 0x20, 0x23, 0x20, 0x20, 
	0x20, 0x20, 0x6d, 0x22, 0x22, 0x22, 0x23, 0x20, 
	0x20, 0x20, 0x23, 0x6d, 0x23, 0x20, 0x20, 
	0x20, 0x22, 0x23, 0x6d, 0x23, 0x23, 0x20, 0x20, 
	0x23, 0x23, 0x6d, 0x23, 0x22, 0x20, 0x20, 0x20, 
	0x20, 0x22, 0x6d, 0x6d, 0x20, 0x20, 0x22, 0x6d, 
	0x6d, 0x22, 0x23, 0x20, 0x20, 0x20, 0x22, 0x23, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x23, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x6d, 0x22, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 
	0x22, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 
	0x20, 0x20, 0x20, 0x20, 0x20, 0x22, 0x22, 0x20, 
	0x20, 0x20, 0x20, 
};

struct song_data sd = {0};
pthread_t thread;
int nogui_index = 0;
bool nogui_play_next = false;
struct dbus_data *dbus = NULL;
struct tb_event ev;

char *g_music_folder = NULL;
struct playlist_conf *g_playlist;
bool should_be_playing = false;
bool curr_song_has_meta = false;
bool has_playlist = false;
char *songname = "Song";
char *author = "Unknown";
char *genre = "Unknown";
int y = 0;
int max_song_count = 0;
uint64_t frame_count = 0;
bool loop_song = false;

extern struct dbus_player dp;

static int get_width() {
    #if TARGET == T_LINUX
    struct winsize w;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == -1) {
        return 80;
    }
    return w.ws_row;
    #else 
        return 80;
    #endif
} 

static void draw_line(int x, int y, uintattr_t fg, uintattr_t bg, uint32_t c) {
    int width = tb_width();
    for (int i = x; i < width -1; i++) {
        tb_set_cell(i, y, c, fg, bg);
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

static void draw_logo(int x, int y) {
    int width = tb_width();
    int height = tb_height();
    if (x + DPLAY_LOGO_WIDTH >= width) return;
    if (y + DPLAY_LOGO_HEIGHT >= height) return;
    for (unsigned int i = 0; i < DPLAY_LOGO_HEIGHT; i++) {
        for (unsigned int j = 0; j < DPLAY_LOGO_WIDTH; j++) {
            int index = i * DPLAY_LOGO_WIDTH + j;
            uint64_t shine_pos = frame_count % DPLAY_LOGO_WIDTH;
            bool shine_char = (j + i >= shine_pos && j + i < shine_pos + 3);
            tb_set_cell(x + j, y + i, logo[index], shine_char ? DPLAY_WHITE | TB_BOLD : DPLAY_BRAND_GREEN, 0);
        }
    }
}
 
static void draw_progress(int x, int y, double total, double done) {

    int maxwidth = tb_width() - x - 12;
    int filled = 0;
    if (total > 0) {
        double ratio = done / total;
        if (ratio < 0) ratio = 0;
        if (ratio > 1) ratio = 1;
        filled = (int)(ratio * maxwidth);
    }
    tb_set_cell(x, y, 'P', DPLAY_WHITE, 0);
    tb_set_cell(x+1, y, 'r', DPLAY_WHITE, 0);
    tb_set_cell(x+2, y, 'o', DPLAY_WHITE, 0);
    tb_set_cell(x+3, y, 'g', DPLAY_WHITE, 0);
    tb_set_cell(x+4, y, 'r', DPLAY_WHITE, 0);
    tb_set_cell(x+5, y, 'e', DPLAY_WHITE, 0);
    tb_set_cell(x+6, y, 's', DPLAY_WHITE, 0);
    tb_set_cell(x+7, y, 's', DPLAY_WHITE, 0);
    tb_set_cell(x+8, y, ':', DPLAY_WHITE, 0);
    tb_set_cell(x+9, y, ' ', DPLAY_WHITE, 0);
    for (int i = 0; i < maxwidth; i++) {
        if (i < filled) {
            tb_set_cell(x + 10 + i, y, CHAR_HORIZONTAL, DPLAY_GREEN, 0);
        } else if (i == filled) {
            tb_set_cell(x + 10 + i, y, CHAR_BLOCK, DPLAY_GREEN, 0);
        } else {
            tb_set_cell(x + 10 + i, y, CHAR_UNFILLED_HORIZONTAL, DPLAY_WHITE, 0);
        }
        
    }
}

static void draw_outline() {
    int width = tb_width();
    int height = tb_height();
    tb_set_cell(0, 0, CHAR_TOP_LEFT_CORNER, DPLAY_WHITE, 0);
    for (int x = 1; x < width -1; x++) {
        tb_set_cell(x, 0, CHAR_HORIZONTAL, DPLAY_WHITE, 0);
    }
    tb_set_cell(width -1, 0, CHAR_TOP_RIGHT_CORNER, DPLAY_WHITE, 0);
    for (int y = 1; y < height - 1; y++) {
        if (y == 8 || y == 16 || y == 22) {
            tb_set_cell(0, y, CHAR_T_JUNCTION_LEFT, DPLAY_WHITE, 0);
            tb_set_cell(width -1, y, CHAR_T_JUNCTION_RIGHT, DPLAY_WHITE, 0);
        } else {
            tb_set_cell(0, y, CHAR_VERTICAL, DPLAY_WHITE, 0);
            tb_set_cell(width -1, y, CHAR_VERTICAL, DPLAY_WHITE, 0);
        }
        
    }
    tb_set_cell(0, height -1, CHAR_BOTTOM_LEFT_CORNER, DPLAY_WHITE, 0);
    for (int x = 1; x < width -1; x++) {
        tb_set_cell(x, height -1, CHAR_HORIZONTAL, DPLAY_WHITE, 0);
    }
    tb_set_cell(width -1, height -1, CHAR_BOTTOM_RIGHT_CORNER, DPLAY_WHITE, 0);
}

static void draw_frame() {
    tb_clear();
    draw_outline();
    draw_logo(2, 1);
    y = 8;
    draw_line(1, y++, DPLAY_WHITE, 0, CHAR_HORIZONTAL);
    if (should_be_playing) {
        pthread_mutex_lock(&sd.lock);
        if (curr_song_has_meta) {
            tb_printf(2, y++, DPLAY_GREEN, 0, "%s%sCurrently playing: %s by %s, Duration: (%s/%s), Song (%d/%d)\n", sd.paused ? "(PAUSED) " : "", loop_song ? "(LOOPING) " : "", songname, author, sectomin(sd.played), sectomin(sd.duration), nogui_index, max_song_count);
        } else {
            tb_printf(2, y++, DPLAY_GREEN, 0, "%s%sCurrently playing: %s, Duration: (%s/%s), Song (%d/%d)\n", sd.paused ? "(PAUSED) " : "", loop_song ? "(LOOPING) " : "", songname, sectomin(sd.played), sectomin(sd.duration), nogui_index, max_song_count);
        }
        tb_printf(2, y++, DPLAY_WHITE, 0, "");
        draw_progress(2, y++, sd.duration, sd.played);
        pthread_mutex_unlock(&sd.lock);
        tb_printf(2, y++, DPLAY_WHITE, 0, "");
        tb_printf(2, y++, DPLAY_WHITE, 0, "Genre: %s", genre);
        if (has_playlist) {
            tb_printf(2, y++, DPLAY_WHITE, 0, "Playlist: %s, Playlist author: %s, Metadata directory: %s", g_playlist->name, g_playlist->author, g_playlist->meta_dir);
        } else {
            tb_printf(2, y++, DPLAY_RED, 0, "No playlist...");
        }
        tb_printf(2, y++, DPLAY_WHITE, 0, "Music folder: %s", g_music_folder);
    } else {
        tb_printf(2, y++, DPLAY_RED, 0, "Currently no song playing...");
        tb_printf(2, y++, DPLAY_WHITE, 0, "");
        tb_printf(2, y++, DPLAY_WHITE, 0, "");
        tb_printf(2, y++, DPLAY_WHITE, 0, "");
        tb_printf(2, y++, DPLAY_WHITE, 0, "Music folder: %s", g_music_folder);
        tb_printf(2, y++, DPLAY_WHITE, 0, "");
        tb_printf(2, y++, DPLAY_WHITE, 0, "");
    }
    draw_line(1, y++, DPLAY_WHITE, 0, CHAR_HORIZONTAL);
    tb_printf(2, y++, DPLAY_GREEN, 0, "Controls:");
    tb_printf(2, y++, DPLAY_WHITE, 0, "'q': quit                                    'l': loop");
    tb_printf(2, y++, DPLAY_WHITE, 0, "'p': play/pause the current song             's': shuffle & restart playlist");
    tb_printf(2, y++, DPLAY_WHITE, 0, "'n': play next song                          'r': restart current song from beginning");
    tb_printf(2, y++, DPLAY_WHITE, 0, "'b': play previous song");
    draw_line(1, y++, DPLAY_WHITE, 0, CHAR_HORIZONTAL);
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
    g_playlist = playlist;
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
    tb_set_output_mode(TB_OUTPUT_256);

    bool thread_started = false;
    pthread_mutex_init(&sd.lock, NULL); 
    
    // main event loop
    for (;; frame_count++) {
        // reset index if out of bounds
        if (nogui_index <= 0) {
            nogui_index = 0;
        }
        if (nogui_play_next && (unsigned int) nogui_index >= song_list->count) {
            nogui_index = song_list->count -1;
        }
        pthread_mutex_lock(&sd.lock);
        should_be_playing = sd.shoud_play;
        pthread_mutex_unlock(&sd.lock);
        if (!should_be_playing || nogui_play_next) {
            if (!should_be_playing && thread_started) {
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
                    author = song_list->data[nogui_index]->author;
                    genre = song_list->data[nogui_index]->genre;
                } else {
                    songname = basename(song_list->paths[nogui_index]);
                    author = "Unknown";
                    genre = "Unknown";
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
                int rc = pthread_create(&thread, NULL, playsong, &sd);
                assert(!rc);
                thread_started = true;
                nogui_play_next = false;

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
            if (ev.ch == 'q') {
                break;
            } else if (ev.ch == 'p') {
                pthread_mutex_lock(&sd.lock);
                    sd.paused = !sd.paused;
                pthread_mutex_unlock(&sd.lock);
                if (dbus != NULL) {
                    dp.playback_status = sd.paused ? "Paused" : "Playing";
                    #ifdef BUILD_DBUS
                        dbus_emit_status(dbus->bus);
                    #endif
                }
            } else if (ev.ch == 'n') {
                nogui_play_next = true;
                pthread_mutex_lock(&sd.lock);
                sd.stop = true;
                pthread_mutex_unlock(&sd.lock);
                int rc = pthread_join(thread, NULL);
                assert(!rc);
                thread_started = false;
                continue;
            } else if (ev.ch == 'b') {
                nogui_index-=2;
                nogui_play_next = true;
                pthread_mutex_lock(&sd.lock);
                sd.stop = true;
                pthread_mutex_unlock(&sd.lock);
                int rc = pthread_join(thread, NULL);
                assert(!rc);
                thread_started = false;
                continue;
            } else if (ev.ch == 'l') {
                loop_song = !loop_song;
                pthread_mutex_lock(&sd.lock);
                sd.loop = loop_song;
                pthread_mutex_unlock(&sd.lock);
                continue;
            } else if (ev.ch == 's') {
                nogui_index=0;
                nogui_play_next = true;
                pthread_mutex_lock(&sd.lock);
                sd.stop = true;
                pthread_mutex_unlock(&sd.lock);
                int rc = pthread_join(thread, NULL);
                assert(!rc);
                thread_started = false;
                srand(time(NULL));
                shuffle(song_list->paths,song_list->data, song_list->count);
                continue;
            } else if (ev.ch == 'r') {
                nogui_index-=1;
                nogui_play_next = true;
                pthread_mutex_lock(&sd.lock);
                sd.stop = true;
                pthread_mutex_unlock(&sd.lock);
                int rc = pthread_join(thread, NULL);
                assert(!rc);
                thread_started = false;
                continue;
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
    audio_shutdown();
    tb_shutdown();
    return 0;
}