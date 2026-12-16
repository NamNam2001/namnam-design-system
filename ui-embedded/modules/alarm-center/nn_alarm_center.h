#ifndef NN_ALARM_CENTER_H
#define NN_ALARM_CENTER_H

#include "nn_model.h"

#define NN_ALARM_HISTORY_CAPACITY 50

typedef struct {
    nn_model_alarm_event_t record;
    bool active;
    bool unacked;
    nn_model_timestamp_t acked_at;
    nn_model_timestamp_t cleared_at;
} nn_alarm_condition_t;

typedef enum {
    NN_ALARM_LOG_RAISED,
    NN_ALARM_LOG_CLEARED,
    NN_ALARM_LOG_ACKNOWLEDGED,
    NN_ALARM_LOG_INFO,
} nn_alarm_log_kind_t;

typedef struct {
    nn_alarm_log_kind_t kind;
    nn_model_alarm_level_t level;
    nn_model_localized_text_t title;
    nn_model_localized_text_t source;
    nn_model_timestamp_t at;
} nn_alarm_log_t;

typedef struct {
    nn_alarm_condition_t *alarms;
    size_t capacity;
    size_t count;
    nn_alarm_log_t history[NN_ALARM_HISTORY_CAPACITY];
    size_t history_head;
    size_t history_count;
    uint64_t history_revision;
} nn_alarm_center_t;

typedef struct {
    const nn_alarm_condition_t *dialog;
    const nn_alarm_condition_t *banner;
    size_t waiting;
    size_t count;
    bool buzzer;
    nn_model_alarm_level_t highest;
} nn_alarm_view_t;

typedef enum {
    NN_ALARM_UNCHANGED,
    NN_ALARM_APPLIED,
    NN_ALARM_FULL,
} nn_alarm_change_t;

/* The caller owns storage and the model's borrowed strings, including those in history. */
void nn_alarm_center_init(nn_alarm_center_t *state, nn_alarm_condition_t *storage, size_t capacity);
/* Deterministic in-place reducer. On FULL no accepted condition is evicted. */
nn_alarm_change_t nn_alarm_center_reduce(nn_alarm_center_t *state, const nn_model_alarm_event_t *event);
nn_alarm_view_t nn_alarm_center_view(const nn_alarm_center_t *state);
const nn_alarm_log_t *nn_alarm_center_history(const nn_alarm_center_t *state, size_t newest_index);
const nn_alarm_condition_t *nn_alarm_center_find(const nn_alarm_center_t *state, nn_model_id_t id);
bool nn_alarm_center_show_toast(nn_alarm_view_t view, const nn_model_alarm_event_t *event);
#endif
