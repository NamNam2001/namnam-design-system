#include "nn_channel_drawer.h"

#include "nn_button.h"
#include "nn_channel_tile.h"
#include "nn_chips.h"
#include "nn_content_font.h"
#include "nn_empty_state.h"
#include "nn_parts.h"
#include "nn_tv_parts.h"
#include "nn_video_card.h"

#include <stdlib.h>
#include <string.h>

LV_FONT_DECLARE(nn_font_media_28);
#define ICON_CLOSE u8"\ue5cd"

enum { ROWS_MAX = 16, UNBOUND = -1, BYTES_PER_PIXEL = 2 };

typedef struct {
    lv_obj_t *tile;
    int32_t bound; /* Position in the filtered list. */
    /* What the picture was made from, to compare only: a row outlives the list. */
    uintptr_t source;
    uint32_t logo;
    bool stale; /* The picture must be read again. */
    uint32_t pressed; /* Key of the id that the finger went down on, or 0. */
    lv_image_dsc_t small;
} slot_t;

typedef struct {
    nn_channel_drawer_config_t config;
    nn_channel_drawer_place_t *place;
    lv_obj_t *root, *chips, *list, *spacer, *status;
    slot_t slots[ROWS_MAX];
    int32_t slot_count, page_rows, row_height;
    uint16_t *shown; /* Catalog index of every row of the filtered list. */
    int32_t shown_count;
    int status_filter; /* What the status speaks about, or UNBOUND. */
} drawer_t;

static bool video(const drawer_t *d) { return d->config.videos != NULL; }
static const char *copy(const drawer_t *d, const char *en, const char *vi) { return d->config.vi ? vi : en; }

/* ---- Pictures: a row is smaller than a card, and scaling on every redraw would slow the list down. ---- */

static void row_picture(const drawer_t *d, int32_t *width, int32_t *height)
{
    if (video(d)) nn_video_card_row_image_size(width, height);
    else *width = *height = nn_channel_tile_image_size(NN_CHANNEL_TILE_LAYOUT_ROW);
}

/* The middle of the picture that has the shape of the row's, in the row's size. */
static const lv_image_dsc_t *shrink(const drawer_t *d, slot_t *slot, const lv_image_dsc_t *image)
{
    int32_t w, h;
    row_picture(d, &w, &h);
    const int32_t width = (int32_t)image->header.w, height = (int32_t)image->header.h;
    const bool wide = width * h > height * w;
    const int32_t from_w = wide ? height * w / h : width, from_h = wide ? height : width * h / w;
    if (image->header.cf != LV_COLOR_FORMAT_RGB565 || from_w <= w || !image->data) return image;
    if (!slot->small.data) {
        slot->small.data = lv_malloc((size_t)(w * h * BYTES_PER_PIXEL));
        if (!slot->small.data) return image;
    }
    uint16_t *out = (uint16_t *)(uintptr_t)slot->small.data;
    const int32_t left = (width - from_w) / 2, top = (height - from_h) / 2;
    const size_t stride = image->header.stride ? image->header.stride : (size_t)width * BYTES_PER_PIXEL;
    for (int32_t y = 0; y < h; y++) for (int32_t x = 0; x < w; x++) {
        uint32_t red = 0, green = 0, blue = 0, count = 0;
        for (int32_t from_y = y * from_h / h; from_y < (y + 1) * from_h / h + 1 && from_y < from_h; from_y++) {
            const uint16_t *line = (const uint16_t *)(const void *)(image->data + (size_t)(top + from_y) * stride) + left;
            for (int32_t from_x = x * from_w / w; from_x < (x + 1) * from_w / w + 1 && from_x < from_w; from_x++) {
                red += line[from_x] >> 11;
                green += line[from_x] >> 5 & 63u;
                blue += line[from_x] & 31u;
                count++;
            }
        }
        out[y * w + x] = (uint16_t)(red / count << 11 | green / count << 5 | blue / count);
    }
    slot->small.header = (lv_image_header_t){ .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
        .w = (uint16_t)w, .h = (uint16_t)h, .stride = (uint16_t)(w * BYTES_PER_PIXEL) };
    slot->small.data_size = (uint32_t)(w * h * BYTES_PER_PIXEL);
    return &slot->small;
}

