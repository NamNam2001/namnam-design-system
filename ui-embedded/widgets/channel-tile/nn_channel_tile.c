#include "nn_channel_tile.h"
#include "nn_content_font.h"
#include "nn_parts.h"

#include <inttypes.h>
#include <string.h>

LV_FONT_DECLARE(nn_font_media_fill_20);
#define STAR u8"\ue838"
#define ON_AIR u8"\ue01d"

/* Children: the picture, the body with title, words and an optional track, then an optional mark. A row has its
 * number before the picture. */
enum { CARD, CARD_NOW, ROW, ROW_NOW, PRESS, ROW_NOW_PRESS, FOCUS, DISABLED, IMAGE, IMAGE_ROW, PHOTO, BODY, NUMBER, TITLE,
       META, ON_NOW, TRACK, FILL, MARK, COUNT };
static lv_style_t st[COUNT];
static bool ready;

static void line_font(lv_style_t *style, int32_t size, uint16_t weight, int32_t height)
{
    const lv_font_t *font = nn_content_font(size, weight);
    int32_t top, bottom;
    nn_line_box(font, height, &top, &bottom);
    lv_style_set_text_font(style, font);
    lv_style_set_pad_top(style, top);
    lv_style_set_pad_bottom(style, bottom);
}

static void styles(const nn_tokens_t *t)
{
    nn_styles(st, COUNT, &ready);
    nn_surface(st + CARD, t->channel_tile_bg, t->channel_tile_radius);
    lv_style_set_border_width(st + CARD, t->stroke_border);
    lv_style_set_border_color(st + CARD, nn_color(t->channel_tile_border));
    lv_style_set_pad_all(st + CARD, t->channel_tile_padding);
    lv_style_set_border_color(st + CARD_NOW, nn_color(t->channel_tile_current_border));
    lv_style_set_border_width(st + CARD_NOW, t->stroke_focus);
    lv_style_set_pad_all(st + CARD_NOW, t->channel_tile_padding - t->stroke_focus + t->stroke_border);
    lv_style_set_height(st + ROW, t->channel_tile_row_height);
    lv_style_set_radius(st + ROW, t->channel_tile_radius);
    lv_style_set_pad_hor(st + ROW, t->space_xs);
    nn_surface(st + ROW_NOW, t->channel_tile_row_current_bg, t->channel_tile_radius);
    lv_style_set_bg_opa(st + PRESS, LV_OPA_COVER);
    lv_style_set_bg_color(st + PRESS, nn_color_over(t->channel_tile_fg, t->channel_tile_bg, t->opacity_state_pressed));
    lv_style_set_bg_color(st + ROW_NOW_PRESS, nn_color_over(t->channel_tile_row_current_state_layer,
        t->channel_tile_row_current_bg, t->opacity_state_pressed));
    lv_style_set_outline_color(st + FOCUS, nn_color(t->focus_ring));
    lv_style_set_outline_width(st + FOCUS, t->stroke_focus);
    lv_style_set_outline_pad(st + FOCUS, -t->stroke_focus);
    lv_style_set_opa(st + DISABLED, t->opacity_state_disabled);
    nn_surface(st + IMAGE, t->channel_tile_image_bg, t->channel_tile_image_radius);
    lv_style_set_text_color(st + IMAGE, nn_color(t->channel_tile_meta));
    lv_style_set_text_font(st + IMAGE, nn_ui_font(NN_FONT_TEXT, t->type_title_size, t->font_weight_regular));
    lv_style_set_size(st + IMAGE, t->channel_tile_image_size, t->channel_tile_image_size);
    lv_style_set_size(st + IMAGE_ROW, t->channel_tile_row_image_size, t->channel_tile_row_image_size);
    lv_style_set_radius(st + PHOTO, t->channel_tile_image_radius);
    lv_style_set_text_color(st + NUMBER, nn_color(t->channel_tile_meta));
    lv_style_set_text_font(st + NUMBER, nn_ui_font(NN_FONT_TEXT, t->type_caption_size, t->font_weight_regular));
    lv_style_set_text_align(st + NUMBER, LV_TEXT_ALIGN_CENTER);
    lv_style_set_width(st + NUMBER, t->space_xl);
    line_font(st + TITLE, t->type_body_size, t->font_weight_medium, t->type_body_line_height);
    lv_style_set_text_color(st + TITLE, nn_color(t->channel_tile_fg));
    line_font(st + META, t->type_caption_size, t->font_weight_regular, t->type_caption_line_height);
    lv_style_set_text_color(st + META, nn_color(t->channel_tile_meta));
    lv_style_set_text_color(st + ON_NOW, nn_color(t->channel_tile_row_current_fg));
    nn_surface(st + TRACK, t->channel_tile_track_bg, t->radius_pill);
    lv_style_set_height(st + TRACK, t->channel_tile_track_height);
    lv_style_set_margin_top(st + TRACK, t->space_2xs);
    nn_surface(st + FILL, t->channel_tile_track_fill, t->radius_pill);
    lv_style_set_text_font(st + MARK, &nn_font_media_fill_20);
    lv_style_set_text_color(st + MARK, nn_color(t->channel_tile_favorite));
}

