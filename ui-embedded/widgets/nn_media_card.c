#include "nn_media_card.h"
#include "nn_badge.h"

lv_obj_t *nn_media_plate(lv_obj_t *parent, const lv_image_dsc_t *image, const char *glyph)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *plate = lv_obj_create(parent);
    lv_obj_remove_style_all(plate);
    lv_obj_remove_flag(plate, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(plate, nn_color(t->bg_surface_2), 0);
    lv_obj_set_style_bg_opa(plate, LV_OPA_COVER, 0);
    if (image) {
        lv_obj_t *picture = lv_image_create(plate);
        lv_image_set_src(picture, image);
        lv_obj_set_size(picture, lv_pct(100), lv_pct(100));
        lv_image_set_inner_align(picture, LV_IMAGE_ALIGN_COVER);
    } else if (glyph) {
        lv_obj_t *mark = lv_label_create(plate);
        lv_label_set_text(mark, glyph);
        lv_obj_set_style_text_color(mark, nn_color(t->text_secondary), 0);
        lv_obj_center(mark);
    }
    return plate;
}

lv_obj_t *nn_media_card_image(lv_obj_t *card)
{
    return lv_obj_get_child(card, 0);
}

lv_obj_t *nn_media_card_create(lv_obj_t *parent, int32_t width,
                              const lv_image_dsc_t *image, const char *glyph,
                              const char *title, const char *meta, const char *badge,
                              int32_t lines, const nn_media_card_style_t *s)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *card = lv_button_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_width(card, width);
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(card, s->hit_area, 0);
    lv_obj_set_style_bg_color(card, nn_color(s->bg), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, nn_color(s->border), 0);
    lv_obj_set_style_border_width(card, t->stroke_border, 0);
    lv_obj_set_style_border_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_side(card, LV_BORDER_SIDE_FULL, 0);
    lv_obj_set_style_radius(card, s->radius, 0);
    lv_obj_set_style_clip_corner(card, true, 0);
    lv_obj_set_style_bg_color(card, nn_color_over(s->fg, s->bg, t->opacity_state_pressed), s->pressed);
    lv_obj_set_style_border_color(card, nn_color(t->accent_text), s->focused);
    lv_obj_set_style_border_width(card, t->stroke_focus, s->focused);
    lv_obj_set_style_opa(card, t->opacity_state_disabled, s->disabled);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);

    lv_obj_t *plate = nn_media_plate(card, image, glyph);
    int32_t image_height = (width - 2 * t->stroke_border) * 9 / 16;
    lv_obj_set_size(plate, lv_pct(100), image_height);
    lv_obj_set_style_bg_color(plate, nn_color(s->image_bg), 0);
    if (badge && badge[0]) {
        lv_obj_t *chip = nn_badge_create(plate);
        nn_badge_set_text(chip, badge);
        lv_obj_align(chip, LV_ALIGN_BOTTOM_RIGHT, -t->space_xs, -t->space_xs);
    }

    lv_obj_t *body = lv_obj_create(card);
    lv_obj_remove_style_all(body);
    lv_obj_remove_flag(body, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(body, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(body, s->padding, 0);
    lv_obj_set_style_pad_row(body, t->space_2xs, 0);

    lv_obj_t *heading = lv_label_create(body);
    lv_obj_set_width(heading, lv_pct(100));
    lv_obj_set_style_text_font(heading, nn_ui_font(NN_FONT_TEXT, t->type_body_size, t->font_weight_medium), 0);
    lv_obj_set_style_text_color(heading, nn_color(s->fg), 0);
    lv_label_set_long_mode(heading, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_max_lines(heading, lines);
    lv_label_set_text(heading, title);

    if (meta && meta[0]) {
        lv_obj_t *detail = lv_label_create(body);
        lv_obj_set_width(detail, lv_pct(100));
        lv_obj_set_style_text_font(detail, nn_ui_font(NN_FONT_TEXT, t->type_caption_size, t->font_weight_regular), 0);
        lv_obj_set_style_text_color(detail, nn_color(s->meta), 0);
        lv_label_set_long_mode(detail, LV_LABEL_LONG_MODE_DOTS);
        lv_label_set_max_lines(detail, 1);
        lv_label_set_text(detail, meta);
    }
    return card;
}
