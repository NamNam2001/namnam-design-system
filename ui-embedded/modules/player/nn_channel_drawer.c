#include "nn_channel_drawer.h"

#include "nn_button.h"
#include "nn_channel_tile.h"
#include "nn_chips.h"
#include "nn_content_font.h"
#include "nn_empty_state.h"
#include "nn_parts.h"
#include "nn_tv_parts.h"

#include <stdlib.h>
#include <string.h>

LV_FONT_DECLARE(nn_font_media_28);
#define ICON_CLOSE u8"\ue5cd"
#define ICON_UP u8"\ue316"
#define ICON_DOWN u8"\ue313"

enum { ROWS_MAX = 16, UNBOUND = -1, BYTES_PER_PIXEL = 2 };

typedef struct {
    lv_obj_t *tile;
    int32_t bound; /* Position in the filtered list. */
    /* What the picture was made from, to compare only: a row outlives the list. */
    uintptr_t source;
    uint32_t logo;
    bool stale; /* The picture must be read again. */
    lv_image_dsc_t small;
} slot_t;

typedef struct {
    nn_channel_drawer_config_t config;
    nn_channel_drawer_place_t *place;
    lv_obj_t *root, *chips, *list, *spacer, *status, *page, *up, *down;
    slot_t slots[ROWS_MAX];
    int32_t slot_count, page_rows, row_height;
    uint16_t *shown; /* Catalog index of every row of the filtered list. */
    int32_t shown_count;
    lv_point_t press;
    bool flicked;
    int status_filter; /* What the status speaks about, or UNBOUND. */
} drawer_t;

static const char *copy(const drawer_t *d, const char *en, const char *vi) { return d->config.vi ? vi : en; }

/* ---- Pictures: a row is smaller than a card, and scaling on every redraw would slow the list down. ---- */