static bool is_row(lv_obj_t *tile) { return lv_obj_has_flag(tile, LV_OBJ_FLAG_USER_1); }
static lv_obj_t *body(lv_obj_t *tile) { return lv_obj_get_child(tile, is_row(tile) + 1); }

static lv_obj_t *text_line(lv_obj_t *parent, int style, int current)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_add_style(label, st + style, 0);
    if (current) lv_obj_add_style(label, st + current, LV_STATE_CHECKED);
    if (style != NUMBER) {
        lv_obj_set_width(label, lv_pct(100));
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
        lv_label_set_max_lines(label, 1);
    }
    return label;
}

lv_obj_t *nn_channel_tile_create(lv_obj_t *parent, nn_channel_tile_layout_t layout)
{
    nn_ui_register_styles(styles);
    const bool row = layout == NN_CHANNEL_TILE_LAYOUT_ROW;
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *o = lv_button_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_size(o, lv_pct(100), LV_SIZE_CONTENT);
    if (row) lv_obj_add_flag(o, LV_OBJ_FLAG_USER_1);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(o, t->channel_tile_gap, 0);
    lv_obj_set_state_trickle(o, true);
    lv_obj_add_style(o, st + (row ? ROW : CARD), 0);
    if (row) lv_obj_set_height(o, t->channel_tile_row_height);
    lv_obj_add_style(o, st + (row ? ROW_NOW : CARD_NOW), LV_STATE_CHECKED);
    lv_obj_add_style(o, st + PRESS, LV_STATE_PRESSED);
    if (row) lv_obj_add_style(o, st + ROW_NOW_PRESS, LV_STATE_PRESSED | LV_STATE_CHECKED);
    lv_obj_add_style(o, st + FOCUS, LV_STATE_FOCUS_KEY);
    lv_obj_add_style(o, st + DISABLED, LV_STATE_DISABLED);
    if (row) text_line(o, NUMBER, ON_NOW);

    lv_obj_t *plate = lv_obj_create(o);
    lv_obj_remove_style_all(plate);
    lv_obj_remove_flag(plate, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_style(plate, st + IMAGE, 0);
    if (row) lv_obj_add_style(plate, st + IMAGE_ROW, 0);

    lv_obj_t *column = nn_stack(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(column, 1);
    lv_obj_set_state_trickle(column, true);
    text_line(column, TITLE, row ? ON_NOW : 0);
    text_line(column, META, row ? ON_NOW : 0);
    nn_channel_tile_set_image(o, NULL);
    return o;
}

static void set_text(lv_obj_t *label, const char *text)
{
    if (strcmp(lv_label_get_text(label), text)) lv_label_set_text(label, text);
}

static void set_progress(lv_obj_t *tile, int progress)
{
    lv_obj_t *column = body(tile), *track = lv_obj_get_child(column, 2);
    if (progress < 0) {
        if (track) lv_obj_delete(track);
        return;
    }
    if (!track) {
        track = lv_bar_create(column);
        lv_obj_remove_style_all(track);
        lv_obj_remove_flag(track, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_width(track, lv_pct(100));
        lv_obj_add_style(track, st + TRACK, LV_PART_MAIN);
        lv_obj_add_style(track, st + FILL, LV_PART_INDICATOR);
    }
    if (lv_bar_get_value(track) != progress) lv_bar_set_value(track, progress, LV_ANIM_OFF);
}

/* A card shows the star in its top right corner. A row ends in the mark of the running channel, or in the star. */
static void set_mark(lv_obj_t *tile, const char *glyph, bool row)
{
    const int32_t at = row ? 3 : 2;
    lv_obj_t *mark = lv_obj_get_child(tile, at);
    if (!glyph) {
        if (mark) lv_obj_delete(mark);
        return;
    }
    if (!mark) {
        mark = lv_label_create(tile);
        lv_obj_add_style(mark, st + MARK, 0);
        if (row) lv_obj_add_style(mark, st + ON_NOW, LV_STATE_CHECKED);
        else {
            lv_obj_add_flag(mark, LV_OBJ_FLAG_IGNORE_LAYOUT);
            lv_obj_align(mark, LV_ALIGN_TOP_RIGHT, 0, 0);
        }
        lv_obj_set_state(mark, LV_STATE_CHECKED, lv_obj_has_state(tile, LV_STATE_CHECKED));
    }
    if (strcmp(lv_label_get_text(mark), glyph)) lv_label_set_text_static(mark, glyph);
}

void nn_channel_tile_set(lv_obj_t *tile, const nn_channel_tile_content_t *c)
{
    const bool row = is_row(tile);
    const char *name = c->name ? c->name : "";
    lv_obj_t *column = body(tile), *title = lv_obj_get_child(column, 0), *meta = lv_obj_get_child(column, 1);
    char number[24];
    lv_snprintf(number, sizeof(number), "%" PRIu64 "%s", c->number, row ? "" : ". ");
    if (row) {
        set_text(lv_obj_get_child(tile, 0), number);
        set_text(title, name);
    } else {
        const char *shown = lv_label_get_text(title);
        const size_t digits = strlen(number);
        if (strncmp(shown, number, digits) || strcmp(shown + digits, name)) lv_label_set_text_fmt(title, "%s%s", number, name);
    }
    set_text(meta, c->meta ? c->meta : "");
    lv_obj_set_hidden(meta, !c->meta || !*c->meta);
    if (!row) set_progress(tile, c->progress);
    if (c->current != lv_obj_has_state(tile, LV_STATE_CHECKED)) lv_obj_set_state(tile, LV_STATE_CHECKED, c->current);
    set_mark(tile, row && c->current ? ON_AIR : c->favorite ? STAR : NULL, row);
    /* The star keeps its corner, so a long name ends before it. */
    if (!row) lv_obj_set_style_pad_right(title, c->favorite ? nn_ui_tokens()->space_lg : 0, 0);
}

lv_obj_t *nn_channel_tile_image(lv_obj_t *tile) { return lv_obj_get_child(tile, is_row(tile)); }

void nn_channel_tile_set_image(lv_obj_t *tile, const lv_image_dsc_t *image)
{
    lv_obj_t *plate = nn_channel_tile_image(tile), *old = lv_obj_get_child(plate, 0);
    if (old && image && lv_obj_check_type(old, &lv_image_class)) {
        lv_image_set_src(old, image);
        lv_obj_invalidate(old); /* The buffer behind the same descriptor may hold another picture. */
        return;
    }
    if (old && !image && lv_obj_check_type(old, &lv_label_class)) return;
    if (old) lv_obj_delete(old);
    if (!image) {
        lv_obj_center(lv_label_create(plate));
        lv_label_set_text_static(lv_obj_get_child(plate, 0), LV_SYMBOL_VIDEO);
        return;
    }
    lv_obj_t *photo = lv_image_create(plate);
    lv_obj_add_style(photo, st + PHOTO, 0);
    lv_image_set_src(photo, image);
    lv_obj_set_size(photo, lv_pct(100), lv_pct(100));
    lv_image_set_inner_align(photo, LV_IMAGE_ALIGN_COVER);
}

int32_t nn_channel_tile_image_size(nn_channel_tile_layout_t layout)
{
    const nn_tokens_t *t = nn_ui_tokens();
    return layout == NN_CHANNEL_TILE_LAYOUT_ROW ? t->channel_tile_row_image_size : t->channel_tile_image_size;
}
