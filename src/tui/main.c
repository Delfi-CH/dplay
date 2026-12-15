#include "../dplay.h"
struct song_data sd = {0};
pthread_t thread;
int nogui_index = 0;
bool nogui_play_next = false;
struct dbus_data *dbus = NULL;

extern struct dbus_player dp;

int main_nogui_tui(char *music_folder) {
    struct tb_event ev;
    int y = 0;
    tb_init();
    tb_printf(0, y++, TB_GREEN, 0, "dplay");
    tb_printf(0, y++, 0, 0, "press any key...");
    tb_present();

    tb_poll_event(&ev);
    tb_shutdown();
    return 0;
}