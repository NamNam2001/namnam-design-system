#ifndef NN_STATUS_BAR_H
#define NN_STATUS_BAR_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NN_STATUS_BAR_STATUS_NEUTRAL,
    NN_STATUS_BAR_STATUS_INFO,
    NN_STATUS_BAR_STATUS_WARNING,
    NN_STATUS_BAR_STATUS_CRITICAL,
    NN_STATUS_BAR_STATUS_COUNT,
} nn_status_bar_status_t;

typedef void (*nn_status_bar_tap_t)(uint32_t id, void * context);

typedef struct {
    uint32_t id;        /* Unique within the bar, stable across updates. */
    const char * icon;  /* Glyph from the configured icon font. */
    const char * label; /* Short localized words or a count. */
    nn_status_bar_status_t status;
    nn_status_bar_tap_t on_tap; /* NULL for a read-only indicator. */
    void * context;
    bool disabled;
} nn_status_bar_item_t;

lv_obj_t * nn_status_bar_create(lv_obj_t * parent);
void nn_status_bar_set_time(lv_obj_t * bar, const char * time);
/** Copies display text and keeps the LVGL item and its focus when its ID stays. */
void nn_status_bar_set_items(lv_obj_t * bar, const nn_status_bar_item_t * items, size_t count);

#ifdef __cplusplus
}
#endif
#endif
