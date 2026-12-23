/* Generated from design/contracts/panel-data.schema.json by tools/contracts/check.mjs.
 * Schema SHA-256: c0ae920a7613bcecda03f30ad51312c68b69c96ec46e5607101f448cca39ee78
 * Text and array storage are borrowed. Optional fields are read only when has_* is true.
 * Adapters enforce schema bounds and cross-field rules before handing records to consumers. */
#ifndef NN_MODEL_H
#define NN_MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef const char *nn_model_id_t;

typedef uint64_t nn_model_timestamp_t;

typedef struct {
    const char *en;
    const char *vi;
} nn_model_localized_text_t;

typedef enum {
    NN_MODEL_DEVICE_KIND_HVAC,
    NN_MODEL_DEVICE_KIND_LIGHT,
    NN_MODEL_DEVICE_KIND_RELAY,
    NN_MODEL_DEVICE_KIND_SENSOR,
} nn_model_device_kind_t;

typedef enum {
    NN_MODEL_HVAC_MODE_AUTO,
    NN_MODEL_HVAC_MODE_COOL,
    NN_MODEL_HVAC_MODE_HEAT,
    NN_MODEL_HVAC_MODE_DRY,
    NN_MODEL_HVAC_MODE_FAN,
} nn_model_hvac_mode_t;

typedef enum {
    NN_MODEL_FAN_MODE_AUTO,
    NN_MODEL_FAN_MODE_LOW,
    NN_MODEL_FAN_MODE_MEDIUM,
    NN_MODEL_FAN_MODE_HIGH,
} nn_model_fan_mode_t;

typedef enum {
    NN_MODEL_COMMAND_STATE_PENDING,
    NN_MODEL_COMMAND_STATE_ACK,
    NN_MODEL_COMMAND_STATE_ERROR,
    NN_MODEL_COMMAND_STATE_TIMEOUT,
    NN_MODEL_COMMAND_STATE_OFFLINE,
} nn_model_command_state_t;

typedef enum {
    NN_MODEL_ALARM_KIND_RAISE,
    NN_MODEL_ALARM_KIND_CLEAR,
    NN_MODEL_ALARM_KIND_ACKNOWLEDGE,
    NN_MODEL_ALARM_KIND_INFO,
} nn_model_alarm_kind_t;

typedef enum {
    NN_MODEL_ALARM_LEVEL_WARNING,
    NN_MODEL_ALARM_LEVEL_CRITICAL,
} nn_model_alarm_level_t;

typedef struct {
    bool has_temperature;
    float temperature;
    bool has_humidity;
    float humidity;
    bool has_co2;
    float co2;
    bool has_text;
    nn_model_localized_text_t text;
} nn_model_reading_t;

typedef struct {
    bool has_power;
    bool power;
    bool has_mode;
    nn_model_hvac_mode_t mode;
    bool has_fan;
    nn_model_fan_mode_t fan;
    bool has_setpoint;
    float setpoint;
    bool has_level;
    float level;
} nn_model_controls_t;

typedef struct {
    bool has_power;
    bool power;
    bool has_mode;
    nn_model_hvac_mode_t mode;
    bool has_fan;
    nn_model_fan_mode_t fan;
    bool has_setpoint;
    float setpoint;
    bool has_level;
    float level;
} nn_model_desired_t;

typedef struct {
    nn_model_timestamp_t at;
    bool has_controls;
    nn_model_controls_t controls;
    bool has_reading;
    nn_model_reading_t reading;
} nn_model_reported_t;

typedef struct {
    nn_model_id_t id;
    nn_model_localized_text_t name;
    nn_model_id_t icon;
    nn_model_device_kind_t kind;
    bool available;
    nn_model_reported_t reported;
} nn_model_device_t;

typedef struct {
    nn_model_id_t id;
    nn_model_localized_text_t name;
    nn_model_id_t icon;
    nn_model_id_t primary_device_id;
    const nn_model_device_t *devices;
    size_t devices_count;
} nn_model_area_t;

#define NN_MODEL_SNAPSHOT_VERSION 1
typedef struct {
    uint64_t version;
    const nn_model_area_t *areas;
    size_t areas_count;
} nn_model_snapshot_t;

typedef struct {
    nn_model_id_t id;
    nn_model_id_t device_id;
    nn_model_timestamp_t at;
    nn_model_desired_t desired;
} nn_model_command_t;

#define NN_MODEL_COMMAND_RESULT_TYPE "commandResult"
typedef struct {
    const char *type;
    nn_model_id_t command_id;
    nn_model_id_t device_id;
    nn_model_timestamp_t at;
    nn_model_command_state_t state;
    nn_model_reported_t reported;
} nn_model_command_result_t;

#define NN_MODEL_DEVICE_REPORT_TYPE "report"
typedef struct {
    const char *type;
    nn_model_id_t device_id;
    nn_model_reported_t reported;
} nn_model_device_report_t;

