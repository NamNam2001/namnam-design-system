#ifndef NN_APP_SHELL_LVGL_H
#define NN_APP_SHELL_LVGL_H

#include "nn_app_shell.h"
#include "nn_alarm_center_lvgl.h"

typedef void (*nn_shell_select_t)(nn_shell_destination_t screen, bool reselected, void *context);
typedef nn_model_timestamp_t (*nn_shell_now_t)(void *context);
typedef void (*nn_shell_clock_t)(char *text, size_t capacity, nn_model_timestamp_t at, bool vi, void *context);
typedef void (*nn_shell_changed_t)(nn_shell_view_t view, void *context);
typedef bool (*nn_shell_send_ack_t)(const nn_model_alarm_event_t *event, void *context);

typedef struct {
    lv_obj_t *owner;
    lv_obj_t *bar_slot;
    lv_obj_t *rail_slot;
    lv_obj_t *banner_slot;
    lv_obj_t *history_slot;
    lv_obj_t *connection_dot;
    nn_shell_select_t select;
    nn_shell_now_t now;
    nn_shell_clock_t clock_text;
    nn_alarm_time_t alarm_time_text;
    nn_shell_changed_t changed;
    nn_shell_send_ack_t send_ack;
    void *context;
} nn_shell_slots_t;

typedef struct {
    nn_app_shell_t *state;
    nn_shell_slots_t slots;
    nn_alarm_renderer_t alarm;
    lv_obj_t *bar;
    lv_obj_t *rail;
    bool vi;
    bool rail_localized;
} nn_shell_renderer_t;

/* The screen owns the slots, renderer storage and state. All optional slots may be NULL. */
void nn_app_shell_bind(nn_shell_renderer_t *ui, nn_app_shell_t *state, const nn_shell_slots_t *slots);
void nn_app_shell_render(nn_shell_renderer_t *ui, const nn_model_alarm_event_t *event);
nn_alarm_change_t nn_app_shell_dispatch(nn_shell_renderer_t *ui, const nn_shell_event_t *event);
/* Rebuilds accepted events without toast effects. Returns FULL if storage could not hold an event. */
nn_alarm_change_t nn_app_shell_replay(nn_shell_renderer_t *ui, const nn_shell_event_t *events, size_t count);
#endif
