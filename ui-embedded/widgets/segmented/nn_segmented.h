#pragma once
#include "nn_ui.h"
typedef enum { NN_SEGMENTED_WIDTH_AUTO, NN_SEGMENTED_WIDTH_FILL } nn_segmented_width_t;
lv_obj_t *nn_segmented_create(lv_obj_t *parent, nn_segmented_width_t width);
/* Observe LV_EVENT_CLICKED on the returned option. The caller owns selection. */
lv_obj_t *nn_segmented_add(lv_obj_t *group, const char *label, const char *icon);
void nn_segmented_select(lv_obj_t *group, int32_t index, bool pending);
