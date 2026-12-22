#include "nn_app_header.h"

#include "nn_button.h"
#include "nn_content_font.h"
#include "nn_parts.h"
#include "nn_status_dot.h"

LV_FONT_DECLARE(nn_font_desk_24);
#define ICON_WIFI u8"\ue63e"

enum { RULE, TITLE, DIM, ICON, N_STYLES };
static lv_style_t st[N_STYLES];
static bool styled;

static void styles(const nn_tokens_t *t)
{
    nn_styles(st, N_STYLES, &styled);
    lv_style_set_border_width(st + RULE, t->stroke_border);
    lv_style_set_border_color(st + RULE, nn_color(t->border_default));
    lv_style_set_border_side(st + RULE, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_pad_hor(st + RULE, t->space_md);
    lv_style_set_pad_column(st + RULE, t->space_xs);
    const lv_font_t *title = nn_content_font(t->type_title_size, t->font_weight_semibold);
    lv_style_set_text_font(st + TITLE, title);
    lv_style_set_translate_y(st + TITLE, nn_content_font_center_shift(title));
    lv_style_set_text_color(st + TITLE, nn_color(t->text_primary));
    nn_type(st + DIM, t->type_caption_size, t->font_weight_regular, t->type_caption_line_height, t->text_secondary);
    lv_style_set_text_font(st + ICON, &nn_font_desk_24);
    lv_style_set_text_color(st + ICON, nn_color(t->text_primary));
}

static lv_obj_t *words(lv_obj_t *parent, const char *text, int role)
{
    lv_obj_t *label = nn_words(parent, text, st + role);
    lv_obj_set_width(label, LV_SIZE_CONTENT);
    return label;
}

lv_obj_t *nn_app_header_create(lv_obj_t *parent)
{
    nn_ui_register_styles(styles);
    lv_obj_t *header = nn_stack(parent, LV_FLEX_FLOW_ROW);
    lv_obj_add_style(header, st + RULE, 0);
    return header;
}

lv_obj_t *nn_app_header_button(lv_obj_t *header, const char *icon)
{
    lv_obj_t *button = nn_button_create(header);
    nn_button_set_variant(button, NN_BUTTON_VARIANT_GHOST);
    nn_button_set_size(button, NN_BUTTON_SIZE_SM);
    nn_button_set_icon(button, icon);
    lv_obj_set_style_text_font(lv_obj_get_child(button, 0), &nn_font_desk_24, 0);
    return button;
}

lv_obj_t *nn_app_header_title(lv_obj_t *header, const char *title) { return words(header, title, TITLE); }

lv_obj_t *nn_app_header_space(lv_obj_t *header)
{
    lv_obj_t *space = nn_stack(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_grow(space, 1);
    return space;
}

lv_obj_t *nn_app_header_time(lv_obj_t *header, const char *time) { return words(header, time, DIM); }

lv_obj_t *nn_app_header_network(lv_obj_t *header)
{
    lv_obj_t *network = nn_stack(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(network, nn_ui_tokens()->space_xs, 0);
    lv_obj_set_width(network, LV_SIZE_CONTENT);
    return network;
}

void nn_app_header_set_network(lv_obj_t *network, const char *problem, const char *detail)
{
    lv_obj_clean(network);
    if (problem) {
        nn_status_dot_set_status(nn_status_dot_create(network, NN_STATUS_DOT_LAYOUT_INLINE),
                                 NN_STATUS_DOT_STATUS_WARNING, problem);
        return;
    }
    words(network, ICON_WIFI, ICON);
    if (detail) words(network, detail, DIM);
}
