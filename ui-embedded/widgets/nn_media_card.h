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
void nn_media_plate_set_image(lv_obj_t *plate, const lv_image_dsc_t *image, const char *glyph);
lv_obj_t *nn_media_card_image(lv_obj_t *card);
void nn_media_card_image_size(int32_t card_width, int32_t *width, int32_t *height);
/* Updates in place, so the card keeps its press state and the list its scroll position. A NULL image returns
 * to the glyph; an empty badge removes the chip. */
void nn_media_card_set_image(lv_obj_t *card, const lv_image_dsc_t *image, const char *glyph);
void nn_media_card_set_text(lv_obj_t *card, const char *title, const char *meta);
/* A bar along the foot of the picture, 0 to 100. 0 removes it. */
void nn_media_card_set_progress(lv_obj_t *card, int percent);
void nn_media_card_set_badge(lv_obj_t *card, const char *badge);
