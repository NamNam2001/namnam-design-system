#ifndef NN_STATUS_DOT_H
#define NN_STATUS_DOT_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NN_STATUS_DOT_STATUS_OK,
    NN_STATUS_DOT_STATUS_WARNING,
    NN_STATUS_DOT_STATUS_CRITICAL,
    NN_STATUS_DOT_STATUS_INFO,
    NN_STATUS_DOT_STATUS_OFFLINE,
    NN_STATUS_DOT_STATUS_COUNT,
} nn_status_dot_status_t;

typedef enum {
    NN_STATUS_DOT_LAYOUT_INLINE,
    NN_STATUS_DOT_LAYOUT_WRAP,
} nn_status_dot_layout_t;

lv_obj_t * nn_status_dot_create(lv_obj_t * parent, nn_status_dot_layout_t layout);
/** Supply localized words. An empty label uses the English fallback for this status. */
void nn_status_dot_set_status(lv_obj_t * row, nn_status_dot_status_t status, const char * label);

#ifdef __cplusplus
}
#endif
#endif
