#include "nn_chips.h"
#include "nn_content_font.h"
#include "nn_parts.h"
#include <string.h>

LV_FONT_DECLARE(nn_font_media_fill_20);

enum { ROW, CHIP, PILL, SELECT, PRESS, ON_PRESS, FOCUS, DISABLED, ICON, LABEL, COUNT };
static lv_style_t *st;

static void styles(const nn_tokens_t *t)
{
    if (!nn_style_array(&st, COUNT)) return;
    lv_style_set_pad_column(st + ROW, t->chips_gap);
    lv_style_set_min_height(st + ROW, t->chips_hit_area);
    lv_style_set_height(st + CHIP, t->chips_hit_area);
    lv_style_set_min_width(st + CHIP, t->chips_hit_area);
    nn_surface(st + PILL, t->chips_bg, t->chips_radius);
    lv_style_set_text_color(st + PILL, nn_color(t->chips_fg));
    lv_style_set_min_width(st + PILL, t->chips_hit_area);
    lv_style_set_pad_hor(st + PILL, t->chips_padding_x);
    lv_style_set_pad_column(st + PILL, t->chips_icon_gap);
    lv_style_set_bg_color(st + SELECT, nn_color(t->chips_selected_bg));
    lv_style_set_text_color(st + SELECT, nn_color(t->chips_selected_fg));
    lv_style_set_bg_color(st + PRESS, nn_color_over(t->chips_state_layer, t->chips_bg, t->opacity_state_pressed));
    lv_style_set_bg_color(st + ON_PRESS, nn_color_over(t->chips_selected_state_layer, t->chips_selected_bg,
                                                       t->opacity_state_pressed));
    lv_style_set_outline_color(st + FOCUS, nn_color(t->focus_ring));
    lv_style_set_outline_width(st + FOCUS, t->stroke_focus);
    lv_style_set_outline_pad(st + FOCUS, -t->stroke_focus);
    lv_style_set_text_opa(st + DISABLED, t->opacity_state_disabled);
    lv_style_set_text_font(st + ICON, &nn_font_media_fill_20);
    const lv_font_t *font = nn_content_font(t->chips_font_size, t->chips_font_weight);
    lv_style_set_text_font(st + LABEL, font);
    lv_style_set_translate_y(st + LABEL, nn_content_font_center_shift(font));
}

/* The line of the content font is higher than its letters and moves up with them: it stands over by a hair. */
static void overhang(lv_event_t *event) { lv_event_set_ext_draw_size(event, nn_ui_tokens()->space_2xs); }

lv_obj_t *nn_chips_create(lv_obj_t *parent)
{
    nn_ui_register_styles(styles);
    lv_obj_t *o = nn_stack(parent, LV_FLEX_FLOW_ROW);
    lv_obj_add_style(o, st + ROW, 0);
    lv_obj_set_scrollable(o, true);
    lv_obj_set_scroll_dir(o, LV_DIR_HOR);
    lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_OFF);
    return o;
}

lv_obj_t *nn_chips_add(lv_obj_t *chips, const char *label, bool star)
{
    return nn_chips_add_icon(chips, label, star ? NN_CHIPS_STAR : NULL);
}

lv_obj_t *nn_chips_add_icon(lv_obj_t *chips, const char *label, const char *icon)
{
    lv_obj_t *o = lv_button_create(chips);
    lv_obj_remove_style_all(o);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_width(o, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_state_trickle(o, true);
    lv_obj_set_overflow_visible(o, true);
    lv_obj_add_event_cb(o, overhang, LV_EVENT_REFR_EXT_DRAW_SIZE, NULL);
    lv_obj_add_style(o, st + CHIP, 0);
    lv_obj_t *pill = nn_stack(o, LV_FLEX_FLOW_ROW);
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_set_size(pill, LV_SIZE_CONTENT, t->chips_line_height + t->chips_padding_y + t->chips_padding_y);
    lv_obj_set_overflow_visible(pill, true);
    lv_obj_add_event_cb(pill, overhang, LV_EVENT_REFR_EXT_DRAW_SIZE, NULL);
    lv_obj_set_flex_align(pill, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(pill, st + PILL, 0);
    lv_obj_add_style(pill, st + SELECT, LV_STATE_CHECKED);
    lv_obj_add_style(pill, st + PRESS, LV_STATE_PRESSED);
    lv_obj_add_style(pill, st + ON_PRESS, LV_STATE_PRESSED | LV_STATE_CHECKED);
    lv_obj_add_style(pill, st + FOCUS, LV_STATE_FOCUS_KEY);
    lv_obj_add_style(pill, st + DISABLED, LV_STATE_DISABLED);
    if (icon) {
        lv_obj_t *mark = lv_label_create(pill);
        lv_obj_add_style(mark, st + ICON, 0);
        lv_label_set_text_static(mark, icon);
    }
    lv_obj_t *text = lv_label_create(pill);
    lv_obj_add_style(text, st + LABEL, 0);
    lv_label_set_text(text, label);
    return o;
}

static const char *words(const lv_obj_t *chip) { return lv_label_get_text(lv_obj_get_child(lv_obj_get_child(chip, 0), -1)); }

lv_obj_t *nn_chips_put(lv_obj_t *chips, size_t index, const char *label, const char *icon, bool *added)
{
    const size_t count = lv_obj_get_child_count(chips);
    lv_obj_t *chip = NULL;
    for (size_t i = index; i < count && !chip; i++) {
        lv_obj_t *candidate = lv_obj_get_child(chips, (int32_t)i);
        if (!strcmp(words(candidate), label)) chip = candidate;
    }
    *added = !chip;
    if (!chip) chip = nn_chips_add_icon(chips, label, icon);
    if (lv_obj_get_index(chip) != (int32_t)index) lv_obj_move_to_index(chip, (int32_t)index);
    return chip;
}

void nn_chips_trim(lv_obj_t *chips, size_t count)
{
    while (lv_obj_get_child_count(chips) > count) lv_obj_delete(lv_obj_get_child(chips, -1));
}

void nn_chips_select(lv_obj_t *chips, size_t index)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(chips); i++) {
        lv_obj_t *chip = lv_obj_get_child(chips, (int32_t)i);
        if (lv_obj_has_state(chip, LV_STATE_CHECKED) == (i == index)) continue;
        lv_obj_set_state(chip, LV_STATE_CHECKED, i == index);
        if (i == index) lv_obj_scroll_to_view(chip, LV_ANIM_OFF);
    }
}
