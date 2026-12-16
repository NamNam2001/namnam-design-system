#ifndef NN_PANEL_APP_H
#define NN_PANEL_APP_H

#include "nn_app_shell_lvgl.h"
#include "nn_home.h"

typedef struct nn_panel_app nn_panel_app_t;
typedef void (*nn_panel_destination_t)(nn_shell_destination_t destination, void *context);

typedef struct {
    bool vi;
    /* Caller-sized storage for AlarmCenter, including one slot reserved for the link warning. */
    nn_alarm_condition_t *alarms;
    size_t alarm_capacity;
    nn_home_area_intent_t open_area;
    nn_panel_destination_t open_destination;
    void *context;
} nn_panel_config_t;

/* Initialize nn_ui first. The app owns its layout and is released with screen. The HAL and alarm
 * storage outlive screen. Event polling, callbacks and LVGL run on the same thread. */
nn_panel_app_t *nn_panel_app_create(lv_obj_t *screen, const nn_hal_t *hal, const nn_panel_config_t *config);
/** Returns false if an alarm exceeded the supplied storage. The host can request a resync. */
bool nn_panel_app_poll(nn_panel_app_t *app, uint32_t monotonic_ms);
void nn_panel_app_enter_home(nn_panel_app_t *app);
void nn_panel_app_retry(nn_panel_app_t *app);
const nn_home_t *nn_panel_app_home(const nn_panel_app_t *app);
const nn_shell_renderer_t *nn_panel_app_shell(const nn_panel_app_t *app);
#endif
