#pragma once
#include "nn_chat_app.h"
#include "nn_chat_copy.h"
#include "nn_chat_gesture.h"
#include "nn_press.h"

typedef struct {
    nn_chat_app_t *app;
    nn_chat_event_kind_t event;
    unsigned index;
} nn_chat_action_t;

struct nn_chat_app {
    nn_chatbot_t model;
    const nn_hal_t *hal;
    nn_chat_config_t config;
    char assistant_name[NN_CHAT_ASSISTANT_NAME_BYTES + 1];
    lv_obj_t *screen, *bar, *page, *dialog, *log, *preferences, *preview, *time, *field;
    lv_obj_t *controls[NN_CHAT_TICK + 1];
    uint32_t now, day, session;
    int16_t offset;
    char hm[8];
    bool dirty, messages, theme_dirty, network_dirty, stop_toast_shown, place_toast;
    bool behind; /* The screen below the media app or the game is out of date. */
    lv_obj_t *footer, *toast;
    lv_obj_t *shade, *panel_time, *month_grid, *network_list;
    lv_obj_t *panel_slider[2], *panel_readout[2];
    lv_obj_t *theme_group, *theme_detail, *theme_tile;
    lv_obj_t *wifi_row, *wifi_note, *wifi_saved, *voice_dot, *header_network;
    lv_obj_t *panel_wifi, *panel_voice, *panel_mute, *panel_toggle;
    lv_obj_t *panel_saving[2], *panel_volume_icon;
    lv_indev_t *pointer, *plane_pointer;
    lv_obj_t *plane; /* Holds the player and the quick controls while video has the panel. */
    nn_chat_gesture_t gesture;
    bool suppress_click, dragging;
    nn_press_hold_t hold;
    nn_chat_action_t actions[24];
    unsigned action_count;
    nn_chat_app_id_t apps[NN_CHAT_APP_COUNT];
    nn_media_app_t *media;
    nn_caro_app_t *caro;
    struct {
        nn_chat_game_config_t config; /* Without open there is no Game. */
        bool available;
        bool failed; /* The user was on another screen and has not been told yet. */
        nn_chat_game_failure_t failure;
        nn_game_pad_t *pad; /* While the game is shown. */
    } game;
    nn_model_media_device_t media_device; /* What the media app and the game know. */
    bool video_brightness;
    int32_t saved_log, saved_prefs;
    bool saved_tail, showing_apps;
    nn_chat_month_t dates;
    uint32_t dates_key;
    nn_chat_lunar_t today;
    uint32_t ids[NN_CHAT_LINES], revs[NN_CHAT_LINES];
};
typedef nn_chat_app_t app_t;
enum { NN_CHAT_APPS_PER_PAGE = 8 };

static inline const char *tr(const app_t *a, bot_key_t k) { return bot_copy[k][a->model.vi]; }
void nn_chat_footer(app_t *a);
void nn_chat_launcher(app_t *a);
unsigned nn_chat_app_count(const app_t *a); /* The visible ones. */
void nn_chat_uncover(app_t *a); /* Closes media and Caro. */
void nn_chat_game_launch(app_t *a);
void nn_chat_game_release(app_t *a);
void nn_chat_game_poll(app_t *a);
void nn_chat_panel(app_t *a);
void nn_chat_panel_close(app_t *a);
void nn_chat_panel_refresh(app_t *a);
void nn_chat_desk_refresh_network(app_t *a);
const char *nn_chat_theme_label(app_t *a, nn_chat_theme_t mode);
void nn_chat_refresh_theme(app_t *a);
void nn_chat_attach_pointer(app_t *a);
void nn_chat_detach_pointer(app_t *a);
void nn_chat_detach_plane(app_t *a);
void nn_chat_month_header(app_t *a, uint32_t ym, const char *title);
void nn_chat_controls_tap(uint32_t id, void *context);
void nn_chat_update_voice_dot(app_t *a, lv_obj_t *dot);
lv_obj_t *nn_chat_voice_dot(app_t *a, lv_obj_t *parent);
