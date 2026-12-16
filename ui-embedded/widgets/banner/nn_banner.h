#ifndef NN_BANNER_H
#define NN_BANNER_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NN_BANNER_STATUS_INFO,
    NN_BANNER_STATUS_WARNING,
    NN_BANNER_STATUS_CRITICAL,
    NN_BANNER_STATUS_COUNT,
} nn_banner_status_t;

typedef struct {
    nn_banner_status_t status;
    const char * icon;
    const char * title;
    const char * meta;
    const char * action;
    lv_event_cb_t on_action;
    void * context;
} nn_banner_config_t;

/** Creates a persistent row in its parent's layout. Only the optional action takes input. */
lv_obj_t * nn_banner_create(lv_obj_t * parent, const nn_banner_config_t * config);
void nn_banner_set_status(lv_obj_t * banner, nn_banner_status_t status, const char * glyph);

#ifdef __cplusplus
}
#endif
#endif
