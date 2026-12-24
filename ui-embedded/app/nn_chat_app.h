#pragma once
#include "nn_caro_app.h"
#include "nn_chatbot.h"
#include "nn_game_pad.h"
#include "nn_hal.h"
#include "nn_media_app.h"
#include "nn_ui.h"

typedef struct nn_chat_app nn_chat_app_t;
/* Optional ordered registry of visible built-in destinations. No reserved slots. */
typedef enum {
    NN_CHAT_APP_CHAT, NN_CHAT_APP_SETTINGS, NN_CHAT_APP_WIFI, NN_CHAT_APP_CALENDAR,
    NN_CHAT_APP_CLOCK, NN_CHAT_APP_CONTROLS, NN_CHAT_APP_VOLUME, NN_CHAT_APP_BRIGHTNESS,
    NN_CHAT_APP_MUTE, NN_CHAT_APP_YOUTUBE, NN_CHAT_APP_TV, NN_CHAT_APP_GAMES,
    NN_CHAT_APP_GAME, NN_CHAT_APP_COUNT
} nn_chat_app_id_t;
/* A game that the host runs beside LVGL. All calls belong to the LVGL task.
 *
 * Tap: open. The host checks whether the game can start. If not, it calls nn_chat_app_game_failed and the display stays as
 * it is. If so: nn_chat_app_game_show, nn_chat_app_game_keys, nn_chat_app_game_picture for each look, one refresh, and then it
 * may stop LVGL. While the game runs, nn_chat_app_poll and nn_chat_app_event may still be called. They draw nothing.
 * The host leaves the game when a conversation, a system operation or a cast starts, and before it loads another screen.
 * At the end LVGL runs again and the host calls nn_chat_app_game_hide. */
typedef struct {
    void *ctx;
    bool vi; /* The keys and the messages. The tile says Game in both languages. */
    /* Every tap on the tile while the game is not shown. Ignore it while a start is in progress. The host may answer inside. */
    void (*open)(void *ctx);
} nn_chat_game_config_t;
typedef enum {
    NN_CHAT_GAME_NO_MEMORY,
    NN_CHAT_GAME_BUSY,    /* An update or a restart is in progress. */
    NN_CHAT_GAME_NO_FILE, /* Missing or damaged. */
    NN_CHAT_GAME_STOPPED, /* Ended by itself, also after it was played. */
    NN_CHAT_GAME_FAILURE_COUNT
} nn_chat_game_failure_t;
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
    /* Copied at create. NN_CHAT_APP_GAMES requires it, and the default launcher then has Caro after the media apps. */
    const nn_caro_config_t *caro;
    /* Copied at create, open is required. NN_CHAT_APP_GAME requires it, and the default launcher then ends with Game.
     * The tile stays hidden until nn_chat_app_set_game_available. */
    const nn_chat_game_config_t *game;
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
/* Shows or hides the Game tile. False at create. Nothing happens without config.game, as with all of these. */
void nn_chat_app_set_game_available(nn_chat_app_t *app, bool available);
/* Says in one message why there is no game. Hides the game first if it is shown. While another screen is active, the
 * message waits until this one is back. */
void nn_chat_app_game_failed(nn_chat_app_t *app, nn_chat_game_failure_t reason);
/* Covers the display with the game screen at once, without a transition. Media, Caro and the quick controls close. False
 * changes nothing: no memory, another screen is active, a conversation, a question or the Wi-Fi setup is open, or the
 * panel is too small. */
bool nn_chat_app_game_show(nn_chat_app_t *app);
/* Valid until the game is hidden or the assistant screen unloads. NULL and 0 while it is not shown. */
const nn_game_pad_key_t *nn_chat_app_game_keys(const nn_chat_app_t *app, size_t *count);
/* Draws a key as large as its draw area: RGB565 in the byte order of LVGL, opaque, rows of width x 2 bytes. False when bytes is too
 * small, the key has no such look, LV_USE_SNAPSHOT is off, or LV_DRAW_BUF_STRIDE_ALIGN pads the rows. The display does not change. */
bool nn_chat_app_game_picture(nn_chat_app_t *app, nn_game_key_t key, nn_game_look_t look, uint16_t *pixels, size_t bytes);
/* Back to Home, which is redrawn whole at the next poll and refresh, or to a conversation or an operation that started
 * meanwhile. Media and Caro close. A finger that is still down presses nothing until it is lifted. Nothing happens if the
 * game is not shown. */
void nn_chat_app_game_hide(nn_chat_app_t *app);
/* Moves the player and open quick controls onto a video plane, or back with NULL. Use this instead of
 * nn_player_lvgl_set_plane, which it calls. Blend the areas of nn_player_lvgl_blocks: they include the quick
 * controls. The plane has no brightness control, because only the host could dim video. */
void nn_chat_app_set_plane(nn_chat_app_t *app, lv_obj_t *plane);
/* LVGL/UI task only. Restyles live objects using the current panel's token family. */
void nn_chat_apply_appearance(bool dark);
