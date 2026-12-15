#include "../../dplay.h"
#ifdef BUILD_GTK 

#include <gtk/gtk.h>

#endif

struct song_data sd = {0};
pthread_t thread;
int nogui_index = 0;
bool nogui_play_next = false;
struct dbus_data *dbus = NULL;

static void print_hello(GtkWidget *widget, gpointer data) {
    g_print("Hello, world\n");
}

static void activate(GtkApplication *app, gpointer user_data) {
    GtkWidget *window;
    GtkWidget *button;

    window = gtk_application_window_new (app);
    gtk_window_set_title (GTK_WINDOW (window), "Hello");
    gtk_window_set_default_size (GTK_WINDOW (window), 200, 200);

    button = gtk_button_new_with_label ("Hello World");
    gtk_widget_set_halign(button, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(button, GTK_ALIGN_CENTER);
    g_signal_connect (button, "clicked", G_CALLBACK (print_hello), NULL);
    gtk_window_set_child (GTK_WINDOW (window), button);

    gtk_window_present (GTK_WINDOW (window));
}

int main_gtk(int argc, char **argv) {
    GtkApplication *app;
    int status;

    app = gtk_application_new ("dev.delfi.dplay-gtk", G_APPLICATION_HANDLES_OPEN);
    g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);    
    status = g_application_run (G_APPLICATION (app), argc, argv);
    g_object_unref (app);

    return status;
} 