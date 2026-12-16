#ifndef NN_MOCK_HAL_H
#define NN_MOCK_HAL_H

#include "nn_hal.h"

#define NN_MOCK_START UINT64_C(1794839400000)
enum { NN_MOCK_QUEUE_CAPACITY = 24, NN_MOCK_HOME_AREAS = 6 };

typedef enum { NN_MOCK_CONFIG_READY, NN_MOCK_CONFIG_HOLD, NN_MOCK_CONFIG_EMPTY, NN_MOCK_CONFIG_ERROR } nn_mock_config_t;

typedef struct {
    nn_hal_t hal;
    uint16_t *frame;
    int32_t width, height;
    nn_hal_touch_t touch;
    uint8_t brightness;
    nn_hal_wall_time_t now;
    nn_mock_config_t configuration;
    bool link_up;
    nn_model_area_t areas[NN_MOCK_HOME_AREAS];
    nn_model_device_t devices[NN_MOCK_HOME_AREAS + 1];
    nn_hal_event_t queue[NN_MOCK_QUEUE_CAPACITY];
    size_t head, count;
    unsigned requests, commands, acknowledgments;
    uint32_t last_request_id;
    nn_model_command_t pending;
    nn_model_command_state_t outcome;
    nn_model_command_state_t pending_outcome;
    nn_model_timestamp_t command_started;
    nn_model_timestamp_t command_due;
} nn_mock_hal_t;

void nn_mock_hal_init(nn_mock_hal_t *mock, uint16_t *frame, int32_t width, int32_t height);
void nn_mock_hal_reset_transport(nn_mock_hal_t *mock);
bool nn_mock_hal_emit(nn_mock_hal_t *mock, nn_hal_event_t event);
bool nn_mock_hal_snapshot(nn_mock_hal_t *mock, uint32_t request_id);
void nn_mock_hal_advance(nn_mock_hal_t *mock, uint32_t elapsed);
bool nn_mock_hal_link(nn_mock_hal_t *mock, bool available);
bool nn_mock_hal_humidity(nn_mock_hal_t *mock, bool raised);
#endif
