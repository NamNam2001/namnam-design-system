#ifndef NN_HOME_H
#define NN_HOME_H

#include "nn_app_shell.h"
#include "nn_hal.h"
#include "lvgl.h"

typedef enum { NN_HOME_LOADING, NN_HOME_READY, NN_HOME_EMPTY, NN_HOME_ERROR } nn_home_phase_t;
typedef void (*nn_home_area_intent_t)(nn_model_id_t id, void *context);

typedef struct {
    nn_model_id_t id;
    nn_model_id_t icon;
    nn_model_localized_text_t name;
    nn_model_device_t primary;
    nn_model_timestamp_t availability_at;
    lv_obj_t *card;
} nn_home_area_t;

typedef struct {
    lv_obj_t *root;
    lv_obj_t *message;
    lv_obj_t *title;
    lv_obj_t *body;
    lv_obj_t *retry;
    lv_obj_t *first_placeholder;
    nn_home_area_t *areas;
    size_t count;
    nn_home_phase_t phase;
    nn_model_timestamp_t last_try;
    nn_home_area_intent_t open_area;
    lv_event_cb_t retry_action;
    void *context;
    bool vi;
} nn_home_t;

/* The screen owns root. It frees model storage with nn_home_dispose after LVGL deletes its children. */
void nn_home_init(nn_home_t *home, lv_obj_t *root, nn_home_area_intent_t open_area, lv_event_cb_t retry, void *context, bool vi);
void nn_home_dispose(nn_home_t *home);
bool nn_home_snapshot(nn_home_t *home, const nn_model_snapshot_t *snapshot);
void nn_home_report(nn_home_t *home, const nn_model_device_report_t *event);
void nn_home_availability(nn_home_t *home, const nn_model_availability_event_t *event);
void nn_home_layout(nn_home_t *home, const nn_app_shell_t *shell, int16_t offset_minutes);
void nn_home_update(nn_home_t *home, const nn_app_shell_t *shell, int16_t offset_minutes);
void nn_home_hm(char *text, size_t capacity, nn_model_timestamp_t at, int16_t offset_minutes);
#endif
