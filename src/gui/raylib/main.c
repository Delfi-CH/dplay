#include "../../dplay.h"

struct song_data sd = {0};
pthread_t thread;
int nogui_index = 0;
bool nogui_play_next = false;
struct dbus_data *dbus = NULL;

struct spawned_thread {
    pthread_t thread;
    struct song_data *sd;
};

struct song_data *gensongdata(FilePathList fp, int i) {
    struct song_data *sd = calloc(1, sizeof(struct song_data));
    sd->song_path = fp.paths[i];
    sd->song_name = basename(fp.paths[i]);
    sd->duration = 0.0f;
    sd->played = 0.0f;
    sd->ready = false;
    sd->paused = false;
    sd->loop = false;
    sd->shoud_play = false;
    sd->stop = false;
    pthread_mutex_init(&sd->lock, NULL);
    return sd;
}

struct spawned_thread *spawn_thread(FilePathList fp, int i) {
    pthread_t thread;
    struct song_data *sd = gensongdata(fp, i);
    int rc = pthread_create(&thread, NULL, playsong, sd);
    assert(!rc);
    struct spawned_thread *spawned = calloc(1, sizeof(struct spawned_thread));
    spawned->thread = thread;
    spawned->sd = sd;
    return spawned;
}

int main_gui(char *music_folder) {
    #ifdef BUILD_RAYLIB
        InitWindow(1024, 768, "dplay");
        while (music_folder == NULL) {
            music_folder = tinyfd_selectFolderDialog("Select music folder", GetWorkingDirectory());
        }
        Font f = LoadFont("res/fonts/Alegreya-Regular.ttf");

        FilePathList fp =  LoadDirectoryFiles(music_folder);
        srand(time(NULL));
        shuffle_generic(fp.paths, fp.count);

        unsigned int nogui_index = 0;
        //bool current_song_running = false;
        struct spawned_thread *t = spawn_thread(fp, nogui_index);
        sd = *t->sd;
        while (true) {
            pthread_mutex_lock(&sd.lock);
                bool ready = sd.ready;
            pthread_mutex_unlock(&sd.lock);
            if (ready) break;
            sleep_ms(1);
        }
        
        SetTargetFPS(60);
        while (!WindowShouldClose()) {
            pthread_mutex_lock(&sd.lock);
                bool finished = !sd.shoud_play;
            pthread_mutex_unlock(&sd.lock);

            if (finished) {
                pthread_join(t->thread, NULL);
                nogui_index++;
                if (nogui_index > fp.count) {
                    break;
                } else {
                    t = spawn_thread(fp, nogui_index);
                    sd = *t->sd;
                    while (true) {
                        pthread_mutex_lock(&sd.lock);
                            bool ready = sd.ready;
                        pthread_mutex_unlock(&sd.lock);
                        if (ready) break;
                        sleep_ms(1);
                    }
                }
            }

            BeginDrawing();
                ClearBackground(BLACK);
                char textbuf[TEXT_MAXLEN] = {0};
                snprintf(textbuf, TEXT_MAXLEN -1, "Playing songs from '%s'", music_folder);
                DrawTextEx(f, textbuf, (Vector2) { 10, 0 }, 35, 0 , WHITE);
                snprintf(textbuf, TEXT_MAXLEN -1, "Current song: '%s'  (Song %d/%d)", basename(fp.paths[nogui_index]), nogui_index+1, fp.count);
                DrawTextEx(f, textbuf, (Vector2) { 10, 35 }, 35, 0 , WHITE);
                pthread_mutex_lock(&sd.lock);
                    snprintf(textbuf, TEXT_MAXLEN -1, "Duration (%s/%s)", sectomin(sd.played), sectomin(sd.duration));
                pthread_mutex_unlock(&sd.lock);
                DrawTextEx(f, textbuf, (Vector2) { 10, 70 }, 35, 0 , WHITE);
            EndDrawing();
        }
        UnloadFont(f);
        CloseWindow();
        pthread_join(t->thread, NULL);
        return 0;
    #else
        return 2;
    #endif
}