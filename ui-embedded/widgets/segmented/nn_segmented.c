#include "nn_segmented.h"
#include "nn_parts.h"

#include "nn_spinner.h"
enum { TRACK, OPTION, SELECT, PRESS, ON_PRESS, FOCUS, DISABLED, ICON, SPIN, COUNT };
static lv_style_t st[COUNT];
static bool ready;
static void styles(const nn_tokens_t *t)
{
    nn_styles(st, COUNT, &ready);
    nn_surface(st + TRACK, t->segmented_track_bg, t->segmented_radius);
    lv_style_set_border_color(st + TRACK, nn_color(t->segmented_track_border));
    lv_style_set_border_width(st + TRACK, t->stroke_border);
    lv_style_set_pad_all(st + TRACK, t->segmented_inset);
    lv_style_set_pad_column(st + TRACK, t->segmented_gap);
    lv_style_set_min_width(st + OPTION,
                           LV_MAX(t->segmented_hit_area, nn_square_width(t, t->segmented_option_height)));
    lv_style_set_height(st + OPTION, t->segmented_option_height);
    lv_style_set_radius(st + OPTION, t->segmented_option_radius);
    lv_style_set_text_font(st + OPTION,
                           nn_ui_font(NN_FONT_TEXT, t->segmented_font_size, t->segmented_font_weight));
    lv_style_set_text_color(st + OPTION, nn_color(t->segmented_fg));
    lv_style_set_pad_hor(st + OPTION, t->segmented_padding_x);
    lv_style_set_pad_column(st + OPTION, t->segmented_icon_gap);
    nn_surface(st + SELECT, t->segmented_selected_bg, t->segmented_option_radius);
    lv_style_set_text_color(st + SELECT, nn_color(t->segmented_selected_fg));
    lv_style_set_bg_opa(st + PRESS, LV_OPA_COVER);
    lv_style_set_bg_color(
        st + PRESS, nn_color_over(t->segmented_state_layer, t->segmented_track_bg, t->opacity_state_pressed));
    lv_style_set_bg_color(st + ON_PRESS, nn_color_over(t->segmented_selected_state_layer, t->segmented_selected_bg,
                                                       t->opacity_state_pressed));
    lv_style_set_outline_color(st + FOCUS, nn_color(t->focus_ring));
    lv_style_set_outline_width(st + FOCUS, t->stroke_focus);
    lv_style_set_outline_pad(st + FOCUS, -t->stroke_focus);
    lv_style_set_opa(st + DISABLED, t->segmented_disabled_opacity);
    lv_style_set_text_font(st + ICON, nn_ui_font(NN_FONT_ICON, t->segmented_icon_size, t->font_weight_regular));
    lv_style_set_arc_color(st + SPIN, nn_color(t->segmented_selected_fg));
}
lv_obj_t *nn_segmented_create(lv_obj_t *parent, nn_segmented_width_t width)
{
    nn_ui_register_styles(styles);
    lv_obj_t *o = nn_stack(parent, LV_FLEX_FLOW_ROW);
    lv_obj_add_style(o, st + TRACK, LV_PART_MAIN);
    if (width != NN_SEGMENTED_WIDTH_FILL) lv_obj_set_width(o, LV_SIZE_CONTENT);
    return o;
}
lv_obj_t *nn_segmented_add(lv_obj_t *o, const char *label, const char *icon)
{
    lv_obj_t *b = lv_button_create(o);
    lv_obj_remove_style_all(b);
    lv_obj_set_scrollable(b, false);
    lv_obj_set_width(b, LV_SIZE_CONTENT);
    if (lv_obj_get_style_width(o, LV_PART_MAIN) != LV_SIZE_CONTENT) lv_obj_set_flex_grow(b, 1);
    lv_obj_set_flex_flow(b, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(b, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_state_trickle(b, true);
    lv_obj_add_style(b, st + OPTION, LV_PART_MAIN);
    lv_obj_add_style(b, st + SELECT, LV_STATE_CHECKED);
    lv_obj_add_style(b, st + PRESS, LV_STATE_PRESSED);
    lv_obj_add_style(b, st + ON_PRESS, LV_STATE_PRESSED | LV_STATE_CHECKED);
    lv_obj_add_style(b, st + FOCUS, LV_STATE_FOCUS_KEY);
    lv_obj_t *spin = nn_spinner_create_sized(b, NN_SPINNER_SIZE_SM);
    nn_spinner_set_spinning(spin, false);
    lv_obj_add_style(spin, st + SPIN, LV_PART_INDICATOR);
    lv_obj_add_style(spin, st + DISABLED, LV_STATE_DISABLED);
    const char *words[] = {icon, label};
    for (int i = 0; i < 2; i++) {
        lv_obj_t *l = nn_words(b, words[i], i == 0 ? st + ICON : NULL);
        lv_obj_set_width(l, LV_SIZE_CONTENT);
        lv_obj_set_hidden(l, !words[i]);
        lv_obj_add_style(l, st + DISABLED, LV_STATE_DISABLED);
    }
    return b;
}
void nn_segmented_select(lv_obj_t *o, int32_t index, bool pending)
{
    for (int32_t i = 0; i < (int32_t)lv_obj_get_child_count(o); i++) {
        lv_obj_t *b = lv_obj_get_child(o, i);
        lv_obj_set_state(b, LV_STATE_CHECKED, i == index);
        nn_spinner_set_spinning(lv_obj_get_child(b, 0), pending && i == index);
        lv_obj_t *icon = lv_obj_get_child(b, 1);
        lv_obj_set_hidden(icon, !*lv_label_get_text(icon) || (pending && i == index));
    }
}
