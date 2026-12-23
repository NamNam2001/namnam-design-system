#include "nn_media_card.h"
#include "nn_badge.h"
#include "nn_content_font.h"

static void picture(lv_obj_t *plate, const lv_image_dsc_t *image, const char *glyph)
{
    if (image) {
        lv_obj_t *photo = lv_image_create(plate);
        lv_image_set_src(photo, image);
        lv_obj_set_size(photo, lv_pct(100), lv_pct(100));
        lv_image_set_inner_align(photo, LV_IMAGE_ALIGN_COVER);
        lv_obj_move_to_index(photo, 0);
    } else if (glyph) {
        lv_obj_t *mark = lv_label_create(plate);
        lv_label_set_text(mark, glyph);
        lv_obj_set_style_text_color(mark, nn_color(nn_ui_tokens()->text_secondary), 0);
        lv_obj_center(mark);
        lv_obj_move_to_index(mark, 0);
    }
}

lv_obj_t *nn_media_plate(lv_obj_t *parent, const lv_image_dsc_t *image, const char *glyph)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *plate = lv_obj_create(parent);
    lv_obj_remove_style_all(plate);
    lv_obj_remove_flag(plate, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(plate, nn_color(t->bg_surface_2), 0);
    lv_obj_set_style_bg_opa(plate, LV_OPA_COVER, 0);
    picture(plate, image, glyph);
    return plate;
}

lv_obj_t *nn_media_card_image(lv_obj_t *card)
{
    return lv_obj_get_child(card, 0);
}

void nn_media_card_image_size(int32_t card_width, int32_t *width, int32_t *height)
{
    *width = card_width - 2 * nn_ui_tokens()->stroke_border;
    *height = *width * 9 / 16;
}

/* What lies over the picture carries the function that made it as a tag. The picture itself has none. */
static lv_obj_t *tagged(lv_obj_t *plate, const void *tag)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(plate); i++) {
        lv_obj_t *child = lv_obj_get_child(plate, (int32_t)i);
        if (lv_obj_get_user_data(child) == tag) return child;
    }
    return NULL;
}

void nn_media_plate_set_image(lv_obj_t *plate, const lv_image_dsc_t *image, const char *glyph)
{
    lv_obj_t *old = tagged(plate, NULL);
    if (old) lv_obj_delete(old);
    picture(plate, image, glyph);
}

void nn_media_card_set_image(lv_obj_t *card, const lv_image_dsc_t *image, const char *glyph)
{
    nn_media_plate_set_image(nn_media_card_image(card), image, glyph);
}

void nn_media_card_set_text(lv_obj_t *card, const char *title, const char *meta)
{
    lv_obj_t *body = lv_obj_get_child(card, 1), *detail = lv_obj_get_child(body, 1);
    lv_label_set_text(lv_obj_get_child(body, 0), title);
    lv_label_set_text(detail, meta ? meta : "");
    lv_obj_set_hidden(detail, !meta || !*meta);
}

void nn_media_card_set_badge(lv_obj_t *card, const char *badge)
{
    lv_obj_t *plate = nn_media_card_image(card), *chip = tagged(plate, (void *)nn_media_card_set_badge);
    if (!badge || !*badge) {
        if (chip) lv_obj_delete(chip);
        return;
    }
    if (!chip) {
        const int32_t inset = -nn_ui_tokens()->space_xs;
        chip = nn_badge_create(plate);
        nn_content_font_badge(chip);
        lv_obj_set_user_data(chip, (void *)nn_media_card_set_badge);
        lv_obj_align(chip, LV_ALIGN_BOTTOM_RIGHT, inset, inset);
    }
    nn_badge_set_text(chip, badge);
}

void nn_media_card_set_progress(lv_obj_t *card, int percent)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *plate = nn_media_card_image(card), *track = tagged(plate, (void *)nn_media_card_set_progress);
    if (percent <= 0) {
        if (track) lv_obj_delete(track);
        return;
    }
    if (!track) {
        track = lv_bar_create(plate);
        lv_obj_remove_style_all(track);
        lv_obj_remove_flag(track, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_user_data(track, (void *)nn_media_card_set_progress);
        lv_obj_set_size(track, lv_pct(100), t->video_card_track_height);
        lv_obj_align(track, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_bg_color(track, nn_color(t->video_card_track_bg), 0);
        lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(track, nn_color(t->video_card_track_fill), LV_PART_INDICATOR);
        lv_obj_set_style_bg_opa(track, LV_OPA_COVER, LV_PART_INDICATOR);
    }
    percent = LV_MIN(percent, 100);
    if (lv_bar_get_value(track) != percent) lv_bar_set_value(track, percent, LV_ANIM_OFF);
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
    int32_t image_width, image_height;
    nn_media_card_image_size(width, &image_width, &image_height);
    lv_obj_set_size(plate, lv_pct(100), image_height);
    lv_obj_set_style_bg_color(plate, nn_color(s->image_bg), 0);
    nn_media_card_set_badge(card, badge);

    lv_obj_t *body = lv_obj_create(card);
    lv_obj_remove_style_all(body);
    lv_obj_remove_flag(body, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(body, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(body, s->padding, 0);
    lv_obj_set_style_pad_row(body, t->space_2xs, 0);

    lv_obj_t *heading = lv_label_create(body);
    lv_obj_set_width(heading, lv_pct(100));
    lv_obj_set_style_text_font(heading, nn_content_font(t->type_body_size, t->font_weight_medium), 0);
    lv_obj_set_style_text_color(heading, nn_color(s->fg), 0);
    lv_label_set_long_mode(heading, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_max_lines(heading, lines);

    lv_obj_t *detail = lv_label_create(body);
    lv_obj_set_width(detail, lv_pct(100));
    lv_obj_set_style_text_font(detail, nn_content_font(t->type_caption_size, t->font_weight_regular), 0);
    lv_obj_set_style_text_color(detail, nn_color(s->meta), 0);
    lv_label_set_long_mode(detail, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_max_lines(detail, 1);
    nn_media_card_set_text(card, title, meta);
    return card;
}
