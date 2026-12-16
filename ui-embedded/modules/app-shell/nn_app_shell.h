#ifndef NN_APP_SHELL_H
#define NN_APP_SHELL_H

#include "nn_alarm_center.h"
#include "nn_connection.h"

#define NN_APP_CONNECTION_ALARM_ID "panel.connection"

typedef enum {
    NN_SHELL_HOME,
    NN_SHELL_ALARMS,
    NN_SHELL_DEVICES,
    NN_SHELL_SETTINGS,
    NN_SHELL_DESTINATIONS,
} nn_shell_destination_t;

typedef enum {
    NN_SHELL_ALARM,
    NN_SHELL_LINK,
    NN_SHELL_TICK,
    NN_SHELL_NAVIGATE,
} nn_shell_event_kind_t;

typedef struct {
    nn_shell_event_kind_t kind;
    union {
        nn_model_alarm_event_t alarm;
        nn_model_availability_event_t link;
        nn_model_timestamp_t tick;
        nn_shell_destination_t destination;
    } data;
} nn_shell_event_t;

typedef struct {
    nn_alarm_center_t center;
    nn_connection_t connection;
    nn_model_timestamp_t clock;
    nn_shell_destination_t screen;
} nn_app_shell_t;

typedef struct {
    nn_alarm_view_t alarms;
    nn_connection_view_t connection;
    nn_model_timestamp_t clock;
    nn_shell_destination_t screen;
} nn_shell_view_t;

typedef struct {
    const nn_model_reported_t *reported;
    bool locked;
    bool power;
    bool has_command;
    nn_model_command_state_t command;
} nn_shell_device_view_t;

/* Supply at least one slot. The shell reserves one slot for its own connection warning. */
void nn_app_shell_init(nn_app_shell_t *state, nn_alarm_condition_t *storage, size_t capacity);
nn_alarm_change_t nn_app_shell_reduce(nn_app_shell_t *state, const nn_shell_event_t *event);
nn_shell_view_t nn_app_shell_view(const nn_app_shell_t *state);
/* Pending and result must already be correlated by the caller. This only projects the visible control and reading. */
nn_shell_device_view_t nn_app_shell_device_view(nn_connection_view_t connection, const nn_model_device_t *device,
                                               const nn_model_command_t *pending, const nn_model_command_result_t *result);
#endif