/* ---- Rows ---- */

/* From the list that is current now, or NULL. */
static const nn_model_channel_t *channel_at(const drawer_t *d, int32_t position)
{
    const nn_model_channel_catalog_t *catalog = d->config.channels(d->config.ctx);
    if (position < 0 || position >= d->shown_count || !catalog || d->shown[position] >= catalog->channels_count) return NULL;
    return catalog->channels + d->shown[position];
}

static const nn_model_video_item_t *video_at(const drawer_t *d, int32_t position)
{
    const nn_model_video_feed_t *feed = d->config.videos(d->config.ctx);
    return position >= 0 && position < d->shown_count && feed && (size_t)position < feed->items_count ?
        feed->items + position : NULL;
}

static void set_picture(const drawer_t *d, lv_obj_t *tile, const lv_image_dsc_t *image)
{
    if (video(d)) nn_video_card_row_set_image(tile, image);
    else nn_channel_tile_set_image(tile, image);
}

static void clear_picture(const drawer_t *d, slot_t *slot)
{
    if (slot->source) set_picture(d, slot->tile, NULL);
    slot->source = 0;
    slot->logo = 0;
}

static void fill_channel(const drawer_t *d, lv_obj_t *tile, const nn_model_channel_t *channel)
{
    const nn_model_tv_state_t *state = d->config.state(d->config.ctx);
    const char *current = d->config.current(d->config.ctx);
    nn_channel_tile_set(tile, &(nn_channel_tile_content_t){
        .number = channel->number, .name = channel->name,
        .meta = channel->has_now ? channel->now : channel->group ? nn_tv_group_label(channel->group, d->config.vi) : NULL,
        .progress = -1, .favorite = nn_tv_favorite(state, channel->id),
        .current = current && !strcmp(current, channel->id),
    });
}

static void fill_video(const drawer_t *d, lv_obj_t *row, const nn_model_video_item_t *item)
{
    char duration[24] = "";
    if (item->has_duration_s) nn_video_card_duration(duration, sizeof(duration), item->duration_s * 1000);
    nn_video_card_row_set(row, item->title, item->live ? copy(d, "LIVE", u8"Tr\u1ef1c ti\u1ebfp") : duration);
}

static void bind(drawer_t *d, slot_t *slot, int32_t position)
{
    const nn_model_channel_t *channel = video(d) ? NULL : channel_at(d, position);
    const nn_model_video_item_t *item = video(d) ? video_at(d, position) : NULL;
    const bool used = channel || item;
    const bool moved = slot->bound != position;
    slot->bound = used ? position : UNBOUND;
    if (lv_obj_has_flag(slot->tile, LV_OBJ_FLAG_HIDDEN) == used) lv_obj_set_hidden(slot->tile, !used);
    if (!used) {
        clear_picture(d, slot);
        return;
    }
    if (item) fill_video(d, slot->tile, item);
    else fill_channel(d, slot->tile, channel);
    const nn_model_image_handle_t handle = item ? item->thumb : channel->logo;
    const lv_image_dsc_t *image = handle && d->config.image ? d->config.image(d->config.ctx, handle) : NULL;
    const uint32_t logo = handle ? nn_text_key(NN_TEXT_KEY, handle) : 0;
    if (moved || slot->stale || (uintptr_t)image != slot->source || logo != slot->logo) {
        slot->source = (uintptr_t)image;
        slot->logo = logo;
        slot->stale = false;
        set_picture(d, slot->tile, image ? shrink(d, slot, image) : NULL);
    }
    if (moved) lv_obj_set_y(slot->tile, position * d->row_height);
}

static void bind_all(drawer_t *d)
{
    for (int32_t i = 0; i < d->slot_count; i++) {
        const int32_t position = d->place->top + i;
        bind(d, d->slots + position % d->slot_count, position);
    }
}

/* The first row that may be on top, so that the list ends at its last row. */
static int32_t last_top(const drawer_t *d)
{
    return LV_MAX(d->shown_count - d->page_rows, 0);
}

