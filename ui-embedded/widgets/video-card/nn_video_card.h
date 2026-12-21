#pragma once
#include "nn_model.h"
#include "nn_ui.h"

lv_obj_t *nn_video_card_create(lv_obj_t *parent, int32_t width,
                              const nn_model_video_item_t *item, const lv_image_dsc_t *image, bool vi);
void nn_video_card_duration(char *buffer, size_t size, uint64_t ms);
