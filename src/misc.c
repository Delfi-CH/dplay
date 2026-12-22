#include "dplay.h"

void sleep_ms(long ms) {
    struct timespec t = {0};
    t.tv_sec = 0; 
    t.tv_nsec = ms * 1000000L;
    nanosleep(&t, NULL);
}

/* Shuffle stolen from https://benpfaff.org/writings/clc/shuffle.html

   Arrange the N elements of ARRAY in random order.
   Only effective if N is much smaller than RAND_MAX;
   if this may not be the case, use a better random
   number generator. */
void shuffle_generic(char **array, size_t n)
{
    if (n > 1) {
        size_t i;
	    for (i = 0; i < n - 1; i++) {
	        size_t j = i + rand() / (RAND_MAX / (n - i) + 1);
	        char *t = array[j];
	        array[j] = array[i];
	        array[i] = t;
	    }
    }
}

/* Shuffle stolen from https://benpfaff.org/writings/clc/shuffle.html

   Arrange the N elements of ARRAY in random order.
   Only effective if N is much smaller than RAND_MAX;
   if this may not be the case, use a better random
   number generator. */
void shuffle(char **array1, struct song_conf **array2, size_t n)
{
    if (n > 1) {
        size_t i;
	    for (i = 0; i < n - 1; i++) {
	        size_t j = i + rand() / (RAND_MAX / (n - i) + 1);
	        char *t = array1[j];
	        array1[j] = array1[i];
	        array1[i] = t;
            struct song_conf *t2 = array2[j];
	        array2[j] = array2[i];
	        array2[i] = t2;
	    }
    }
}

char *sectomin(double seconds) {
    char buf[512] = {0};
    int min = (int) (seconds / 60);
    snprintf(buf, 511, "%dmin, %ds", min, (int) (seconds - min * 60));
    return strdup(buf);
}

bool file_exists(const char *file) {
    struct stat st;
    if (stat(file, &st) == 0) {
        return true;
    } else {
        return false;
    }
}

bool dir_exists(const char *dir) {
    struct stat st;
    if (stat(dir, &st) == 0) {
        if (S_ISDIR(st.st_mode)) return true;
        return false;
    } else {
        return false;
    }
}

#ifdef TEMP_DISABLE_MAGIC
#undef BUILD_MAGIC
#endif

bool file_is_audio_file(const char *filename) {
    #ifndef BUILD_MAGIC
        char *s = strdup(filename);
        free(s);
        return true;
    #else
        magic_t cookie = magic_open(MAGIC_MIME);
        if (cookie == NULL) {
            printf("Failed to initialize magic");
            return false;
        }

        if (magic_load(cookie, NULL) != 0) {
            printf("Error: magic_load failed: %s\n", magic_error(cookie));
            magic_close(cookie);
            return false;
        }
        const char *type = magic_file(cookie, filename);
        if (type == NULL) {
            printf("Error: magic_file failed on %s: %s\n", filename, magic_error(cookie));
            magic_close(cookie);
            return false;
        }
        bool is_audio = false;
        if (strncmp("audio/wav", type, 9) == 0) {
            is_audio = true;
        } else if (strncmp("audio/flac", type, 10) == 0) {
            is_audio = true;
        } else if (strncmp("audio/mpeg", type, 10) == 0) {
            is_audio = true;
        } else if (strncmp("audio/wave", type, 10) == 0) {
            is_audio = true;
        } else if (strncmp("audio/x-wav", type, 11) == 0) {
            is_audio = true;
        } else if (strncmp("audio/x-flac", type, 12) == 0) {
            is_audio = true;
        } else if (strncmp("audio/mp3", type, 9) == 0) {
            is_audio = true;
        } else if (strncmp("audio/x-mpeg", type, 12) == 0) {
            is_audio = true;
        } else if (strncmp("audio/mpeg3", type, 11) == 0) {
            is_audio = true;
        } else if (strncmp("audio/x-mp3", type, 11) == 0) {
            is_audio = true;
        }
        magic_close(cookie);
        return is_audio;
    #endif
}

#ifndef BUILD_DBUS
struct dbus_player dp = {.can_quit = 1,
                         .can_raise = 0,
                         .has_track_list = 0,
                         .track_id = 0,
                         .identity = "dplay",
                         .playback_status = "Stopped",
                         .rate = 1.0f,
                         .min_rate = 1.0f,
                         .max_rate = 1.0f,
                         .volume = 1.0f,
                         .position = 0,
                         .can_go_next = 1,
                         .can_go_previous = 1,
                         .can_play = 1,
                         .can_pause = 1,
                         .can_seek = 0,
                         .can_control = 1,
                         .title = "Unknown",
                         .artist = "Unknown",
                         .length_us = 0,
                        };

struct dbus_data *dbus_init() {
  return NULL;
}

void dbus_deinit(struct dbus_data *busdata) {
    free(busdata);
    return;
}
#endif

#ifdef LIBC_HAS_NOT_STRCASESTR

char *strcasestr(const char *h, const char *n)
{
	size_t l = strlen(n);
	for (; *h; h++) if (!strncasecmp(h, n, l)) return (char *)h;
	return 0;
}

#endif