#define NN_MODEL_AVAILABILITY_EVENT_TYPE "availability"
typedef struct {
    const char *type;
    nn_model_timestamp_t at;
    bool available;
    bool has_device_id;
    nn_model_id_t device_id;
} nn_model_availability_event_t;

#define NN_MODEL_ALARM_EVENT_TYPE "alarm"
typedef struct {
    const char *type;
    nn_model_alarm_kind_t kind;
    nn_model_timestamp_t at;
    bool has_id;
    nn_model_id_t id;
    bool has_level;
    nn_model_alarm_level_t level;
    bool has_title;
    nn_model_localized_text_t title;
    bool has_body;
    nn_model_localized_text_t body;
    bool has_source;
    nn_model_localized_text_t source;
    bool has_status;
    nn_model_localized_text_t status;
    bool has_area_id;
    nn_model_id_t area_id;
    bool has_device_id;
    nn_model_id_t device_id;
    bool has_icon;
    nn_model_id_t icon;
} nn_model_alarm_event_t;

typedef enum {
    NN_MODEL_MEDIA_KIND_YT,
    NN_MODEL_MEDIA_KIND_TV,
} nn_model_media_kind_t;

typedef enum {
    NN_MODEL_PLAYER_STATE_OPENING,
    NN_MODEL_PLAYER_STATE_PLAYING,
    NN_MODEL_PLAYER_STATE_PAUSED,
    NN_MODEL_PLAYER_STATE_BUFFERING,
    NN_MODEL_PLAYER_STATE_SWITCHING,
    NN_MODEL_PLAYER_STATE_ENDED,
    NN_MODEL_PLAYER_STATE_ERROR,
} nn_model_player_state_t;

typedef const char *nn_model_image_handle_t;

typedef struct {
    const char *id;
    const char *title;
    const char *channel;
    bool has_duration_s;
    uint64_t duration_s;
    bool live;
    nn_model_image_handle_t thumb;
} nn_model_video_item_t;

typedef struct {
    const char *id;
    const char *name;
    const char *group;
    uint64_t number;
    nn_model_image_handle_t logo;
    bool has_now;
    const char *now;
    bool has_now_start_s;
    uint64_t now_start_s;
    bool has_now_end_s;
    uint64_t now_end_s;
} nn_model_channel_t;

typedef struct {
    const nn_model_video_item_t *items;
    size_t items_count;
} nn_model_video_feed_t;

typedef struct {
    const nn_model_channel_t *channels;
    size_t channels_count;
} nn_model_channel_catalog_t;

typedef struct {
    nn_model_media_kind_t kind;
    const char *id;
    nn_model_player_state_t state;
    uint64_t position_ms;
    bool has_duration_ms;
    uint64_t duration_ms;
    bool buffering;
    bool has_error_code;
    const char *error_code;
} nn_model_player_report_t;

typedef struct {
    int64_t x;
    int64_t y;
    uint64_t width;
    uint64_t height;
} nn_model_media_source_rect_t;

#define NN_MODEL_MEDIA_SEARCH_TYPE "MEDIA_SEARCH"
typedef struct {
    const char *type;
    const char *q;
} nn_model_media_search_t;

#define NN_MODEL_MEDIA_OPEN_TYPE "MEDIA_OPEN"
typedef struct {
    const char *type;
    nn_model_media_kind_t kind;
    const char *id;
    nn_model_media_source_rect_t source_rect;
} nn_model_media_open_t;

#define NN_MODEL_MEDIA_TOGGLE_PAUSE_TYPE "MEDIA_TOGGLE_PAUSE"
typedef struct {
    const char *type;
} nn_model_media_toggle_pause_t;

#define NN_MODEL_MEDIA_SEEK_TYPE "MEDIA_SEEK"
typedef struct {
    const char *type;
    uint64_t position_ms;
} nn_model_media_seek_t;

#define NN_MODEL_MEDIA_SEEK_REL_TYPE "MEDIA_SEEK_REL"
typedef struct {
    const char *type;
    int64_t delta_ms;
} nn_model_media_seek_rel_t;

#define NN_MODEL_MEDIA_CHANNEL_STEP_TYPE "MEDIA_CHANNEL_STEP"
typedef struct {
    const char *type;
    int64_t step;
} nn_model_media_channel_step_t;

#define NN_MODEL_MEDIA_CLOSE_TYPE "MEDIA_CLOSE"
typedef struct {
    const char *type;
} nn_model_media_close_t;

#define NN_MODEL_MEDIA_RETRY_TYPE "MEDIA_RETRY"
typedef struct {
    const char *type;
} nn_model_media_retry_t;

typedef struct {
    const char *title;
    uint64_t start_s;
    bool has_end_s;
    uint64_t end_s;
} nn_model_tv_programme_t;

typedef struct {
    const char *id;
    const nn_model_tv_programme_t *items;
    size_t items_count;
} nn_model_tv_schedule_t;

