#ifndef NN_ALARM_CENTER_LVGL_H
#define NN_ALARM_CENTER_LVGL_H

#include "nn_alarm_center.h"
#include "lvgl.h"
#include "nn_press.h"

typedef void (*nn_alarm_intent_t)(nn_model_id_t id, void *context);
typedef void (*nn_alarm_time_t)(char *text, size_t capacity, nn_model_timestamp_t at, void *context);

typedef struct {
    lv_obj_t *owner;
    lv_obj_t *banner_slot;
    lv_obj_t *history_slot;
    nn_alarm_intent_t acknowledge;
    lv_event_cb_t open_alarms;
    nn_alarm_time_t format_time;
    void *context;
} nn_alarm_slots_t;

typedef struct {
    nn_alarm_slots_t slots;
    lv_obj_t *dialog;
    lv_obj_t *toast;
    lv_obj_t *banner;
    nn_alarm_condition_t dialog_snapshot;
    nn_alarm_condition_t banner_snapshot;
    size_t waiting;
    size_t count;
    size_t banner_count;
    /* A finger is down, so the banner waits. The timer lives only until it is painted or deleted. */
    lv_timer_t *banner_late;
    nn_press_hold_t hold;
    const nn_alarm_center_t *state; /* Of the last render, for the timer. */
    uint64_t history_revision;
    bool vi;
    bool rendered;
} nn_alarm_renderer_t;

/* Slot containers are dedicated. Renderer storage and the state must outlive the owner screen and its overlays. */
void nn_alarm_render(nn_alarm_renderer_t *ui, const nn_alarm_center_t *state,
                     const nn_model_alarm_event_t *event, bool vi);
#endif
