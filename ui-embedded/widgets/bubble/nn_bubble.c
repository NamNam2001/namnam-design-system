#include "nn_bubble.h"
#include "nn_parts.h"

enum { BASE, SPEAKER, BODY, COUNT };
static lv_style_t st[COUNT];
static bool ready;
static void styles(const nn_tokens_t *t)
{
    nn_styles(st, COUNT, &ready);
    nn_surface(st + BASE, t->bubble_bg, t->bubble_radius);
    lv_style_set_pad_all(st + BASE, t->bubble_padding);
    lv_style_set_pad_row(st + BASE, t->bubble_gap);
    nn_type(st + SPEAKER, t->type_caption_size, t->font_weight_semibold, t->type_caption_line_height,
            t->bubble_speaker);
    nn_type(st + BODY, t->type_body_size, t->font_weight_regular, t->type_body_line_height, t->bubble_fg);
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
