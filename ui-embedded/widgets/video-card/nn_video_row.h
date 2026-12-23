/**
 * VideoCard, layout row, for LVGL 9 (NamNam design system). Contract: design/specimen/components/video-card.spec.json.
 *
 * A video in the drawer over the player: the picture, a title on two lines and one line of details. The setters work in
 * place and redraw only what changed. The owner observes LV_EVENT_CLICKED.
 */
#pragma once
#include "nn_ui.h"

lv_obj_t *nn_video_row_create(lv_obj_t *parent);
/* Texts are copied. */
void nn_video_row_set(lv_obj_t *row, const char *title, const char *meta);
/* Borrowed. NULL returns to the glyph. An image of nn_video_row_image_size() is drawn without scaling. */
void nn_video_row_set_image(lv_obj_t *row, const lv_image_dsc_t *image);
void nn_video_row_image_size(int32_t *width, int32_t *height);
