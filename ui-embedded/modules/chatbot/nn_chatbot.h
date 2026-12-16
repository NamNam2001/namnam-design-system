/* Display model for clock/weather, voice and provisioning. No LVGL dependency.
 * Call nn_chat_app_event and nn_chat_app_poll only from the LVGL/UI task.
 * All non-message strings are immutable, valid for the session. See README.md. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define NN_CHAT_LINES 12
#define NN_CHAT_BYTES 384

typedef enum { NN_CHAT_HOME, NN_CHAT_CHAT, NN_CHAT_SETTINGS, NN_CHAT_SETUP } nn_chat_route_t;
typedef enum { NN_CHAT_OFFLINE, NN_CHAT_RECONNECTING, NN_CHAT_CONNECTED } nn_chat_link_t;
typedef enum { NN_CHAT_NORMAL, NN_CHAT_ACTIVATING, NN_CHAT_UPGRADING } nn_chat_operation_t;
typedef enum {
    NN_CHAT_IDLE,
    NN_CHAT_CONNECTING,
    NN_CHAT_LISTENING,
    NN_CHAT_THINKING,
    NN_CHAT_SPEAKING,
    NN_CHAT_RETRY,
    NN_CHAT_FATAL
} nn_chat_voice_t;
typedef enum { NN_CHAT_LOADING, NN_CHAT_UNAVAILABLE, NN_CHAT_FRESH, NN_CHAT_STALE } nn_chat_source_t;
typedef enum {
    NN_CHAT_CLEAR,
    NN_CHAT_PARTLY,
    NN_CHAT_CLOUD,
    NN_CHAT_RAIN,
    NN_CHAT_STORM,
    NN_CHAT_FOG,
    NN_CHAT_SNOW,
    NN_CHAT_UNKNOWN,
    NN_CHAT_CLEAR_NIGHT,
    NN_CHAT_HEAVY_RAIN,
} nn_chat_sky_t;
typedef enum {
    NN_CHAT_START,
    NN_CHAT_WAIT,
    NN_CHAT_JOIN,
    NN_CHAT_WRITE,
    NN_CHAT_SUCCESS,
    NN_CHAT_FAILURE,
    NN_CHAT_TEARDOWN,
    NN_CHAT_CANCELED
} nn_chat_phase_t;
typedef enum { NN_CHAT_FAILED, NN_CHAT_PASSWORD, NN_CHAT_TIMEOUT, NN_CHAT_STORAGE } nn_chat_reason_t;
typedef enum { NN_CHAT_VOLUME, NN_CHAT_LANGUAGE, NN_CHAT_STOP, NN_CHAT_BEGIN, NN_CHAT_CANCEL } nn_chat_intent_t;
typedef struct {
    uint32_t id, session, turn;
    nn_chat_intent_t kind;
    int value; /* volume percent, vi flag, or Bluetooth flag for begin */
} nn_chat_request_t;
typedef struct {
    nn_chat_source_t state;
    uint32_t date; /* local YYYYMMDD */
    unsigned day, month, year;
    bool leap;
    uint64_t last_sync_ms;
} nn_chat_lunar_t;
typedef struct {
    nn_chat_source_t state;
    nn_chat_sky_t sky;
    uint32_t date;
    int current, low, high; /* tenths of Celsius, INT_MIN for missing */
    uint64_t updated_ms;
    /* When present, the reducer projects Open-Meteo current weather into sky. */
    bool has_wmo;
    bool is_day;
    int16_t wmo_code;
} nn_chat_weather_t;
typedef struct {
    uint32_t id;
    nn_chat_phase_t phase;
    nn_chat_reason_t reason;
    bool bluetooth, cancelable, switchable, joined, saved;
    int percent; /* -1 if indeterminate */
    const char *payload, *ssid, *url, *app, *device;
} nn_chat_setup_t;
typedef struct {
    uint32_t id, rev;
    bool assistant, final, incomplete;
    char text[NN_CHAT_BYTES + 1];
} nn_chat_line_t;
typedef struct {
    uint32_t id, at;
    int desired;
} nn_chat_pending_t;
typedef struct {
    nn_chat_route_t route, origin;
    nn_chat_link_t wifi;
    bool online, confirm, first, vi, language_ready, volume_ready, metadata, save_error, stop_error;
    nn_chat_operation_t operation;
    const char *ssid, *saved, *model, *version;
    int volume, min, max, step;
    nn_chat_lunar_t lunar;
    nn_chat_weather_t weather;
    nn_chat_setup_t setup;
    nn_chat_pending_t pending[3];
    uint32_t seq, last, idle_ms, request_ms;
    nn_chat_voice_t voice;
    uint32_t session, turn, closed, last_message, count;
    nn_chat_line_t lines[NN_CHAT_LINES];
} nn_chatbot_t;

typedef enum {
    NN_CHAT_NETWORK,
    NN_CHAT_OPERATION,
    NN_CHAT_CLOCK,
    NN_CHAT_WEATHER,
    NN_CHAT_ABOUT,
    NN_CHAT_NAV,
    NN_CHAT_ACTIVITY,
    NN_CHAT_PHASE,
    NN_CHAT_MESSAGE,
    NN_CHAT_RESULT,
    NN_CHAT_REPORT,
    NN_CHAT_SAVE,
    NN_CHAT_INTERRUPT,
    NN_CHAT_ASK,
    NN_CHAT_DECLINE,
    NN_CHAT_CONFIRM,
    NN_CHAT_FIRST,
    NN_CHAT_METHOD,
    NN_CHAT_AGAIN,
    NN_CHAT_BACK,
    NN_CHAT_PROVISION,
    NN_CHAT_CONTINUE,
    NN_CHAT_TICK
} nn_chat_event_kind_t;
typedef struct {
    nn_chat_event_kind_t kind;
    union {
        struct {
            nn_chat_link_t wifi;
            bool online;
            const char *ssid, *saved;
        } network;
        nn_chat_operation_t operation;
        nn_chat_lunar_t lunar;
        nn_chat_weather_t weather;
        struct {
            const char *model, *version;
        } about;
        nn_chat_route_t route;
        struct {
            uint32_t session, turn;
            nn_chat_voice_t voice;
        } phase;
        struct {
            uint32_t session, turn, id, rev;
            bool assistant, final;
            const char *text;
        } message;
        struct {
            nn_chat_intent_t key;
            int value, min, max, step;
        } preference;
        struct {
            uint32_t id;
            bool ok;
            int value;
        } result;
        nn_chat_setup_t setup;
    } data;
} nn_chat_event_t;

/* dst holds NN_CHAT_BYTES + 1 bytes. NULL text is treated as an empty string. */
void nn_chat_text(char *dst, const char *text);
void nn_chat_init(nn_chatbot_t *s, bool vi, uint32_t idle_ms, uint32_t request_ms);
bool nn_chat_active(const nn_chatbot_t *s);
bool nn_chat_available(const nn_chatbot_t *s);
bool nn_chat_locked(const nn_chatbot_t *s);
bool nn_chat_can_cancel(const nn_chatbot_t *s);
/* A nonzero request ID is an intent to dispatch. Other events only update state. */
nn_chat_request_t nn_chat_reduce(nn_chatbot_t *s, const nn_chat_event_t *e, uint32_t now);
