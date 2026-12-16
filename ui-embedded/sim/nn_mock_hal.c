#include "nn_mock_hal.h"

#include <string.h>

typedef struct {
    nn_model_id_t id;
    nn_model_id_t icon;
    nn_model_id_t primary_id;
    nn_model_localized_text_t name;
    nn_model_localized_text_t device_name;
    float reading;
    bool humidity;
} seed_t;

static const seed_t seeds[] = {
    { "server-room", "dns", "server-room.temp", { "Server room", u8"Ph\u00F2ng m\u00E1y ch\u1EE7" },
      { "Temperature", u8"Nhi\u1EC7t \u0111\u1ED9" }, 24.0f, false },
    { "meeting-a", "groups", "meeting-a.humidity", { "Meeting room A", u8"Ph\u00F2ng h\u1ECDp A" },
      { "Humidity", u8"\u0110\u1ED9 \u1EA9m" }, 55.0f, true },
    { "ahu-2", "air", "ahu-2.supply", { "Air handling unit 2", u8"M\u00E1y x\u1EED l\u00FD kh\u00F4ng kh\u00ED 2" },
      { "Supply air", u8"Gi\u00F3 c\u1EA5p" }, 18.0f, false },
    { "lobby", "door_front", "lobby.temp", { "Lobby", u8"S\u1EA3nh" }, { "Temperature", u8"Nhi\u1EC7t \u0111\u1ED9" }, 23.0f, false },
    { "office-3", "desk", "office-3.temp", { "Office floor 3", u8"V\u0103n ph\u00F2ng t\u1EA7ng 3" },
      { "Temperature", u8"Nhi\u1EC7t \u0111\u1ED9" }, 24.0f, false },
    { "warehouse", "warehouse", "warehouse.temp", { "Warehouse", "Kho" },
      { "Temperature", u8"Nhi\u1EC7t \u0111\u1ED9" }, 19.0f, false },
};

bool nn_mock_hal_emit(nn_mock_hal_t *mock, nn_hal_event_t event)
{
    if(mock->count == NN_MOCK_QUEUE_CAPACITY) return false;
    mock->queue[(mock->head + mock->count++) % NN_MOCK_QUEUE_CAPACITY] = event;
    return true;
}

bool nn_mock_hal_snapshot(nn_mock_hal_t *mock, uint32_t request_id)
{
    if(mock->configuration == NN_MOCK_CONFIG_HOLD) return true;
    if(mock->configuration == NN_MOCK_CONFIG_ERROR) return nn_mock_hal_emit(mock, (nn_hal_event_t){
        .kind = NN_HAL_SNAPSHOT_ERROR, .data.snapshot_error = { request_id, mock->now.at },
    });
    return nn_mock_hal_emit(mock, (nn_hal_event_t){ .kind = NN_HAL_SNAPSHOT, .data.snapshot = {
        request_id, { NN_MODEL_SNAPSHOT_VERSION, mock->areas,
                      mock->configuration == NN_MOCK_CONFIG_EMPTY ? 0 : NN_MOCK_HOME_AREAS },
    }});
}

static nn_model_device_t *find_device(nn_mock_hal_t *mock, nn_model_id_t id)
{
    for(size_t i = 0; i < sizeof(mock->devices) / sizeof(mock->devices[0]); i++) {
        if(strcmp(mock->devices[i].id, id) == 0) return &mock->devices[i];
    }
    return NULL;
}

static bool result(nn_mock_hal_t *mock, const nn_model_command_t *command, nn_model_command_state_t state,
                   nn_model_reported_t report)
{
    return nn_mock_hal_emit(mock, (nn_hal_event_t){ .kind = NN_HAL_COMMAND_RESULT, .data.result = {
        .type = NN_MODEL_COMMAND_RESULT_TYPE, .command_id = command->id, .device_id = command->device_id,
        .at = mock->now.at, .state = state, .reported = report,
    }});
}

