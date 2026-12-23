#include "nn_video_card.h"
#include "nn_content_font.h"
#include "nn_parts.h"

enum { ROW, PRESS, FOCUS, DISABLED, IMAGE, PHOTO, TITLE, META, COUNT };
enum { TITLE_LINES = 2 };
static lv_style_t *st;

static void styles(const nn_tokens_t *t)
{
    if (!nn_style_array(&st, COUNT)) return;
    int32_t width, height;
    nn_video_card_row_image_size(&width, &height);
    lv_style_set_height(st + ROW, t->video_card_row_height);
    lv_style_set_radius(st + ROW, t->video_card_radius);
    lv_style_set_pad_hor(st + ROW, t->space_xs);
    lv_style_set_pad_column(st + ROW, t->space_sm);
    lv_style_set_bg_opa(st + PRESS, LV_OPA_COVER);
    lv_style_set_bg_color(st + PRESS, nn_color_over(t->video_card_fg, t->video_card_bg, t->opacity_state_pressed));
    lv_style_set_outline_color(st + FOCUS, nn_color(t->accent_text));
    lv_style_set_outline_width(st + FOCUS, t->stroke_focus);
    lv_style_set_outline_pad(st + FOCUS, -t->stroke_focus);
    lv_style_set_opa(st + DISABLED, t->opacity_state_disabled);
    nn_surface(st + IMAGE, t->video_card_image_bg, 0);
    lv_style_set_size(st + IMAGE, width, height);
    lv_style_set_text_color(st + IMAGE, nn_color(t->video_card_meta));
    lv_style_set_text_font(st + IMAGE, nn_ui_font(NN_FONT_TEXT, t->type_title_size, t->font_weight_regular));
    lv_style_set_bg_opa(st + PHOTO, LV_OPA_TRANSP);
    lv_style_set_text_font(st + TITLE, nn_content_font(t->type_caption_size, t->font_weight_medium));
    lv_style_set_text_color(st + TITLE, nn_color(t->video_card_fg));
    lv_style_set_text_font(st + META, nn_content_font(t->type_caption_size, t->font_weight_regular));
    lv_style_set_text_color(st + META, nn_color(t->video_card_meta));
}

static lv_obj_t *text(lv_obj_t *parent, int style, int32_t lines)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_add_style(label, st + style, 0);
    lv_obj_set_width(label, lv_pct(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_max_lines(label, lines);
    return label;
}

lv_obj_t *nn_video_card_row_create(lv_obj_t *parent)
{
    nn_ui_register_styles(styles);
    lv_obj_t *o = lv_button_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_width(o, lv_pct(100));
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(o, st + ROW, 0);
    lv_obj_add_style(o, st + PRESS, LV_STATE_PRESSED);
    lv_obj_add_style(o, st + FOCUS, LV_STATE_FOCUS_KEY);
    lv_obj_add_style(o, st + DISABLED, LV_STATE_DISABLED);

    lv_obj_t *plate = lv_obj_create(o);
    lv_obj_remove_style_all(plate);
    lv_obj_remove_flag(plate, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_style(plate, st + IMAGE, 0);
    lv_obj_t *column = nn_stack(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(column, 1);
    text(column, TITLE, TITLE_LINES);
    text(column, META, 1);
    nn_video_card_row_set_image(o, NULL);
    return o;
}

void nn_video_card_row_set(lv_obj_t *row, const char *title, const char *meta)
{
    lv_obj_t *column = lv_obj_get_child(row, 1), *detail = lv_obj_get_child(column, 1);
    nn_text_set(lv_obj_get_child(column, 0), title ? title : "");
    nn_text_set(detail, meta ? meta : "");
    lv_obj_set_hidden(detail, !meta || !*meta);
}

void nn_video_card_row_set_image(lv_obj_t *row, const lv_image_dsc_t *image)
{
    lv_obj_t *plate = lv_obj_get_child(row, 0), *old = lv_obj_get_child(plate, 0);
    const bool photo = old && lv_obj_check_type(old, &lv_image_class);
    if (photo && image) {
        lv_image_set_src(old, image);
        lv_obj_invalidate(old); /* The buffer behind the same descriptor may hold another picture. */
        return;
    }
    if (old && !photo && !image) return;
    if (old) lv_obj_delete(old);
    lv_obj_remove_style(plate, st + PHOTO, 0);
    if (!image) {
        lv_obj_t *mark = lv_label_create(plate);
        lv_label_set_text_static(mark, LV_SYMBOL_PLAY);
        lv_obj_center(mark);
        return;
    }
    old = lv_image_create(plate);
    /* Rows are drawn again for every step of a scroll, so a picture is a plain copy: no radius, nothing behind it. */
    lv_obj_add_style(plate, st + PHOTO, 0);
    lv_obj_set_size(old, lv_pct(100), lv_pct(100));
    lv_image_set_inner_align(old, LV_IMAGE_ALIGN_COVER);
    lv_image_set_src(old, image);
}

void nn_video_card_row_image_size(int32_t *width, int32_t *height)
{
    *height = nn_ui_tokens()->video_card_row_image_height;
    *width = *height * 16 / 9;
}