typedef struct {
    const char *const *favorites;
    size_t favorites_count;
    bool has_last_id;
    const char *last_id;
    uint64_t sleep_minutes;
    bool has_sleep_end_s;
    uint64_t sleep_end_s;
} nn_model_tv_state_t;

typedef struct {
    bool ready;
    uint64_t value;
    uint64_t min;
    uint64_t max;
    uint64_t step;
    bool pending;
} nn_model_media_level_t;

typedef struct {
    bool has_now_s;
    uint64_t now_s;
    int64_t utc_offset_minutes;
    bool online;
    nn_model_media_level_t volume;
    bool muted;
    nn_model_media_level_t brightness;
} nn_model_media_device_t;

#define NN_MODEL_MEDIA_TUNE_TYPE "MEDIA_TUNE"
typedef struct {
    const char *type;
    const char *id;
} nn_model_media_tune_t;

#define NN_MODEL_MEDIA_LAST_CHANNEL_TYPE "MEDIA_LAST_CHANNEL"
typedef struct {
    const char *type;
    const char *id;
} nn_model_media_last_channel_t;

#define NN_MODEL_MEDIA_FAVORITE_TYPE "MEDIA_FAVORITE"
typedef struct {
    const char *type;
    const char *id;
    bool favorite;
} nn_model_media_favorite_t;

#define NN_MODEL_MEDIA_VOLUME_TYPE "MEDIA_VOLUME"
typedef struct {
    const char *type;
    uint64_t value;
} nn_model_media_volume_t;

#define NN_MODEL_MEDIA_MUTE_TYPE "MEDIA_MUTE"
typedef struct {
    const char *type;
    bool muted;
} nn_model_media_mute_t;

#define NN_MODEL_MEDIA_BRIGHTNESS_TYPE "MEDIA_BRIGHTNESS"
typedef struct {
    const char *type;
    uint64_t value;
} nn_model_media_brightness_t;

#define NN_MODEL_MEDIA_SLEEP_TYPE "MEDIA_SLEEP"
typedef struct {
    const char *type;
    uint64_t minutes;
} nn_model_media_sleep_t;

#define NN_MODEL_MEDIA_SCHEDULE_TYPE "MEDIA_SCHEDULE"
typedef struct {
    const char *type;
    const char *id;
} nn_model_media_schedule_t;

#define NN_MODEL_MEDIA_QUICK_CONTROLS_TYPE "MEDIA_QUICK_CONTROLS"
typedef struct {
    const char *type;
} nn_model_media_quick_controls_t;

typedef struct {
    const char *id;
    const char *title;
} nn_model_video_topic_t;

typedef struct {
    const nn_model_video_topic_t *topics;
    size_t topics_count;
} nn_model_video_topics_t;

typedef struct {
    bool autoplay;
    bool previous;
    bool next;
} nn_model_video_state_t;

typedef enum {
    NN_MODEL_MEDIA_NOTICE_KIND_NONE,
    NN_MODEL_MEDIA_NOTICE_KIND_RESUMED,
    NN_MODEL_MEDIA_NOTICE_KIND_NEXT,
    NN_MODEL_MEDIA_NOTICE_KIND_STILL_WATCHING,
} nn_model_media_notice_kind_t;

typedef struct {
    nn_model_media_notice_kind_t kind;
    bool has_title;
    const char *title;
    uint64_t position_ms;
    uint64_t seconds;
} nn_model_media_notice_t;

#define NN_MODEL_MEDIA_TOPIC_TYPE "MEDIA_TOPIC"
typedef struct {
    const char *type;
    const char *topic;
} nn_model_media_topic_t;

#define NN_MODEL_MEDIA_VIDEO_STEP_TYPE "MEDIA_VIDEO_STEP"
typedef struct {
    const char *type;
    int64_t step;
} nn_model_media_video_step_t;

#define NN_MODEL_MEDIA_PLAY_TYPE "MEDIA_PLAY"
typedef struct {
    const char *type;
    const char *id;
} nn_model_media_play_t;

#define NN_MODEL_MEDIA_NEXT_LIST_TYPE "MEDIA_NEXT_LIST"
typedef struct {
    const char *type;
    const char *id;
} nn_model_media_next_list_t;

#define NN_MODEL_MEDIA_AUTOPLAY_TYPE "MEDIA_AUTOPLAY"
typedef struct {
    const char *type;
    bool on;
} nn_model_media_autoplay_t;

#define NN_MODEL_MEDIA_CANCEL_NEXT_TYPE "MEDIA_CANCEL_NEXT"
typedef struct {
    const char *type;
} nn_model_media_cancel_next_t;

#define NN_MODEL_MEDIA_STILL_WATCHING_TYPE "MEDIA_STILL_WATCHING"
typedef struct {
    const char *type;
} nn_model_media_still_watching_t;

#endif /* NN_MODEL_H */
