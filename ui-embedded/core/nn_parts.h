/* Small layout and style primitives for composite LVGL widgets. */
#pragma once
#include "nn_ui.h"

static inline lv_obj_t *nn_stack(lv_obj_t *parent, lv_flex_flow_t flow)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_size(o, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, flow);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    return o;
}
static inline lv_obj_t *nn_words(lv_obj_t *parent, const char *text, lv_style_t *style)
{
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_width(o, lv_pct(100));
    if (style) lv_obj_add_style(o, style, LV_PART_MAIN);
    lv_label_set_text(o, text ? text : "");
    return o;
}
static inline void nn_styles(lv_style_t *styles, size_t count, bool *ready)
{
    for (size_t i = 0; i < count; i++) {
        if (*ready)
            lv_style_reset(styles + i);
        else
            lv_style_init(styles + i);
    }
    *ready = true;
}
static inline void nn_surface(lv_style_t *s, uint32_t color, int32_t radius)
{
    lv_style_set_bg_opa(s, LV_OPA_COVER);
    lv_style_set_bg_color(s, nn_color(color));
    lv_style_set_radius(s, radius);
}
static inline void nn_type(lv_style_t *s, int32_t size, uint16_t weight, int32_t line, uint32_t color)
{
    const lv_font_t *font = nn_ui_font(NN_FONT_TEXT, size, weight);
    int32_t top, bottom;
    nn_line_box(font, line, &top, &bottom);
    lv_style_set_text_font(s, font);
    lv_style_set_text_color(s, nn_color(color));
    lv_style_set_pad_top(s, top);
    lv_style_set_pad_bottom(s, bottom);
    lv_style_set_text_line_space(s, top + bottom);
}