static bool commands(nn_mock_hal_t *mock, const nn_model_command_t *command)
{
    if(!command->id || !command->device_id || mock->pending.id) return false;
    nn_model_device_t *device = find_device(mock, command->device_id);
    if(!device) return false;
    mock->commands++;
    if(!device->available) return result(mock, command, NN_MODEL_COMMAND_STATE_OFFLINE, device->reported);
    const nn_model_desired_t *desired = &command->desired;
    if(!desired->has_power || desired->has_setpoint || desired->has_mode || desired->has_fan || desired->has_level ||
       !device->reported.has_controls || !device->reported.controls.has_power)
        return result(mock, command, NN_MODEL_COMMAND_STATE_ERROR, device->reported);
    if(!result(mock, command, NN_MODEL_COMMAND_STATE_PENDING, device->reported)) return false;
    mock->pending = *command;
    const bool timeout = !mock->link_up || mock->outcome == NN_MODEL_COMMAND_STATE_TIMEOUT;
    mock->pending_outcome = timeout ? NN_MODEL_COMMAND_STATE_TIMEOUT : mock->outcome;
    mock->command_started = mock->now.at;
    mock->command_due = mock->now.at + (timeout ? 2700 : 900);
    return true;
}

static bool send(void *context, const nn_hal_request_t *request)
{
    nn_mock_hal_t *mock = context;
    switch(request->kind) {
        case NN_HAL_REQUEST_SNAPSHOT:
            mock->requests++;
            mock->last_request_id = request->data.snapshot_id;
            return nn_mock_hal_snapshot(mock, request->data.snapshot_id);
        case NN_HAL_SEND_COMMAND:
            return commands(mock, &request->data.command);
        case NN_HAL_SEND_ACKNOWLEDGMENT:
            mock->acknowledgments++;
            return true;
        default:
            return false;
    }
}

static bool receive(void *context, nn_hal_event_t *event)
{
    nn_mock_hal_t *mock = context;
    if(!mock->count) return false;
    *event = mock->queue[mock->head];
    mock->head = (mock->head + 1) % NN_MOCK_QUEUE_CAPACITY;
    mock->count--;
    return true;
}

static void flush(void *context, const nn_hal_flush_t *update)
{
    nn_mock_hal_t *mock = context;
    if(!mock->frame || update->x < 0 || update->y < 0 || update->width <= 0 || update->height <= 0 ||
       update->width > mock->width - update->x || update->height > mock->height - update->y) return;
    for(int32_t y = 0; y < update->height; y++) {
        const size_t position = (size_t)(update->y + y) * (size_t)mock->width + (size_t)update->x;
        memcpy(&mock->frame[position], update->rgb565 + (size_t)y * update->stride_bytes,
               (size_t)update->width * sizeof(*mock->frame));
    }
}

static bool touch(void *context, nn_hal_touch_t *sample)
{
    *sample = ((nn_mock_hal_t *)context)->touch;
    return true;
}

static void backlight(void *context, uint8_t level)
{
    ((nn_mock_hal_t *)context)->brightness = level;
}

static nn_hal_wall_time_t wall_clock(void *context)
{
    return ((nn_mock_hal_t *)context)->now;
}

void nn_mock_hal_reset_transport(nn_mock_hal_t *mock)
{
    mock->now = (nn_hal_wall_time_t){ .at = NN_MOCK_START };
    mock->configuration = NN_MOCK_CONFIG_READY;
    mock->outcome = NN_MODEL_COMMAND_STATE_ACK;
    mock->link_up = true;
    mock->head = mock->count = 0;
    mock->commands = mock->acknowledgments = mock->requests = mock->last_request_id = 0;
    mock->pending = (nn_model_command_t){0};
    for(size_t i = 0; i < NN_MOCK_HOME_AREAS; i++) {
        const seed_t *seed = &seeds[i];
        mock->devices[i] = (nn_model_device_t){ .id = seed->primary_id, .kind = NN_MODEL_DEVICE_KIND_SENSOR,
            .name = seed->device_name, .icon = seed->humidity ? "humidity_percentage" : "thermostat", .available = true,
            .reported = { .at = mock->now.at, .has_reading = true, .reading = {
                .has_temperature = !seed->humidity, .temperature = seed->reading,
                .has_humidity = seed->humidity, .humidity = seed->reading,
            }},
        };
        mock->areas[i] = (nn_model_area_t){ seed->id, seed->name, seed->icon, seed->primary_id, &mock->devices[i], 1 };
    }
    mock->devices[NN_MOCK_HOME_AREAS] = (nn_model_device_t){
        .id = "warehouse.fan", .name = { "Exhaust fan", u8"Qu\u1EA1t h\u00FAt" }, .icon = "mode_fan",
        .kind = NN_MODEL_DEVICE_KIND_RELAY, .available = true,
        .reported = { .at = mock->now.at, .has_controls = true, .controls = { .has_power = true }},
    };
    mock->areas[NN_MOCK_HOME_AREAS - 1].devices_count = 2;
}

