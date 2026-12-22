#include "nn_empty_state.h"
#include "nn_parts.h"

#include "nn_button.h"
#include "nn_content_font.h"
#include "nn_spinner.h"
enum { ROOT, ICON, FAULT, TITLE, BODY, COUNT };
static lv_style_t st[COUNT];
static bool ready;
static void styles(const nn_tokens_t *t)
{
    nn_styles(st, COUNT, &ready);
    lv_style_set_max_width(st + ROOT, t->empty_state_max_width);
    lv_style_set_pad_all(st + ROOT, t->empty_state_padding);
    lv_style_set_pad_row(st + ROOT, t->empty_state_gap);
    lv_style_set_text_align(st + ROOT, LV_TEXT_ALIGN_CENTER);
    lv_style_set_text_font(st + ICON, nn_ui_font(NN_FONT_ICON, t->empty_state_icon_size, t->font_weight_regular));
    lv_style_set_height(st + ICON, t->empty_state_icon_size);
    lv_style_set_text_color(st + ICON, nn_color(t->empty_state_icon_fg));
    lv_style_set_text_color(st + FAULT, nn_color(t->empty_state_error_fg));
    nn_type(st + TITLE, t->empty_state_title_size, t->font_weight_semibold, t->empty_state_title_line,
            t->empty_state_title_fg);
    /* Vietnamese letters keep the size of the title. Their taller line must not push the parts below. */
    const lv_font_t *title = nn_content_font(t->empty_state_title_size, t->font_weight_semibold);
    const int32_t excess = LV_MAX(lv_font_get_line_height(title) - t->empty_state_title_line, 0);
    int32_t top, bottom;
    nn_line_box(title, t->empty_state_title_line, &top, &bottom);
    lv_style_set_text_font(st + TITLE, title);
    lv_style_set_pad_top(st + TITLE, top);
    lv_style_set_pad_bottom(st + TITLE, bottom);
    lv_style_set_text_line_space(st + TITLE, top + bottom - excess);
    lv_style_set_margin_top(st + TITLE, -excess);
    nn_type(st + BODY, t->empty_state_body_size, t->font_weight_regular, t->empty_state_body_line,
            t->empty_state_body_fg);
}
lv_obj_t *nn_empty_state_create(lv_obj_t *parent, nn_empty_state_kind_t kind, const char *icon, const char *title,
                                const char *body, const char *action, lv_event_cb_t click, void *ctx)
{
    nn_ui_register_styles(styles);
    lv_obj_t *o = nn_stack(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_style(o, st + ROOT, LV_PART_MAIN);
    if (kind == NN_EMPTY_STATE_LOADING)
        nn_spinner_create_sized(o, NN_SPINNER_SIZE_LG);
    else {
        lv_obj_t *glyph = nn_words(o,
                                   icon                           ? icon
                                   : kind == NN_EMPTY_STATE_ERROR ? LV_SYMBOL_WARNING
                                                                  : LV_SYMBOL_LIST,
                                   st + ICON);
        if (kind == NN_EMPTY_STATE_ERROR) lv_obj_add_style(glyph, st + FAULT, LV_PART_MAIN);
    }
    nn_words(o, title, st + TITLE);
    if (body) nn_words(o, body, st + BODY);
    if (action && kind != NN_EMPTY_STATE_LOADING) {
        lv_obj_t *b = nn_button_create(o);
        lv_obj_set_user_data(o, b);
        nn_button_set_variant(b, NN_BUTTON_VARIANT_SECONDARY);
        nn_button_set_text(b, action);
        if (click) lv_obj_add_event_cb(b, click, LV_EVENT_CLICKED, ctx);
    }
    return o;
}

lv_obj_t *nn_empty_state_action(lv_obj_t *empty_state)
{
    return lv_obj_get_user_data(empty_state);
}
