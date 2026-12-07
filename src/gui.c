#include "dplay.h"

struct spawned_thread {
    pthread_t thread;
    struct song_data *sd;
};

struct song_data *gensongdata(FilePathList fp, int i) {
    struct song_data *sd = calloc(1, sizeof(struct song_data));
    sd->song_name = fp.paths[i];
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
    #ifdef BUILD_GUI
        InitWindow(1024, 768, "dplay");
        while (music_folder == NULL) {
            music_folder = tinyfd_selectFolderDialog("Select music folder", GetWorkingDirectory());
        }
        Font f = LoadFont("res/fonts/Alegreya-Regular.ttf");

        FilePathList fp =  LoadDirectoryFiles(music_folder);
        srand(time(NULL));
        shuffle(fp.paths, fp.count);

        int song_index = 0;
        //bool current_song_running = false;
        struct spawned_thread *t = spawn_thread(fp, song_index);
        struct song_data *sd = t->sd;
        
        SetTargetFPS(60);
        while (!WindowShouldClose()) {
            BeginDrawing();
                ClearBackground(RED);
                char textbuf[TEXT_MAXLEN] = {0};
                snprintf(textbuf, TEXT_MAXLEN -1, "Playing songs from '%s'", music_folder);
                DrawTextEx(f, textbuf, (Vector2) { 10, 0 }, 35, 0 , BLACK);
                snprintf(textbuf, TEXT_MAXLEN -1, "Current song: '%s'  (Song %d/%d)", basename(fp.paths[song_index]), song_index+1, fp.count);
                DrawTextEx(f, textbuf, (Vector2) { 10, 35 }, 35, 0 , BLACK);
                pthread_mutex_lock(&sd->lock);
                    snprintf(textbuf, TEXT_MAXLEN -1, "Duration (%s/%s)", sectomin(sd->played), sectomin(sd->duration));
                pthread_mutex_unlock(&sd->lock);
                DrawTextEx(f, textbuf, (Vector2) { 10, 70 }, 35, 0 , BLACK);
            EndDrawing();
        }
        UnloadFont(f);
        CloseWindow();
        return 0;
    #else
        return 2;
    #endif
}