#pragma once
#include "nn_ui.h"

/* Shared anatomy for media catalog buttons. The image descriptor is borrowed. */
typedef struct {
    uint32_t bg, border, fg, meta, image_bg;
    int32_t radius, padding, hit_area;
    lv_state_t pressed, focused, disabled;
} nn_media_card_style_t;

lv_obj_t *nn_media_card_create(lv_obj_t *parent, int32_t width,
                              const lv_image_dsc_t *image, const char *glyph,
                              const char *title, const char *meta, const char *badge,
                              int32_t lines, const nn_media_card_style_t *style);
lv_obj_t *nn_media_plate(lv_obj_t *parent, const lv_image_dsc_t *image, const char *glyph);
lv_obj_t *nn_media_card_image(lv_obj_t *card);
