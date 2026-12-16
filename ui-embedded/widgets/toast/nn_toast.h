#ifndef NN_TOAST_H
#define NN_TOAST_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NN_TOAST_DEFAULT_DURATION UINT32_MAX

typedef enum {
    NN_TOAST_STATUS_INFO,
    NN_TOAST_STATUS_ERROR,
    NN_TOAST_STATUS_COUNT,
} nn_toast_status_t;

typedef struct {
    nn_toast_status_t status;
    const char * icon;
    const char * text;
    uint32_t duration; /* Milliseconds, 0 for explicit dismissal, or NN_TOAST_DEFAULT_DURATION. */
} nn_toast_config_t;

/** Renders the same surface in flow for specimens. It has no timer and takes no input. */
lv_obj_t * nn_toast_create_inline(lv_obj_t * parent, const nn_toast_config_t * config);
/** Shows one toast on the display's top layer. NULL owner uses the active screen. */
lv_obj_t * nn_toast_show(lv_obj_t * owner, const nn_toast_config_t * config);
/** Starts the exit fade of the default display's current toast. */
void nn_toast_dismiss(void);
bool nn_toast_is_open(void);
void nn_toast_set_status(lv_obj_t * toast, nn_toast_status_t status);

#ifdef __cplusplus
}
#endif
#endif
