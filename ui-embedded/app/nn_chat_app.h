#pragma once
#include "nn_caro_app.h"
#include "nn_chatbot.h"
#include "nn_hal.h"
#include "nn_media_app.h"
#include "nn_ui.h"

typedef struct nn_chat_app nn_chat_app_t;
/* Optional ordered registry of visible built-in destinations. No reserved slots. */
typedef enum {
    NN_CHAT_APP_CHAT, NN_CHAT_APP_SETTINGS, NN_CHAT_APP_WIFI, NN_CHAT_APP_CALENDAR,
    NN_CHAT_APP_CLOCK, NN_CHAT_APP_CONTROLS, NN_CHAT_APP_VOLUME, NN_CHAT_APP_BRIGHTNESS,
    NN_CHAT_APP_MUTE, NN_CHAT_APP_YOUTUBE, NN_CHAT_APP_TV, NN_CHAT_APP_GAMES, NN_CHAT_APP_COUNT
} nn_chat_app_id_t;
typedef struct {
    bool vi; /* Simulator locale. ESP builds always use English chrome. */
    uint32_t idle_ms, request_ms;
    void *context;
    /* Copy requests into the product queue. A false return means immediate refusal. */
    bool (*send)(void *context, const nn_chat_request_t *request);
    bool no_saved_wifi; /* true at boot starts a scan during create, before the first poll */
    const char *server_url; /* copied at create, use the saved or factory endpoint */
    const char *assistant_name; /* UTF-8, at most NN_CHAT_ASSISTANT_NAME_BYTES bytes; default Assistant */
    /* NULL selects the default launcher. Otherwise copy the unique IDs at create. */
    const nn_chat_app_id_t *apps;
    unsigned app_count;
    /* Media destinations require the app HAL adapter. */
    const nn_media_config_t *media;
    /* Copied at create. NN_CHAT_APP_GAMES requires it, and the default launcher then ends with Games. */
    const nn_caro_config_t *caro;
} nn_chat_config_t;

/* Host owns the screen, HAL and session text. Deleting the screen releases the app. */
nn_chat_app_t *nn_chat_app_create(lv_obj_t *screen, const nn_hal_t *hal, const nn_chat_config_t *config);
/* Call nn_chat_app_event and nn_chat_app_poll only from the LVGL/UI task. */
void nn_chat_app_event(nn_chat_app_t *app, const nn_chat_event_t *event, uint32_t now);
void nn_chat_app_poll(nn_chat_app_t *app, uint32_t now);
const nn_chatbot_t *nn_chat_app_state(const nn_chat_app_t *app);
/* NULL without a media adapter. The media app covers the chatbot screens. It leaves when a conversation or a
 * system operation starts, or when an event navigates. */
nn_media_app_t *nn_chat_app_media(nn_chat_app_t *app);
/* NULL without a Caro adapter. Covers the chatbot screens and leaves by the same rules as the media app. */
nn_caro_app_t *nn_chat_app_caro(nn_chat_app_t *app);
/* Moves the player and open quick controls onto a video plane, or back with NULL. Use this instead of
 * nn_player_lvgl_set_plane, which it calls. Blend the areas of nn_player_lvgl_blocks: they include the quick
 * controls. The plane has no brightness control, because only the host could dim video. */
void nn_chat_app_set_plane(nn_chat_app_t *app, lv_obj_t *plane);
/* LVGL/UI task only. Restyles live objects using the current panel's token family. */
void nn_chat_apply_appearance(bool dark);
