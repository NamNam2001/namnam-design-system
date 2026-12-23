#pragma once
#include "nn_model.h"
#include "nn_ui.h"

lv_obj_t *nn_video_card_create(lv_obj_t *parent, int32_t width,
                              const nn_model_video_item_t *item, const lv_image_dsc_t *image, bool vi);
/* Another record in the same card. The picture stays as it is. Texts are copied. */
void nn_video_card_set(lv_obj_t *card, const nn_model_video_item_t *item, bool vi);
void nn_video_card_duration(char *buffer, size_t size, uint64_t ms);

/* Layout row: a video in the drawer over the player, with a title on two lines and one line of details. The setters work
 * in place and redraw only what changed. The owner observes LV_EVENT_CLICKED. */
lv_obj_t *nn_video_card_row_create(lv_obj_t *parent);
/* Texts are copied. */
void nn_video_card_row_set(lv_obj_t *row, const char *title, const char *meta);
/* Borrowed. NULL returns to the glyph. An image of nn_video_card_row_image_size() is drawn without scaling. */
void nn_video_card_row_set_image(lv_obj_t *row, const lv_image_dsc_t *image);
void nn_video_card_row_image_size(int32_t *width, int32_t *height);
