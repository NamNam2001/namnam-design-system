#pragma once
#include "nn_model.h"
#include "nn_ui.h"

lv_obj_t *nn_channel_tile_create(lv_obj_t *parent, int32_t width,
                                const nn_model_channel_t *item, const lv_image_dsc_t *image,
                                bool last_watched, bool vi);
void nn_channel_tile_set_last_watched(lv_obj_t *tile, bool last_watched, bool vi);
