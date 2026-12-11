#include "dplay.h"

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

extern struct song_data sd;
extern pthread_t thread;
extern int nogui_index;
extern bool nogui_play_next;

#ifdef BUILD_DBUS
void dbus_emit_status(sd_bus *bus) {
  sd_bus_emit_properties_changed(bus, MPRIS_PATH, MPRIS_PLAYER,
                                 "PlaybackStatus", NULL);
}

void dbus_emit_metadata(sd_bus *bus) {
  sd_bus_emit_properties_changed(bus, MPRIS_PATH, MPRIS_PLAYER,
                                 "Metadata", "PlaybackStatus", NULL);
}

int dbus_noop(sd_bus_message *message, void *userdata, sd_bus_error *err) {
  return sd_bus_reply_method_return(message, "");
}

int dbus_play_pause(sd_bus_message *message, void *userdata,
                    sd_bus_error *err) {
  struct dbus_player *p = userdata;
  p->playback_status =
      strcmp(p->playback_status, "Playing") == 0 ? "Paused" : "Playing";
  dbus_emit_status(sd_bus_message_get_bus(message));
  pthread_mutex_lock(&sd.lock);
  sd.paused = !sd.paused;
  pthread_mutex_unlock(&sd.lock);
  return sd_bus_reply_method_return(message, "");
}

int dbus_play(sd_bus_message *message, void *userdata, sd_bus_error *err) {
  struct dbus_player *p = userdata;
  p->playback_status = "Playing";
  dbus_emit_status(sd_bus_message_get_bus(message));
  pthread_mutex_lock(&sd.lock);
  sd.paused = false;
  pthread_mutex_unlock(&sd.lock);
  return sd_bus_reply_method_return(message, "");
}

int dbus_pause(sd_bus_message *message, void *userdata, sd_bus_error *err) {
  struct dbus_player *p = userdata;
  p->playback_status = "Paused";
  dbus_emit_status(sd_bus_message_get_bus(message));
  pthread_mutex_lock(&sd.lock);
  sd.paused = true;
  pthread_mutex_unlock(&sd.lock);
  return sd_bus_reply_method_return(message, "");
}

int dbus_stop(sd_bus_message *message, void *userdata, sd_bus_error *err) {
  struct dbus_player *p = userdata;
  p->playback_status = "Stopped";
  dbus_emit_status(sd_bus_message_get_bus(message));
  pthread_mutex_lock(&sd.lock);
  sd.stop = true;
  pthread_mutex_unlock(&sd.lock);
  int rc = pthread_join(thread, NULL);
  assert(!rc);
  return sd_bus_reply_method_return(message, "");
}

int dbus_get_empty_as(sd_bus *bus, const char *path, const char *interface,
                      const char *property, sd_bus_message *reply,
                      void *userdata, sd_bus_error *err) {
  return sd_bus_message_append(reply, "as", 0);
}

int dbus_get_metadata(sd_bus *bus, const char *path, const char *interface,
                      const char *property, sd_bus_message *reply,
                      void *userdata, sd_bus_error *err) {
  struct dbus_player *p = userdata;
  int r = sd_bus_message_open_container(reply, 'a', "{sv}");
  if (r < 0)
    return r;
  char trackid[64];
  snprintf(trackid, sizeof trackid, "/org/dplay/track/%u", p->track_id);
  sd_bus_message_append(reply, "{sv}", "mpris:trackid", "o",
                        trackid);
  sd_bus_message_append(reply, "{sv}", "mpris:length", "x", p->length_us);
  sd_bus_message_append(reply, "{sv}", "xesam:title", "s", p->title);
  sd_bus_message_append(reply, "{sv}", "xesam:artist", "as", 1, p->artist);
  return sd_bus_message_close_container(reply);
}

int dbus_next(sd_bus_message *message, void *userdata, sd_bus_error *err) {
  dbus_emit_status(sd_bus_message_get_bus(message));
  nogui_play_next = true;
  pthread_mutex_lock(&sd.lock);
  sd.stop = true;
  pthread_mutex_unlock(&sd.lock);
  int rc = pthread_join(thread, NULL);
  assert(!rc);
  return sd_bus_reply_method_return(message, "");
}

int dbus_prev(sd_bus_message *message, void *userdata, sd_bus_error *err) {
  dbus_emit_status(sd_bus_message_get_bus(message));
  if (nogui_index -1 < 0) {
    return sd_bus_reply_method_return(message, "");
  } else {
    nogui_index -= 2;
    pthread_mutex_lock(&sd.lock);
    sd.stop = true;
    pthread_mutex_unlock(&sd.lock);
    int rc = pthread_join(thread, NULL);
    assert(!rc);
    return sd_bus_reply_method_return(message, "");
  }
  
}