static void move_to(drawer_t *d, int32_t top)
{
    top = LV_CLAMP(0, top, last_top(d));
    lv_obj_update_layout(d->list);
    lv_obj_scroll_to_y(d->list, top * d->row_height, LV_ANIM_OFF);
    d->place->top = lv_obj_get_scroll_y(d->list) / d->row_height;
    bind_all(d);
}

static void scrolled(lv_event_t *event)
{
    drawer_t *d = lv_event_get_user_data(event);
    const int32_t top = LV_CLAMP(0, lv_obj_get_scroll_y(d->list) / d->row_height, LV_MAX(d->shown_count - 1, 0));
    if (top == d->place->top) return;
    d->place->top = top;
    bind_all(d);
}

/* A row stays under the finger while a refresh may give it another item. Such a tap chooses nothing. */
static void picked(lv_event_t *event)
{
    drawer_t *d = lv_event_get_user_data(event);
    const lv_obj_t *tile = lv_event_get_current_target(event);
    int32_t i = 0;
    while (i < d->slot_count && d->slots[i].tile != tile) i++;
    if (i == d->slot_count) return;
    slot_t *slot = d->slots + i;
    const nn_model_video_item_t *item = video(d) ? video_at(d, slot->bound) : NULL;
    const nn_model_channel_t *channel = video(d) ? NULL : channel_at(d, slot->bound);
    const char *id = item ? item->id : channel ? channel->id : NULL;
    const uint32_t key = id ? nn_text_key(NN_TEXT_KEY, id) : 0;
    if (lv_event_get_code(event) == LV_EVENT_PRESSED) slot->pressed = key;
    else if (id && key == slot->pressed) d->config.pick(d->config.ctx, id); /* The owner may close the drawer. */
}

static void build_rows(drawer_t *d)
{
    lv_obj_update_layout(d->root);
    const int32_t view = lv_obj_get_content_height(d->list);
    d->page_rows = LV_CLAMP(1, view / d->row_height, ROWS_MAX - 2);
    /* While it scrolls, a part of one more row shows at either end. */
    d->slot_count = d->page_rows + 2;
    for (int32_t i = 0; i < d->slot_count; i++) {
        lv_obj_t *tile = d->slots[i].tile = video(d) ? nn_video_card_row_create(d->list) :
            nn_channel_tile_create(d->list, NN_CHANNEL_TILE_LAYOUT_ROW);
        d->slots[i].bound = UNBOUND;
        lv_obj_add_event_cb(tile, picked, LV_EVENT_PRESSED, d);
        lv_obj_add_event_cb(tile, picked, LV_EVENT_CLICKED, d);
    }
}

/* ---- Filter and status ---- */

static void filter_changed(lv_event_t *event)
{
    drawer_t *d = lv_event_get_user_data(event);
    d->place->filter = (size_t)lv_obj_get_index(lv_event_get_current_target(event));
    d->place->top = 0;
    for (int32_t i = 0; i < d->slot_count; i++) d->slots[i].bound = UNBOUND;
    nn_channel_drawer_refresh(d->root);
    move_to(d, 0);
}

static nn_tv_groups_t build_chips(drawer_t *d, const nn_model_channel_catalog_t *catalog)
{
    const nn_tv_groups_t groups = nn_tv_groups(catalog);
    nn_tv_chips(d->chips, &groups, d->config.vi, filter_changed, d);
    if (d->place->filter >= NN_TV_FILTER_GROUPS + groups.count) d->place->filter = NN_TV_FILTER_ALL;
    return groups;
}

static void retry(lv_event_t *event)
{
    drawer_t *d = lv_event_get_user_data(event);
    d->config.retry(d->config.ctx);
}

static lv_obj_t *video_status(drawer_t *d, int about)
{
    const bool failed = about == 3;
    return nn_empty_state_create(d->list, failed ? NN_EMPTY_STATE_ERROR : NN_EMPTY_STATE_EMPTY, NULL,
        failed ? copy(d, "Could not load", u8"Kh\u00f4ng t\u1ea3i \u0111\u01b0\u1ee3c") :
        copy(d, "Nothing comes next", u8"Ch\u01b0a c\u00f3 b\u00e0i ti\u1ebfp theo"), NULL,
        failed ? copy(d, "Retry", u8"Th\u1eed l\u1ea1i") : NULL, retry, d);
}

