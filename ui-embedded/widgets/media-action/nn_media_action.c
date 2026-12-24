#include "nn_media_action.h"
#include "nn_content_font.h"
#include "nn_parts.h"

#include <string.h>

LV_FONT_DECLARE(nn_font_media_28);
LV_FONT_DECLARE(nn_font_media_fill_28);
LV_FONT_DECLARE(nn_font_media_fill_40);

enum { BASE, SELECT, PRESS, ON_PRESS, FOCUS, DISABLED, ICON, LABEL, FAVORITE, ROUND, ROUND_LG, ROUND_PRESS, ROUND_ICON, COUNT };
static lv_style_t *st;

static void styles(const nn_tokens_t *t)
{
    if (!nn_style_array(&st, COUNT)) return;
    lv_style_set_min_width(st + BASE, t->media_action_hit_area);
    lv_style_set_height(st + BASE, t->media_action_height);
    lv_style_set_radius(st + BASE, t->media_action_radius);
    lv_style_set_pad_hor(st + BASE, t->media_action_padding_x);
    lv_style_set_pad_row(st + BASE, t->media_action_gap);
    lv_style_set_text_color(st + BASE, nn_color(t->media_action_fg));
    nn_surface(st + SELECT, t->media_action_selected_bg, t->media_action_radius);
    lv_style_set_text_color(st + SELECT, nn_color(t->media_action_selected_fg));
    lv_style_set_bg_color(st + PRESS, nn_color(t->media_action_state_layer));
    lv_style_set_bg_opa(st + PRESS, t->opacity_state_pressed);
    lv_style_set_bg_opa(st + ON_PRESS, LV_OPA_COVER);
    lv_style_set_bg_color(st + ON_PRESS, nn_color_over(t->media_action_selected_fg, t->media_action_selected_bg,
                                                       t->opacity_state_pressed));
    lv_style_set_outline_color(st + FOCUS, nn_color(t->media_action_fg));
    lv_style_set_outline_width(st + FOCUS, t->stroke_focus);
    lv_style_set_outline_pad(st + FOCUS, -t->stroke_focus);
    lv_style_set_text_opa(st + DISABLED, t->opacity_state_disabled);
    lv_style_set_text_font(st + ICON, &nn_font_media_28);
    lv_style_set_text_font(st + LABEL, nn_content_font(t->media_action_font_size, t->media_action_font_weight));
    lv_style_set_text_font(st + FAVORITE, &nn_font_media_fill_28);
    lv_style_set_text_color(st + FAVORITE, nn_color(t->media_action_favorite));
    nn_surface(st + ROUND, t->media_action_round_bg, LV_RADIUS_CIRCLE);
    lv_style_set_bg_opa(st + ROUND, t->opacity_video_scrim);
    lv_style_set_size(st + ROUND, nn_square_width(t, t->media_action_round_size), t->media_action_round_size);
    lv_style_set_size(st + ROUND_LG, nn_square_width(t, t->media_action_round_lg_size), t->media_action_round_lg_size);
    lv_style_set_bg_opa(st + ROUND_PRESS, t->opacity_video_scrim);
    lv_style_set_bg_color(st + ROUND_PRESS, nn_color_over(t->media_action_state_layer, t->media_action_round_bg,
                                                          t->opacity_state_pressed));
    lv_style_set_text_font(st + ROUND_ICON, &nn_font_media_fill_40);
}

lv_obj_t *nn_media_action_create(lv_obj_t *parent, const char *icon, const char *label)
{
    nn_ui_register_styles(styles);
    lv_obj_t *o = lv_button_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_width(o, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(o, st + BASE, 0);
    lv_obj_add_style(o, st + SELECT, LV_STATE_CHECKED);
    lv_obj_add_style(o, st + PRESS, LV_STATE_PRESSED);
    lv_obj_add_style(o, st + ON_PRESS, LV_STATE_PRESSED | LV_STATE_CHECKED);
    lv_obj_add_style(o, st + FOCUS, LV_STATE_FOCUS_KEY);
    lv_obj_add_style(o, st + DISABLED, LV_STATE_DISABLED);
    lv_obj_t *mark = lv_label_create(o);
    lv_obj_add_style(mark, st + ICON, 0);
    lv_label_set_text_static(mark, icon);
    if (label) {
        lv_obj_t *text = lv_label_create(o);
        lv_obj_add_style(text, st + LABEL, 0);
        lv_label_set_text(text, label);
    }
    return o;
}

lv_obj_t *nn_media_action_create_round(lv_obj_t *parent, const char *icon, bool large)
{
    lv_obj_t *o = nn_media_action_create(parent, icon, NULL);
    lv_obj_remove_local_style_prop(o, LV_STYLE_WIDTH, 0);
    lv_obj_add_style(o, st + ROUND, 0);
    if (large) lv_obj_add_style(o, st + ROUND_LG, 0);
    lv_obj_add_style(o, st + ROUND_PRESS, LV_STATE_PRESSED);
    lv_obj_add_style(lv_obj_get_child(o, 0), st + ROUND_ICON, 0);
    return o;
}

void nn_media_action_set_icon(lv_obj_t *action, const char *icon)
{
    lv_obj_t *mark = lv_obj_get_child(action, 0);
    if (strcmp(lv_label_get_text(mark), icon)) lv_label_set_text_static(mark, icon);
}

void nn_media_action_set_tone(lv_obj_t *action, nn_media_action_tone_t tone)
{
    lv_obj_t *mark = lv_obj_get_child(action, 0);
    const lv_font_t *font = tone == NN_MEDIA_ACTION_TONE_FAVORITE ? &nn_font_media_fill_28 : &nn_font_media_28;
    if (lv_obj_get_style_text_font(mark, 0) == font) return;
    lv_obj_remove_style(mark, st + FAVORITE, 0);
    if (tone == NN_MEDIA_ACTION_TONE_FAVORITE) lv_obj_add_style(mark, st + FAVORITE, 0);
}