void nn_mock_hal_init(nn_mock_hal_t *mock, uint16_t *frame, int32_t width, int32_t height)
{
    *mock = (nn_mock_hal_t){ .frame = frame, .width = width, .height = height, .brightness = 70, .hal = {
        .context = mock, .flush = flush, .touch = touch, .backlight = backlight, .wall_clock = wall_clock,
        .send = send, .receive = receive,
    }};
    nn_mock_hal_reset_transport(mock);
}

void nn_mock_hal_advance(nn_mock_hal_t *mock, uint32_t elapsed)
{
    mock->now.at += elapsed;
    if(!mock->pending.id || mock->now.at < mock->command_due || mock->count + 2 > NN_MOCK_QUEUE_CAPACITY) return;
    nn_model_device_t *device = find_device(mock, mock->pending.device_id);
    if(!mock->link_up && mock->pending_outcome != NN_MODEL_COMMAND_STATE_TIMEOUT) {
        mock->pending_outcome = NN_MODEL_COMMAND_STATE_TIMEOUT;
        mock->command_due = mock->command_started + 2700;
        if(mock->now.at < mock->command_due) return;
    }
    const nn_model_command_state_t state = mock->pending_outcome;
    if(state == NN_MODEL_COMMAND_STATE_ACK) {
        device->reported.at = mock->now.at;
        device->reported.controls.power = mock->pending.desired.power;
        nn_mock_hal_emit(mock, (nn_hal_event_t){ .kind = NN_HAL_DEVICE_REPORT, .data.report = {
            NN_MODEL_DEVICE_REPORT_TYPE, device->id, device->reported,
        }});
    }
    result(mock, &mock->pending, state, device->reported);
    mock->pending = (nn_model_command_t){0};
}

bool nn_mock_hal_link(nn_mock_hal_t *mock, bool available)
{
    mock->link_up = available;
    return nn_mock_hal_emit(mock, (nn_hal_event_t){ .kind = NN_HAL_AVAILABILITY, .data.availability = {
        .type = NN_MODEL_AVAILABILITY_EVENT_TYPE, .at = mock->now.at, .available = available,
    }});
}

bool nn_mock_hal_humidity(nn_mock_hal_t *mock, bool raised)
{
    if(mock->count + 2 > NN_MOCK_QUEUE_CAPACITY) return false;
    nn_model_device_t *device = &mock->devices[1];
    device->reported.reading.humidity = raised ? 72.0f : 55.0f;
    device->reported.at = mock->now.at;
    nn_mock_hal_emit(mock, (nn_hal_event_t){ .kind = NN_HAL_DEVICE_REPORT, .data.report = {
        NN_MODEL_DEVICE_REPORT_TYPE, device->id, device->reported,
    }});
    return nn_mock_hal_emit(mock, (nn_hal_event_t){ .kind = NN_HAL_ALARM, .data.alarm = {
        .type = NN_MODEL_ALARM_EVENT_TYPE, .kind = raised ? NN_MODEL_ALARM_KIND_RAISE : NN_MODEL_ALARM_KIND_CLEAR,
        .has_id = true, .id = "meeting-a.humidity-high", .at = mock->now.at, .has_title = true,
        .title = { "High humidity", u8"\u0110\u1ED9 \u1EA9m cao" }, .has_source = true, .source = mock->areas[1].name,
        .has_level = true, .level = NN_MODEL_ALARM_LEVEL_WARNING, .has_area_id = true, .area_id = mock->areas[1].id,
        .has_device_id = true, .device_id = device->id,
    }});
}
