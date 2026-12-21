/* Generated from design/contracts/panel-data.schema.json by tools/contracts/check.mjs.
 * Schema SHA-256: 06825d17db97e72a3cc4fa97dc0e1e67c6241167adf63798f8b4c51129cc791f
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

#endif /* NN_MODEL_H */