static const lv_image_dsc_t *shrink(slot_t *slot, const lv_image_dsc_t *image, int32_t size)
{
    const int32_t width = (int32_t)image->header.w, height = (int32_t)image->header.h;
    const int32_t side = LV_MIN(width, height);
    if (image->header.cf != LV_COLOR_FORMAT_RGB565 || side <= size || !image->data) return image;
    if (!slot->small.data) {
        slot->small.data = lv_malloc((size_t)(size * size * BYTES_PER_PIXEL));
        if (!slot->small.data) return image;
    }
    uint16_t *out = (uint16_t *)(uintptr_t)slot->small.data;
    const int32_t left = (width - side) / 2, top = (height - side) / 2;
    const size_t stride = image->header.stride ? image->header.stride : (size_t)width * BYTES_PER_PIXEL;
    for (int32_t y = 0; y < size; y++) for (int32_t x = 0; x < size; x++) {
        uint32_t red = 0, green = 0, blue = 0, count = 0;
        for (int32_t from_y = y * side / size; from_y < (y + 1) * side / size + 1 && from_y < side; from_y++) {
            const uint16_t *line = (const uint16_t *)(const void *)(image->data + (size_t)(top + from_y) * stride) + left;
            for (int32_t from_x = x * side / size; from_x < (x + 1) * side / size + 1 && from_x < side; from_x++) {
                red += line[from_x] >> 11;
                green += line[from_x] >> 5 & 63u;
                blue += line[from_x] & 31u;
                count++;
            }
        }
        out[y * size + x] = (uint16_t)(red / count << 11 | green / count << 5 | blue / count);
    }
    slot->small.header = (lv_image_header_t){ .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
        .w = (uint16_t)size, .h = (uint16_t)size, .stride = (uint16_t)(size * BYTES_PER_PIXEL) };
    slot->small.data_size = (uint32_t)(size * size * BYTES_PER_PIXEL);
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

static void clear_picture(slot_t *slot)
{
    if (slot->source) nn_channel_tile_set_image(slot->tile, NULL);
    slot->source = 0;
    slot->logo = 0;
}

static void bind(drawer_t *d, slot_t *slot, int32_t position)
{
    const nn_model_channel_t *channel = channel_at(d, position);
    const bool used = channel != NULL;
    const bool moved = slot->bound != position;
    slot->bound = used ? position : UNBOUND;
    if (lv_obj_has_flag(slot->tile, LV_OBJ_FLAG_HIDDEN) == used) lv_obj_set_hidden(slot->tile, !used);
    if (!used) {
        clear_picture(slot);
        return;
    }
    const nn_model_tv_state_t *state = d->config.state(d->config.ctx);
    const char *current = d->config.current(d->config.ctx);
    const nn_channel_tile_content_t content = {
        .number = channel->number, .name = channel->name,
        .meta = channel->has_now ? channel->now : channel->group ? nn_tv_group_label(channel->group, d->config.vi) : NULL,
        .progress = -1, .favorite = nn_tv_favorite(state, channel->id),
        .current = current && !strcmp(current, channel->id),
    };
    nn_channel_tile_set(slot->tile, &content);
    const lv_image_dsc_t *image = channel->logo && d->config.image ? d->config.image(d->config.ctx, channel->logo) : NULL;
    const uint32_t logo = channel->logo ? nn_text_key(NN_TEXT_KEY, channel->logo) : 0;
    if (moved || slot->stale || (uintptr_t)image != slot->source || logo != slot->logo) {
        slot->source = (uintptr_t)image;
        slot->logo = logo;
        slot->stale = false;
        nn_channel_tile_set_image(slot->tile, image ?
            shrink(slot, image, nn_channel_tile_image_size(NN_CHANNEL_TILE_LAYOUT_ROW)) : NULL);
    }
    if (moved) lv_obj_set_y(slot->tile, (d->config.paged ? position - d->place->top : position) * d->row_height);
}

static void bind_all(drawer_t *d)
{
    for (int32_t i = 0; i < d->slot_count; i++) {
        const int32_t position = d->place->top + i;
        bind(d, d->slots + position % d->slot_count, position);
    }
    if (!d->config.paged) return;
    const int32_t pages = LV_MAX((d->shown_count + d->page_rows - 1) / d->page_rows, 1);
    const int32_t page = d->place->top / d->page_rows;
    lv_label_set_text_fmt(d->page, "%d / %d", (int)page + 1, (int)pages);
    lv_obj_set_state(d->up, LV_STATE_DISABLED, page == 0);
    lv_obj_set_state(d->down, LV_STATE_DISABLED, page + 1 >= pages);
}

/* The first row that may be on top, so that the list ends at its last row. */
static int32_t last_top(const drawer_t *d)
{
    if (d->config.paged) return d->shown_count ? (d->shown_count - 1) / d->page_rows * d->page_rows : 0;
    return LV_MAX(d->shown_count - d->page_rows, 0);
}

static void move_to(drawer_t *d, int32_t top)
{
    top = LV_CLAMP(0, top, last_top(d));
    if (d->config.paged) {
        d->place->top = top / d->page_rows * d->page_rows;
        for (int32_t i = 0; i < d->slot_count; i++) d->slots[i].bound = UNBOUND;
    } else {
        lv_obj_update_layout(d->list);
        lv_obj_scroll_to_y(d->list, top * d->row_height, LV_ANIM_OFF);
        d->place->top = lv_obj_get_scroll_y(d->list) / d->row_height;
    }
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

static void turn(drawer_t *d, int direction)
{
    const int32_t top = d->place->top + direction * d->page_rows;
    if (top >= 0 && top <= last_top(d)) move_to(d, top);
}
static void page_up(lv_event_t *event) { turn(lv_event_get_user_data(event), -1); }
static void page_down(lv_event_t *event) { turn(lv_event_get_user_data(event), 1); }

/* Paged list: a flick turns the page. The rows pass their contacts on to the list. */
static void touched(lv_event_t *event)
{
    drawer_t *d = lv_event_get_user_data(event);
    lv_indev_t *input = lv_indev_active();
    if (!input) return;
    lv_point_t at;
    lv_indev_get_point(input, &at);
    if (lv_event_get_code(event) == LV_EVENT_PRESSED) {
        d->press = at;
        d->flicked = false;
    } else if (abs(at.y - d->press.y) >= nn_ui_tokens()->gesture_cross) {
        d->flicked = true; /* The row under the finger is not chosen. */
        turn(d, at.y < d->press.y ? 1 : -1);
    }
}

static void picked(lv_event_t *event)
{
    drawer_t *d = lv_event_get_user_data(event);
    const lv_obj_t *tile = lv_event_get_current_target(event);
    if (d->flicked) {
        d->flicked = false;
        return;
    }
    for (int32_t i = 0; i < d->slot_count; i++) {
        if (d->slots[i].tile != tile || d->slots[i].bound == UNBOUND) continue;
        const nn_model_channel_t *channel = channel_at(d, d->slots[i].bound);
        if (channel) d->config.pick(d->config.ctx, channel->id);
        return; /* The owner may have closed the drawer. */
    }
}

static void build_rows(drawer_t *d)
{
    lv_obj_update_layout(d->root);
    const int32_t view = lv_obj_get_content_height(d->list);
    d->page_rows = LV_CLAMP(1, view / d->row_height, ROWS_MAX - 2);
    /* While it scrolls, a part of one more row shows at either end. */
    d->slot_count = d->config.paged ? d->page_rows : d->page_rows + 2;
    for (int32_t i = 0; i < d->slot_count; i++) {
        lv_obj_t *tile = d->slots[i].tile = nn_channel_tile_create(d->list, NN_CHANNEL_TILE_LAYOUT_ROW);
        d->slots[i].bound = UNBOUND;
        lv_obj_add_event_cb(tile, picked, LV_EVENT_CLICKED, d);
        if (!d->config.paged) continue;
        lv_obj_add_event_cb(tile, touched, LV_EVENT_PRESSED, d);
        lv_obj_add_event_cb(tile, touched, LV_EVENT_RELEASED, d);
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

static void show_status(drawer_t *d, bool loading)
{
    const bool favorites = d->place->filter == NN_TV_FILTER_FAVORITES;
    const int about = d->shown_count ? UNBOUND : loading ? 0 : favorites ? 1 : 2;
    if (about == d->status_filter) return;
    d->status_filter = about;
    if (d->status) lv_obj_delete(d->status);
    d->status = NULL;
    if (about == UNBOUND) return;
    d->status = !loading ? nn_tv_nothing(d->list, d->place->filter, d->config.vi) :
        nn_empty_state_create(d->list, NN_EMPTY_STATE_LOADING, NULL, copy(d, "Loading", u8"\u0110ang t\u1ea3i"),
                              NULL, NULL, NULL, NULL);
    lv_obj_center(d->status);
}

void nn_channel_drawer_refresh(lv_obj_t *root)
{
    drawer_t *d = lv_obj_get_user_data(root);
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
    lv_obj_set_height(d->spacer, d->config.paged ? 1 : LV_MAX(d->shown_count * d->row_height, 1));
    if (!d->place->started && catalog) {
        d->place->started = true;
        nn_chips_select(d->chips, d->place->filter);
        move_to(d, current - (d->config.paged ? 0 : (d->page_rows - 1) / 2));
        return;
    }
    nn_chips_select(d->chips, d->place->filter);
    if (d->place->top > last_top(d)) move_to(d, last_top(d));
    else bind_all(d);
}

/* ---- Frame ---- */

static lv_obj_t *icon_button(drawer_t *d, lv_obj_t *parent, const char *icon, lv_event_cb_t click)
{
    lv_obj_t *button = nn_button_create(parent);
    nn_button_set_variant(button, NN_BUTTON_VARIANT_GHOST);
    nn_button_set_size(button, NN_BUTTON_SIZE_SM);
    nn_button_set_icon(button, icon);
    lv_obj_set_style_text_font(lv_obj_get_child(button, 0), &nn_font_media_28, 0);
    lv_obj_add_event_cb(button, click, LV_EVENT_CLICKED, d);
    return button;
}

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
    lv_obj_t *title = label(header, copy(d, "Channels", u8"Ch\u1ecdn k\u00eanh"), t->type_body_size,
                            t->font_weight_semibold, t->text_primary);
    lv_obj_set_flex_grow(title, 1);
    if (d->config.paged) {
        d->up = icon_button(d, header, ICON_UP, page_up);
        d->down = icon_button(d, header, ICON_DOWN, page_down);
    }
    icon_button(d, header, ICON_CLOSE, close_drawer);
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
    d->row_height = t->channel_tile_row_height;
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
    d->chips = nn_chips_create(d->root);
    lv_obj_set_style_pad_hor(d->chips, t->space_xs, 0);

    d->list = lv_obj_create(d->root);
    lv_obj_remove_style_all(d->list);
    lv_obj_remove_flag(d->list, LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_width(d->list, lv_pct(100));
    lv_obj_set_flex_grow(d->list, 1);
    lv_obj_set_style_pad_hor(d->list, t->space_xs, 0);
    lv_obj_set_scroll_dir(d->list, LV_DIR_VER);
    lv_obj_set_scrollable(d->list, !config->paged);
    lv_obj_set_style_bg_color(d->list, nn_color(t->border_strong), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(d->list, LV_OPA_COVER, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(d->list, t->space_2xs, LV_PART_SCROLLBAR);
    lv_obj_set_scrollbar_mode(d->list, LV_SCROLLBAR_MODE_ACTIVE);
    d->spacer = nn_stack(d->list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_width(d->spacer, 1);
    if (config->paged) {
        d->page = label(d->root, "1 / 1", t->type_caption_size, t->font_weight_regular, t->text_secondary);
        lv_obj_set_style_pad_ver(d->page, t->space_2xs, 0);
        lv_obj_add_event_cb(d->list, touched, LV_EVENT_PRESSED, d);
        lv_obj_add_event_cb(d->list, touched, LV_EVENT_RELEASED, d);
    } else {
        lv_obj_add_event_cb(d->list, scrolled, LV_EVENT_SCROLL, d);
    }
    build_rows(d);
    nn_channel_drawer_refresh(d->root);
    if (!config->paged && place->started) move_to(d, place->top);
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
    return d->shown_count ? d->shown[LV_CLAMP(0, d->place->top, d->shown_count - 1)] : 0;
}

lv_obj_t *nn_channel_drawer_list(lv_obj_t *drawer) { return ((drawer_t *)lv_obj_get_user_data(drawer))->list; }
