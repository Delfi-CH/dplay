#include "../../dplay.h"
#ifdef BUILD_BUNLDE
#include "../../bundle.h"
#endif

struct song_data sd = {0};
pthread_t thread;
int nogui_index = 0;
bool nogui_play_next = false;
struct dbus_data *dbus = NULL;

void gensongdata(FilePathList fp, int i) {
    sd.song_path = fp.paths[i];
    sd.song_name = basename(fp.paths[i]);
    sd.duration = 0.0f;
    sd.played = 0.0f;
    sd.ready = false;
    sd.paused = false;
    sd.loop = false;
    sd.shoud_play = false;
    sd.stop = false;
    pthread_mutex_init(&sd.lock, NULL);
}

void spawn_thread(FilePathList fp, int i) {
    gensongdata(fp, i);
    int rc = pthread_create(&thread, NULL, playsong, &sd);
    assert(!rc);
}

int main_gui(char *music_folder) {
    #ifdef BUILD_RAYLIB
        InitWindow(1024, 768, "dplay");
        while (music_folder == NULL) {
            music_folder = tinyfd_selectFolderDialog("Select music folder", GetWorkingDirectory());
        }
        #ifdef BUILD_BUNLDE
        Font f = LoadFont_AlegreyaRegular();
        #else
        Font f = LoadFont("res/fonts/Alegreya-Regular.ttf");
        #endif 

        FilePathList fp =  LoadDirectoryFiles(music_folder);
        srand(time(NULL));
        shuffle_generic(fp.paths, fp.count);

        unsigned int nogui_index = 0;
        //bool current_song_running = false;
        spawn_thread(fp, nogui_index);
        while (true) {
            pthread_mutex_lock(&sd.lock);
                bool ready = sd.ready;
            pthread_mutex_unlock(&sd.lock);
            if (ready) break;
            sleep_ms(10);
        }
        
        SetTargetFPS(60);
        SetExitKey(KEY_Q);
        while (!WindowShouldClose()) {
            pthread_mutex_lock(&sd.lock);
                bool finished = !sd.shoud_play;
            pthread_mutex_unlock(&sd.lock);

            if (finished) {
                pthread_join(thread, NULL);
                nogui_index++;
                if (nogui_index > fp.count) {
                    break;
                } else {
                    spawn_thread(fp, nogui_index);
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
                pthread_mutex_lock(&sd.lock);
                    snprintf(textbuf, TEXT_MAXLEN -1, "Playing: %s Looping: %s", sd.paused ? "No":  "Yes", sd.loop ? "Yes": "No");
                pthread_mutex_unlock(&sd.lock);
                DrawTextEx(f, textbuf, (Vector2) { 10, 105 }, 35, 0 , WHITE);
            EndDrawing();
        }
        #ifndef BUILD_BUNLDE
        UnloadFont(f);
        #endif
        CloseWindow();
        pthread_mutex_lock(&sd.lock);
        sd.stop = true;
        pthread_mutex_unlock(&sd.lock);
        pthread_join(thread, NULL);
        pthread_mutex_destroy(&sd.lock);
        dbus_deinit(dbus);
        audio_shutdown();
        return 0;
    #else
        return 2;
    #endif
}