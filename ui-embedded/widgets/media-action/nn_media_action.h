/**
 * MediaAction widget for LVGL 9 (NamNam design system). Contract: design/specimen/components/media-action.spec.json.
 *
 * An icon, with an optional word below it, on the dark scrim over video. LV_STATE_CHECKED shows that the panel it
 * opened is on screen. The owner observes LV_EVENT_CLICKED. Pressed, focused and disabled are the LVGL states.
 * Icons come from nn_font_media_28 (tools/fonts/README.md).
 */
#pragma once
#include "nn_ui.h"

typedef enum { NN_MEDIA_ACTION_TONE_DEFAULT, NN_MEDIA_ACTION_TONE_FAVORITE } nn_media_action_tone_t;

lv_obj_t *nn_media_action_create(lv_obj_t *parent, const char *icon, const char *label);
/* A round one that stands on the picture by itself. Icons come from nn_font_media_fill_40. */
lv_obj_t *nn_media_action_create_round(lv_obj_t *parent, const char *icon, bool large);
/* In place, and without a redraw when nothing changes. The glyph is borrowed. */
void nn_media_action_set_icon(lv_obj_t *action, const char *icon);
/* The favourite tone fills the icon and takes the colour of the user's star. */
void nn_media_action_set_tone(lv_obj_t *action, nn_media_action_tone_t tone);
