/**
 * Chips widget for LVGL 9 (NamNam design system). Contract: design/specimen/components/chips.spec.json.
 *
 * One choice out of a row of any length that scrolls sideways: a filter over a list. A chip's touch area is higher
 * than the pill that shows. The owner observes LV_EVENT_CLICKED on a chip and keeps the selection (LV_STATE_CHECKED).
 */
#pragma once
#include "nn_ui.h"

lv_obj_t *nn_chips_create(lv_obj_t *parent);
/* Texts are copied. star puts the favourites mark before the words. */
lv_obj_t *nn_chips_add(lv_obj_t *chips, const char *label, bool star);
/* icon: a glyph of nn_font_media_fill_20 before the words, or NULL. Borrowed. */
lv_obj_t *nn_chips_add_icon(lv_obj_t *chips, const char *label, const char *icon);
/* For a row whose words change: puts the chip with these words at the index, moving the one that is there already, so
 * a press on it lives on. added: the chip is new and needs its event callback. Call it for every index from 0 up, then
 * nn_chips_trim with the count. */
lv_obj_t *nn_chips_put(lv_obj_t *chips, size_t index, const char *label, const char *icon, bool *added);
void nn_chips_trim(lv_obj_t *chips, size_t count);
/* The mark of the favourites, for nn_chips_put. */
#define NN_CHIPS_STAR u8"\ue838"
/* Marks the chip and brings it into view. */
void nn_chips_select(lv_obj_t *chips, size_t index);
