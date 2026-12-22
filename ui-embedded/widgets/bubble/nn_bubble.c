#include "nn_bubble.h"
#include "nn_parts.h"

enum { BASE, SPEAKER, BODY, COUNT };
static lv_style_t st[COUNT];
static bool ready;
LV_FONT_DECLARE(nn_font_chat_20);
LV_FONT_DECLARE(nn_font_chat_22);
static lv_font_t message_font;
static void styles(const nn_tokens_t *t)
{
    nn_styles(st, COUNT, &ready);
    nn_surface(st + BASE, t->bubble_bg, t->bubble_radius);
    lv_style_set_pad_all(st + BASE, t->bubble_padding);
    lv_style_set_pad_row(st + BASE, t->bubble_gap);
    nn_type(st + SPEAKER, t->type_caption_size, t->font_weight_semibold, t->type_caption_line_height,
            t->bubble_speaker);
    /* Only message bodies need the full Vietnamese repertoire. Retain host symbols. */
    message_font = t->type_body_size >= 22 ? nn_font_chat_22 : nn_font_chat_20;
    message_font.fallback = nn_ui_font(NN_FONT_TEXT, t->type_body_size, t->font_weight_regular);
    int32_t top, bottom;
    nn_line_box(&message_font, t->type_body_line_height, &top, &bottom);
    lv_style_set_text_font(st + BODY, &message_font);
    lv_style_set_text_color(st + BODY, nn_color(t->bubble_fg));
    lv_style_set_pad_top(st + BODY, top);
    lv_style_set_pad_bottom(st + BODY, bottom);
    lv_style_set_text_line_space(st + BODY, top + bottom);
}
void nn_bubble_set_message(lv_obj_t *o, const char *speaker, const char *text)
{
    if (!text) text = "";
    lv_label_set_text(lv_obj_get_child(o, 0), speaker ? speaker : "");
    lv_label_set_text(lv_obj_get_child(o, 1), text);
    lv_obj_set_hidden(lv_obj_get_child(o, 1), !*text);
}
lv_obj_t *nn_bubble_create(lv_obj_t *parent, const char *speaker, const char *text)
{
    if (!text) text = "";
    nn_ui_register_styles(styles);
    lv_obj_t *o = nn_stack(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_style(o, st + BASE, LV_PART_MAIN);
    nn_words(o, speaker, st + SPEAKER);
    lv_obj_set_hidden(nn_words(o, text, st + BODY), !*text);
    return o;
}