static void show_status(drawer_t *d, bool loading)
{
    const bool favorites = d->place->filter == NN_TV_FILTER_FAVORITES;
    const bool failed = video(d) && d->config.failed(d->config.ctx);
    const int about = d->shown_count ? UNBOUND : failed ? 3 : loading ? 0 : favorites ? 1 : 2;
    if (about == d->status_filter) return;
    d->status_filter = about;
    if (d->status) lv_obj_delete(d->status);
    d->status = NULL;
    if (about == UNBOUND) return;
    d->status = video(d) && about ? video_status(d, about) : about ? nn_tv_nothing(d->list, d->place->filter, d->config.vi) :
        nn_empty_state_create(d->list, NN_EMPTY_STATE_LOADING, NULL, copy(d, "Loading", u8"\u0110ang t\u1ea3i"),
                              NULL, NULL, NULL, NULL);
    lv_obj_center(d->status);
}

static void refresh_videos(drawer_t *d)
{
    const nn_model_video_feed_t *feed = d->config.videos(d->config.ctx);
    d->shown_count = feed ? (int32_t)feed->items_count : 0;
    show_status(d, !feed);
    lv_obj_set_height(d->spacer, LV_MAX(d->shown_count * d->row_height, 1));
    if (!d->place->started || d->place->top > last_top(d)) move_to(d, d->place->started ? last_top(d) : 0);
    else bind_all(d);
    d->place->started = feed != NULL;
}

void nn_channel_drawer_refresh(lv_obj_t *root)
{
    drawer_t *d = lv_obj_get_user_data(root);
    if (video(d)) {
        refresh_videos(d);
        return;
    }
    const nn_model_channel_catalog_t *catalog = d->config.channels(d->config.ctx);
    const size_t total = catalog ? catalog->channels_count : 0;
    const nn_tv_groups_t groups = catalog ? build_chips(d, catalog) : (nn_tv_groups_t){0};
    lv_free(d->shown);
    d->shown = total ? lv_malloc(total * sizeof(*d->shown)) : NULL;
    d->shown_count = 0;
    int32_t current = 0;
    const nn_model_tv_state_t *state = d->config.state(d->config.ctx);
    const char *current_id = d->config.current(d->config.ctx);
    for (size_t i = 0; d->shown && i < total; i++) {
        if (!nn_tv_matches(catalog->channels + i, d->place->filter, &groups, state)) continue;
        if (current_id && !strcmp(catalog->channels[i].id, current_id)) current = d->shown_count;
        d->shown[d->shown_count++] = (uint16_t)i;
    }
    show_status(d, !catalog);
    lv_obj_set_height(d->spacer, LV_MAX(d->shown_count * d->row_height, 1));
    if (!d->place->started && catalog) {
        d->place->started = true;
        nn_chips_select(d->chips, d->place->filter);
        move_to(d, current - (d->page_rows - 1) / 2);
        return;
    }
    nn_chips_select(d->chips, d->place->filter);
    if (d->place->top > last_top(d)) move_to(d, last_top(d));
    else bind_all(d);
}

/* ---- Frame ---- */

static void close_drawer(lv_event_t *event)
{
    drawer_t *d = lv_event_get_user_data(event);
    d->config.close(d->config.ctx);
}

static void release(lv_event_t *event)
{
    drawer_t *d = lv_event_get_user_data(event);
    for (int32_t i = 0; i < d->slot_count; i++) lv_free((void *)(uintptr_t)d->slots[i].small.data);
    lv_free(d->shown);
    lv_free(d);
}

static lv_obj_t *label(lv_obj_t *parent, const char *text, int32_t size, uint16_t weight, uint32_t color)
{
    lv_obj_t *words = lv_label_create(parent);
    const lv_font_t *font = nn_content_font(size, weight);
    lv_obj_set_style_text_font(words, font, 0);
    lv_obj_set_style_text_color(words, nn_color(color), 0);
    lv_obj_set_style_translate_y(words, nn_content_font_center_shift(font), 0);
    lv_label_set_text(words, text);
    return words;
}

