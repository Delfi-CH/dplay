// libc
#include "dplay.h"
#include <stdbool.h>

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
void shuffle(char **array, size_t n)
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

void usage(char **argv) {
    #if defined(BUILD_GUI) && defined(BUILD_NOGUI)
        printf("Usage: %s <music dirctory> [-n,--nogui] [-h,--help] [-c,--config <config file>]\n", argv[0]);
    #else
        printf("Usage: %s <music dirctory> [-h,--help] [-c,--config <config file>]\n", argv[0]);
    #endif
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