#include "nn_app_shell.h"

#include <string.h>

static const nn_model_alarm_event_t connection_warning = {
    .type = NN_MODEL_ALARM_EVENT_TYPE, .kind = NN_MODEL_ALARM_KIND_RAISE,
    .has_id = true, .id = NN_APP_CONNECTION_ALARM_ID,
    .has_level = true, .level = NN_MODEL_ALARM_LEVEL_WARNING,
    .has_title = true, .title = { "Panel offline: controls are locked",
        u8"B\u1EA3ng \u0111i\u1EC1u khi\u1EC3n m\u1EA5t k\u1EBFt n\u1ED1i: c\u00E1c \u0111i\u1EC1u khi\u1EC3n b\u1ECB kho\u00E1" },
    .has_source = true, .source = { "Network", u8"M\u1EA1ng" },
};

void nn_app_shell_init(nn_app_shell_t *state, nn_alarm_condition_t *storage, size_t capacity)
{
    memset(state, 0, sizeof(*state));
    nn_alarm_center_init(&state->center, storage, capacity);
}

static nn_alarm_change_t reduce_alarm(nn_alarm_center_t *center, const nn_model_alarm_event_t *alarm)
{
    if(alarm->kind == NN_MODEL_ALARM_KIND_INFO) return nn_alarm_center_reduce(center, alarm);
    if(!alarm->has_id || !alarm->id || strcmp(alarm->id, NN_APP_CONNECTION_ALARM_ID) == 0) return NN_ALARM_UNCHANGED;
    if(alarm->kind == NN_MODEL_ALARM_KIND_RAISE && !nn_alarm_center_find(center, alarm->id)) {
        const size_t reserved = nn_alarm_center_find(center, NN_APP_CONNECTION_ALARM_ID) ? 0 : 1;
        if(center->capacity - center->count <= reserved) return NN_ALARM_FULL;
    }
    return nn_alarm_center_reduce(center, alarm);
}

nn_alarm_change_t nn_app_shell_reduce(nn_app_shell_t *state, const nn_shell_event_t *event)
{
    if(event->kind == NN_SHELL_ALARM) {
        if(event->data.alarm.at > state->clock) state->clock = event->data.alarm.at;
        return reduce_alarm(&state->center, &event->data.alarm);
    }
    if(event->kind == NN_SHELL_NAVIGATE) {
        if((unsigned)event->data.destination >= NN_SHELL_DESTINATIONS) return NN_ALARM_UNCHANGED;
        state->screen = event->data.destination;
        return NN_ALARM_APPLIED;
    }
    if(event->kind != NN_SHELL_LINK && event->kind != NN_SHELL_TICK) return NN_ALARM_UNCHANGED;
    const nn_model_availability_event_t *link = event->kind == NN_SHELL_LINK ? &event->data.link : NULL;
    if(link && link->has_device_id) return NN_ALARM_UNCHANGED;
    const nn_model_timestamp_t at = link ? link->at : event->data.tick;
    if(at > state->clock) state->clock = at;
    const bool was_offline = state->connection.phase == NN_CONNECTION_OFFLINE;
    state->connection = nn_connection_reduce(state->connection, link, at);
    const bool offline = state->connection.phase == NN_CONNECTION_OFFLINE;
    if(was_offline == offline) return NN_ALARM_APPLIED;

    nn_model_alarm_event_t alarm = connection_warning;
    if(offline) alarm.at = state->connection.down_at + NN_CONNECTION_OFFLINE_MS;
    else {
        alarm.kind = NN_MODEL_ALARM_KIND_CLEAR;
        alarm.at = at;
    }
    return nn_alarm_center_reduce(&state->center, &alarm);
}

nn_shell_view_t nn_app_shell_view(const nn_app_shell_t *state)
{
    return (nn_shell_view_t){ nn_alarm_center_view(&state->center), nn_connection_view(state->connection),
                              state->clock, state->screen };
}

nn_shell_device_view_t nn_app_shell_device_view(nn_connection_view_t connection, const nn_model_device_t *device,
                                               const nn_model_command_t *pending, const nn_model_command_result_t *result)
{
    nn_shell_device_view_t view = { .reported = &device->reported, .locked = connection.locked || !device->available };
    if(result && strcmp(result->device_id, device->id) == 0 && (!pending || strcmp(result->command_id, pending->id) == 0)) {
        view.has_command = true;
        view.command = result->state;
        if(result->state != NN_MODEL_COMMAND_STATE_PENDING && result->reported.at >= view.reported->at)
            view.reported = &result->reported;
    }
    view.power = view.reported->has_controls && view.reported->controls.has_power && view.reported->controls.power;
    if(pending && !view.locked && (!view.has_command || view.command == NN_MODEL_COMMAND_STATE_PENDING) &&
       strcmp(pending->device_id, device->id) == 0) {
        view.has_command = true;
        view.command = NN_MODEL_COMMAND_STATE_PENDING;
        view.locked = true;
        if(pending->desired.has_power) view.power = pending->desired.power;
    } else if(pending && view.locked && !view.has_command && strcmp(pending->device_id, device->id) == 0) {
        view.has_command = true;
        view.command = NN_MODEL_COMMAND_STATE_OFFLINE;
    }
    return view;
}
