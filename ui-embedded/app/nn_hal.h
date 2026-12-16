#ifndef NN_HAL_H
#define NN_HAL_H

#include "nn_model.h"

typedef struct {
    int32_t x, y;
    bool pressed;
} nn_hal_touch_t;

typedef struct {
    int32_t x, y, width, height;
    size_t stride_bytes;
    const uint8_t *rgb565;
} nn_hal_flush_t;

typedef struct {
    nn_model_timestamp_t at;
    /* Offset from UTC at this instant, including any daylight saving adjustment. */
    int16_t utc_offset_minutes;
} nn_hal_wall_time_t;

typedef enum {
    NN_HAL_REQUEST_SNAPSHOT,
    NN_HAL_SEND_COMMAND,
    NN_HAL_SEND_ACKNOWLEDGMENT,
} nn_hal_request_kind_t;

typedef struct {
    nn_hal_request_kind_t kind;
    union {
        uint32_t snapshot_id;
        nn_model_command_t command;
        nn_model_alarm_event_t acknowledgment;
    } data;
} nn_hal_request_t;

typedef enum {
    NN_HAL_SNAPSHOT,
    NN_HAL_SNAPSHOT_ERROR,
    NN_HAL_DEVICE_REPORT,
    NN_HAL_AVAILABILITY,
    NN_HAL_COMMAND_RESULT,
    NN_HAL_ALARM,
} nn_hal_event_kind_t;

typedef struct {
    nn_hal_event_kind_t kind;
    union {
        struct { uint32_t request_id; nn_model_snapshot_t record; } snapshot;
        struct { uint32_t request_id; nn_model_timestamp_t at; } snapshot_error;
        nn_model_device_report_t report;
        nn_model_availability_event_t availability;
        nn_model_command_result_t result;
        nn_model_alarm_event_t alarm;
    } data;
} nn_hal_event_t;

typedef struct {
    void *context;
    /* Synchronous: consume or copy the rectangle before returning. Coordinates are native panel pixels.
     * Pixels are CPU-endian RGB565. Stride is the distance between the supplied rows, in bytes. */
    void (*flush)(void *context, const nn_hal_flush_t *update);
    /* Latest single pointer position, already mapped to display coordinates. False means no sample. */
    bool (*touch)(void *context, nn_hal_touch_t *sample);
    /* Normalized percentage in [0, 100]. */
    void (*backlight)(void *context, uint8_t percent);
    nn_hal_wall_time_t (*wall_clock)(void *context);
    /* Nonblocking transport. False means refused. Consume/copy the request before returning. */
    bool (*send)(void *context, const nn_hal_request_t *request);
    /* Poll one ordered event. Arrays are valid until the next poll. Model text and IDs are immutable
     * and valid for the app session, including while held in the alarm history. */
    bool (*receive)(void *context, nn_hal_event_t *event);
} nn_hal_t;

void nn_hal_set_backlight(const nn_hal_t *hal, uint8_t percent);
#endif
