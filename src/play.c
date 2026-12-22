#include "dplay.h"

static ma_engine engine;
static bool engine_ready = false; 

void *playsong(void *args) {
    struct song_data *sd;
    sd = (struct song_data *) args;
    ma_result result;
    ma_sound sound;

    if (!engine_ready) {
        result = ma_engine_init(NULL, &engine);
        if (result != MA_SUCCESS) {
            ma_engine_uninit(&engine);
            pthread_mutex_lock(&sd->lock);
                sd->shoud_play = false;
                sd->ready = true;
            pthread_mutex_unlock(&sd->lock);
            return NULL;
        }
        engine_ready = true;
    }

    result = ma_sound_init_from_file(&engine, sd->song_path, MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION, NULL, NULL, &sound);
    if (result != MA_SUCCESS) {
        ma_sound_uninit(&sound);
        pthread_mutex_lock(&sd->lock);
            sd->shoud_play = false;
            sd->ready = true;
        pthread_mutex_unlock(&sd->lock);
        return NULL;
    }

    float len = 0;
    result = ma_sound_get_length_in_seconds(&sound, &len);
    if (result != MA_SUCCESS) {
        ma_sound_uninit(&sound);
        ma_engine_uninit(&engine);
        pthread_mutex_lock(&sd->lock);
            sd->shoud_play = false;
            sd->ready = true;
        pthread_mutex_unlock(&sd->lock);
        return NULL;
    }

    pthread_mutex_lock(&sd->lock);
        sd->duration = len;
        sd->shoud_play = true;
        sd->ready = true;
    pthread_mutex_unlock(&sd->lock);

    result = ma_sound_start(&sound);
    if (result != MA_SUCCESS) {
        ma_sound_uninit(&sound);
        ma_engine_uninit(&engine);
        pthread_mutex_lock(&sd->lock);
        sd->shoud_play = false;
        pthread_mutex_unlock(&sd->lock);
        return NULL;
    }

    bool prev_paused = false;

    while (true) {
        pthread_mutex_lock(&sd->lock);
            bool stop = sd->stop;
            bool paused = sd->paused;
            bool loop = sd->loop;
        pthread_mutex_unlock(&sd->lock);

        if (stop) break;

        ma_sound_set_looping(&sound, loop ? MA_TRUE : MA_FALSE);
        if (paused != prev_paused) {
            if (paused) {
                ma_sound_stop(&sound);
            } else {
                ma_sound_start(&sound);
            }
            prev_paused = paused;
        }

        if (!paused) {
            float played = 0;
            ma_sound_get_cursor_in_seconds(&sound, &played);

            pthread_mutex_lock(&sd->lock);
                sd->played = played;
            pthread_mutex_unlock(&sd->lock);

            #ifdef BUILD_DBUS
            
            #endif

            if (!loop && ma_sound_at_end(&sound)) break;
        }
        sleep_ms(10);
    }

    ma_sound_uninit(&sound);

    pthread_mutex_lock(&sd->lock);
        sd->shoud_play = false;
    pthread_mutex_unlock(&sd->lock);
    return NULL;
}

void audio_shutdown(void) {
    if (engine_ready) {
        ma_engine_uninit(&engine);
        engine_ready = false;
    }
}