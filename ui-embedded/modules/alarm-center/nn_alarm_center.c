#include "nn_alarm_center.h"

#include <string.h>

void nn_alarm_center_init(nn_alarm_center_t *state, nn_alarm_condition_t *storage, size_t capacity)
{
    memset(state, 0, sizeof(*state));
    state->alarms = storage;
    state->capacity = capacity;
}

const nn_alarm_condition_t *nn_alarm_center_find(const nn_alarm_center_t *state, nn_model_id_t id)
{
    if(!id) return NULL;
    for(size_t i = 0; i < state->count; i++) {
        if(strcmp(state->alarms[i].record.id, id) == 0) return &state->alarms[i];
    }
    return NULL;
}

static void log_event(nn_alarm_center_t *state, nn_alarm_log_kind_t kind,
                      const nn_model_alarm_event_t *record, nn_model_timestamp_t at)
{
    state->history[state->history_head] = (nn_alarm_log_t){
        .kind = kind, .level = record->has_level ? record->level : NN_MODEL_ALARM_LEVEL_WARNING, .title = record->title,
        .source = record->has_source ? record->source : (nn_model_localized_text_t){0}, .at = at,
    };
    state->history_head = (state->history_head + 1) % NN_ALARM_HISTORY_CAPACITY;
    state->history_revision++;
    if(state->history_count < NN_ALARM_HISTORY_CAPACITY) state->history_count++;
}

static void remove_condition(nn_alarm_center_t *state, nn_alarm_condition_t *condition)
{
    const size_t remaining = state->count - (size_t)(condition - state->alarms) - 1;
    memmove(condition, condition + 1, remaining * sizeof(*condition));
    state->count--;
}

static void refresh_details(nn_model_alarm_event_t *record, const nn_model_alarm_event_t *event)
{
    record->title = event->title;
    if(event->has_body) record->body = event->body;
    if(event->has_source) record->source = event->source;
    record->has_body = event->has_body;
    record->has_source = event->has_source;
    if(event->has_area_id) { record->has_area_id = true; record->area_id = event->area_id; }
    if(event->has_device_id) { record->has_device_id = true; record->device_id = event->device_id; }
    if(event->has_status) { record->has_status = true; record->status = event->status; }
    if(event->has_icon) { record->has_icon = true; record->icon = event->icon; }
}

nn_alarm_change_t nn_alarm_center_reduce(nn_alarm_center_t *state, const nn_model_alarm_event_t *event)
{
    if(event->kind == NN_MODEL_ALARM_KIND_INFO) {
        log_event(state, NN_ALARM_LOG_INFO, event, event->at);
        return NN_ALARM_APPLIED;
    }
    if(!event->has_id || !event->id) return NN_ALARM_UNCHANGED;
    const nn_alarm_condition_t *found = nn_alarm_center_find(state, event->id);
    nn_alarm_condition_t *alarm = found ? &state->alarms[found - state->alarms] : NULL;
    switch(event->kind) {
        case NN_MODEL_ALARM_KIND_RAISE:
            if(!alarm) {
                if(state->count == state->capacity) return NN_ALARM_FULL;
                alarm = &state->alarms[state->count++];
                *alarm = (nn_alarm_condition_t){
                    .record = *event, .active = true, .unacked = event->level == NN_MODEL_ALARM_LEVEL_CRITICAL,
                };
                log_event(state, NN_ALARM_LOG_RAISED, &alarm->record, event->at);
            } else {
                refresh_details(&alarm->record, event);
                if(!alarm->active) log_event(state, NN_ALARM_LOG_RAISED, &alarm->record, event->at);
                alarm->active = true;
                alarm->cleared_at = 0;
            }
            break;
        case NN_MODEL_ALARM_KIND_CLEAR:
            if(!alarm || !alarm->active) return NN_ALARM_UNCHANGED;
            log_event(state, NN_ALARM_LOG_CLEARED, &alarm->record, event->at);
            if(alarm->unacked) {
                alarm->active = false;
                alarm->cleared_at = event->at;
            } else remove_condition(state, alarm);
            break;
        case NN_MODEL_ALARM_KIND_ACKNOWLEDGE:
            if(!alarm || !alarm->unacked) return NN_ALARM_UNCHANGED;
            log_event(state, NN_ALARM_LOG_ACKNOWLEDGED, &alarm->record, event->at);
            if(alarm->active) {
                alarm->unacked = false;
                alarm->acked_at = event->at;
            } else remove_condition(state, alarm);
            break;
        default:
            return NN_ALARM_UNCHANGED;
    }
    return NN_ALARM_APPLIED;
}

nn_alarm_view_t nn_alarm_center_view(const nn_alarm_center_t *state)
{
    nn_alarm_view_t view = { .count = state->count, .highest = NN_MODEL_ALARM_LEVEL_WARNING };
    for(size_t i = 0; i < state->count; i++) {
        const nn_alarm_condition_t *alarm = &state->alarms[i];
        if(alarm->record.level == NN_MODEL_ALARM_LEVEL_CRITICAL) view.highest = alarm->record.level;
        if(alarm->unacked) {
            if(view.waiting++ == 0) view.dialog = alarm;
        } else if(alarm->active && (!view.banner || alarm->record.level >= view.banner->record.level)) {
            view.banner = alarm;
        }
    }
    view.buzzer = view.waiting > 0;
    return view;
}

const nn_alarm_log_t *nn_alarm_center_history(const nn_alarm_center_t *state, size_t newest_index)
{
    if(newest_index >= state->history_count) return NULL;
    return &state->history[(state->history_head + NN_ALARM_HISTORY_CAPACITY - 1 - newest_index) % NN_ALARM_HISTORY_CAPACITY];
}

bool nn_alarm_center_show_toast(nn_alarm_view_t view, const nn_model_alarm_event_t *event)
{
    return event && event->kind == NN_MODEL_ALARM_KIND_INFO && !view.dialog;
}