static const sd_bus_vtable root_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("Raise", "", "", dbus_noop, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Quit", "", "", dbus_noop, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_PROPERTY("CanQuit", "b", NULL, DBUS_OFFSET(can_quit), DBUS_CHANGE),
    SD_BUS_PROPERTY("CanRaise", "b", NULL, DBUS_OFFSET(can_raise), DBUS_CHANGE),
    SD_BUS_PROPERTY("HasTrackList", "b", NULL, DBUS_OFFSET(has_track_list),
                    DBUS_CHANGE),
    SD_BUS_PROPERTY("Identity", "s", NULL, DBUS_OFFSET(identity), DBUS_CHANGE),
    SD_BUS_PROPERTY("SupportedUriSchemes", "as", dbus_get_empty_as, 0,
                    DBUS_CHANGE),
    SD_BUS_PROPERTY("SupportedMimeTypes", "as", dbus_get_empty_as, 0,
                    DBUS_CHANGE),
    SD_BUS_VTABLE_END};

static const sd_bus_vtable player_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("Next", "", "", dbus_next, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Previous", "", "", dbus_prev, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Pause", "", "", dbus_pause, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("PlayPause", "", "", dbus_play_pause,
                  SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Stop", "", "", dbus_stop, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Play", "", "", dbus_play, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Seek", "x", "", dbus_noop, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("SetPosition", "ox", "", dbus_noop,
                  SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("OpenUri", "s", "", dbus_noop, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_SIGNAL("Seeked", "x", 0),
    SD_BUS_PROPERTY("PlaybackStatus", "s", NULL, DBUS_OFFSET(playback_status),
                    DBUS_CHANGE),
    SD_BUS_PROPERTY("Rate", "d", NULL, DBUS_OFFSET(rate), DBUS_CHANGE),
    SD_BUS_PROPERTY("Metadata", "a{sv}", dbus_get_metadata, 0, DBUS_CHANGE),
    SD_BUS_PROPERTY("Volume", "d", NULL, DBUS_OFFSET(volume), DBUS_CHANGE),
    SD_BUS_PROPERTY("Position", "x", NULL, DBUS_OFFSET(position), 0),
    SD_BUS_PROPERTY("MinimumRate", "d", NULL, DBUS_OFFSET(min_rate),
                    DBUS_CHANGE),
    SD_BUS_PROPERTY("MaximumRate", "d", NULL, DBUS_OFFSET(max_rate),
                    DBUS_CHANGE),
    SD_BUS_PROPERTY("CanGoNext", "b", NULL, DBUS_OFFSET(can_go_next),
                    DBUS_CHANGE),
    SD_BUS_PROPERTY("CanGoPrevious", "b", NULL, DBUS_OFFSET(can_go_previous),
                    DBUS_CHANGE),
    SD_BUS_PROPERTY("CanPlay", "b", NULL, DBUS_OFFSET(can_play), DBUS_CHANGE),
    SD_BUS_PROPERTY("CanPause", "b", NULL, DBUS_OFFSET(can_pause), DBUS_CHANGE),
    SD_BUS_PROPERTY("CanSeek", "b", NULL, DBUS_OFFSET(can_seek), DBUS_CHANGE),
    SD_BUS_PROPERTY("CanControl", "b", NULL, DBUS_OFFSET(can_control),
                    SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_VTABLE_END};
#endif

struct dbus_data *dbus_init() {
#ifdef BUILD_DBUS
  struct dbus_data *busdata = calloc(1, sizeof(struct dbus_data));
  assert(busdata != NULL);
  sd_bus *bus = NULL;
  sd_bus_slot *s_root = NULL;
  sd_bus_slot *s_player = NULL;
  int rc = 0;
  rc = sd_bus_open_user(&bus);
  assert(rc == 0);

  rc = sd_bus_add_object_vtable(bus, &s_root, MPRIS_PATH, MPRIS_ROOT,
                                root_vtable, &dp);
  assert(rc == 0);
  rc = sd_bus_add_object_vtable(bus, &s_root, MPRIS_PATH, MPRIS_PLAYER,
                                player_vtable, &dp);
  assert(rc == 0);

  rc = sd_bus_request_name(bus, MPRIS_PLAYER_NAME, 0);
  assert(rc >= 0);
  busdata->bus = bus;
  busdata->s_root = s_root;
  busdata->s_player = s_player;
  return busdata;
#else
  return NULL;
#endif
}

void dbus_deinit(struct dbus_data *busdata) {
#ifdef BUILD_DBUS
  sd_bus_slot_unref(busdata->s_player);
  sd_bus_slot_unref(busdata->s_root);
  sd_bus_unref(busdata->bus);
  free(busdata);
#else
  return;
#endif
}