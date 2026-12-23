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
/* Lets a box scroll. LVGL looks for the list to scroll from the pressed object upwards, so the box takes the press too:
 * otherwise a drag that starts in a gap between its children finds no list. */
static inline void nn_scrolls(lv_obj_t *box, lv_dir_t dir)
{
    lv_obj_set_scrollable(box, true);
    lv_obj_set_clickable(box, true);
    lv_obj_set_scroll_dir(box, dir);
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
/* Continues or starts (with NN_TEXT_KEY) a key of a text. */
#define NN_TEXT_KEY 2166136261u
static inline uint32_t nn_text_key(uint32_t key, const char *text)
{
    for (; *text; text++) key = (key ^ (unsigned char)*text) * 16777619u; /* FNV-1a */
    return key;
}

/* True when the label does not show the text with this key yet, and remembers it. A label that ends in dots has
 * overwritten its own text, so lv_label_get_text cannot tell. The label's user data belongs to this function. */
static inline bool nn_text_changed(lv_obj_t *label, uint32_t key)
{
    if ((uint32_t)(uintptr_t)lv_obj_get_user_data(label) == key) return false;
    lv_obj_set_user_data(label, (void *)(uintptr_t)key);
    return true;
}

/* Sets a text only when it is new, so an unchanged report redraws nothing. */
static inline void nn_text_set(lv_obj_t *label, const char *text)
{
    if (nn_text_changed(label, nn_text_key(NN_TEXT_KEY, text))) lv_label_set_text(label, text);
}

/* Empties a family's styles, for its builder. Allocates them on first use. False: no memory, so do not write to them. */
static inline bool nn_style_array(lv_style_t **styles, size_t count)
{
    *styles = nn_style_table(*styles, count * sizeof(**styles), count);
    return !nn_style_table_blank(*styles);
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