static void build_header(drawer_t *d)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *header = nn_stack(d->root, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_left(header, t->space_md, 0);
    lv_obj_t *title = label(header, video(d) ? copy(d, "Up next", u8"Ti\u1ebfp theo") :
                            copy(d, "Channels", u8"Ch\u1ecdn k\u00eanh"), t->type_body_size,
                            t->font_weight_semibold, t->text_primary);
    lv_obj_set_flex_grow(title, 1);
    lv_obj_t *close = nn_button_create(header);
    nn_button_set_variant(close, NN_BUTTON_VARIANT_GHOST);
    nn_button_set_size(close, NN_BUTTON_SIZE_SM);
    nn_button_set_icon(close, ICON_CLOSE);
    lv_obj_set_style_text_font(lv_obj_get_child(close, 0), &nn_font_media_28, 0);
    lv_obj_add_event_cb(close, close_drawer, LV_EVENT_CLICKED, d);
}

lv_obj_t *nn_channel_drawer_create(lv_obj_t *parent, const nn_channel_drawer_config_t *config,
                                   nn_channel_drawer_place_t *place)
{
    const nn_tokens_t *t = nn_ui_tokens();
    drawer_t *d = lv_malloc_zeroed(sizeof(*d));
    if (!d) return NULL;
    d->config = *config;
    d->place = place;
    d->status_filter = UNBOUND;
    d->row_height = video(d) ? t->video_card_row_height : t->channel_tile_row_height;
    d->root = nn_stack(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_user_data(d->root, d);
    lv_obj_add_event_cb(d->root, release, LV_EVENT_DELETE, d);
    lv_obj_add_flag(d->root, LV_OBJ_FLAG_CLICKABLE); /* A tap beside the rows must not reach the picture. */
    lv_obj_set_size(d->root, t->layout_drawer_width, lv_pct(100));
    lv_obj_align(d->root, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(d->root, nn_color(t->bg_surface_1), 0);
    lv_obj_set_style_bg_opa(d->root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(d->root, nn_color(t->border_default), 0);
    lv_obj_set_style_border_width(d->root, t->stroke_border, 0);
    lv_obj_set_style_border_side(d->root, LV_BORDER_SIDE_LEFT, 0);
    build_header(d);
    if (!video(d)) {
        d->chips = nn_chips_create(d->root);
        lv_obj_set_style_pad_hor(d->chips, t->space_xs, 0);
    }

    d->list = lv_obj_create(d->root);
    lv_obj_remove_style_all(d->list);
    lv_obj_remove_flag(d->list, LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_width(d->list, lv_pct(100));
    lv_obj_set_flex_grow(d->list, 1);
    lv_obj_set_style_pad_hor(d->list, t->space_xs, 0);
    lv_obj_set_scroll_dir(d->list, LV_DIR_VER);
    lv_obj_set_style_bg_color(d->list, nn_color(t->border_strong), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(d->list, LV_OPA_COVER, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(d->list, t->space_2xs, LV_PART_SCROLLBAR);
    lv_obj_set_scrollbar_mode(d->list, LV_SCROLLBAR_MODE_ACTIVE);
    d->spacer = nn_stack(d->list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_width(d->spacer, 1);
    lv_obj_add_event_cb(d->list, scrolled, LV_EVENT_SCROLL, d);
    build_rows(d);
    nn_channel_drawer_refresh(d->root);
    if (place->started) move_to(d, place->top);
    return d->root;
}

void nn_channel_drawer_forget_picture(lv_obj_t *root, nn_model_image_handle_t handle)
{
    drawer_t *d = lv_obj_get_user_data(root);
    const uint32_t logo = nn_text_key(NN_TEXT_KEY, handle);
    for (int32_t i = 0; i < d->slot_count; i++) d->slots[i].stale |= d->slots[i].logo == logo;
}

size_t nn_channel_drawer_first(lv_obj_t *drawer)
{
    const drawer_t *d = lv_obj_get_user_data(drawer);
    if (video(d)) return d->shown_count ? (size_t)LV_CLAMP(0, d->place->top, d->shown_count - 1) : 0;
    return d->shown_count ? d->shown[LV_CLAMP(0, d->place->top, d->shown_count - 1)] : 0;
}

lv_obj_t *nn_channel_drawer_list(lv_obj_t *drawer) { return ((drawer_t *)lv_obj_get_user_data(drawer))->list; }
