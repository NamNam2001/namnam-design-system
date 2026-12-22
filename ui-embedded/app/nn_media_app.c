#include "nn_media_app.h"

#include "nn_app_header.h"
#include "nn_channel_drawer.h"
#include "nn_channel_tile.h"
#include "nn_chat_keyboard.h"
#include "nn_chips.h"
#include "nn_empty_state.h"
#include "nn_media_card.h"
#include "nn_parts.h"
#include "nn_tv_parts.h"
#include "nn_video_card.h"
#include <string.h>

enum { QUERY_CHARS = 100, ID_BYTES = 480, COLUMNS = 3, LOADING_TILES = 9, SECONDS_PER_MINUTE = 60 };

struct nn_media_app {
    nn_media_config_t config;
    nn_model_media_kind_t kind;
    nn_model_video_feed_t feed;
    nn_model_channel_catalog_t channels;
    nn_media_catalog_state_t state;
    nn_player_lvgl_t *player;
    lv_obj_t *root, *catalog, *results, *field, *keys, *clear_button;
    lv_obj_t *time, *network, *chips, *nothing;
    nn_model_media_device_t device;
    nn_model_tv_state_t tv;
    size_t filter;
    nn_player_media_t opened_media; /* Texts of its own below. The picture is looked up when it is needed. */
    char opened_title[ID_BYTES + 1], opened_now[ID_BYTES + 1];
    char session_id[ID_BYTES + 1], last_channel[ID_BYTES + 1];
    bool channels_known; /* False while the TV list loads. */
    bool adopted; /* Only the player is shown, without a catalog. */
};

static const char *copy(nn_media_app_t *app, const char *en, const char *vi)
{
    return app->config.vi ? vi : en;
}

static lv_obj_t *box(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return obj;
}

static const lv_image_dsc_t *image(nn_media_app_t *app, nn_model_image_handle_t handle)
{
    return handle && app->config.image ? app->config.image(app->config.ctx, handle) : NULL;
}

static nn_player_media_t catalog_media(nn_media_app_t *app, nn_model_media_kind_t kind, const char *id)
{
    if (kind == NN_MODEL_MEDIA_KIND_YT) {
        for (size_t i = 0; i < app->feed.items_count; i++) {
            const nn_model_video_item_t *item = app->feed.items + i;
            if (!strcmp(id, item->id)) return (nn_player_media_t){ .title = item->title,
                .image = image(app, item->thumb), .live = item->live, .handle = item->thumb };
        }
    } else {
        for (size_t i = 0; i < app->channels.channels_count; i++) {
            const nn_model_channel_t *item = app->channels.channels + i;
            if (!strcmp(id, item->id)) return (nn_player_media_t){ .title = item->name,
                .now = item->has_now ? item->now : NULL, .image = image(app, item->logo),
                .number = item->number, .live = true, .handle = item->logo };
        }
    }
    return (nn_player_media_t){ .title = id };
}

static nn_player_media_t lookup(void *context, nn_model_media_kind_t kind, const char *id)
{
    nn_media_app_t *app = context;
    const nn_player_media_t current = catalog_media(app, kind, id);
    if (strcmp(id, app->session_id)) return current;
    nn_player_media_t opened = app->opened_media;
    opened.image = current.image;
    opened.handle = current.handle;
    return opened;
}

static void exiting_player(void *context)
{
    nn_media_app_t *app = context;
    if (!app->adopted) lv_obj_remove_flag(app->catalog, LV_OBJ_FLAG_HIDDEN);
}

static void send_player(void *context, const nn_player_intent_t *intent)
{
    nn_media_app_t *app = context;
    if (app->config.control && app->config.control(app->config.control_ctx, intent)) return;
    if (app->config.send) app->config.send(app->config.ctx, app, intent);
}

static void open_controls(lv_event_t *event)
{
    send_player(lv_event_get_user_data(event), &(nn_player_intent_t){ .kind = NN_MEDIA_QUICK_CONTROLS });
}

static const nn_model_channel_catalog_t *player_channels(void *context)
{
    const nn_media_app_t *app = context;
    return app->channels_known ? &app->channels : NULL;
}

static const lv_image_dsc_t *player_image(void *context, nn_model_image_handle_t handle) { return image(context, handle); }

static void draw(nn_media_app_t *app);

static size_t item_count(const nn_media_app_t *app)
{
    if (app->state != NN_MEDIA_CATALOG_READY) return 0;
    return app->kind == NN_MODEL_MEDIA_KIND_TV ? app->channels.channels_count : app->feed.items_count;
}

static bool tv_list(const nn_media_app_t *app)
{
    return app->results && app->kind == NN_MODEL_MEDIA_KIND_TV && app->state == NN_MEDIA_CATALOG_READY;
}

/* The outline stands on what was watched here last, or before this start of the panel. */
static const char *marked_channel(const nn_media_app_t *app)
{
    return *app->last_channel ? app->last_channel : app->tv.has_last_id ? app->tv.last_id : "";
}

static void fill_tile(nn_media_app_t *app, lv_obj_t *tile, const nn_model_channel_t *channel)
{
    nn_channel_tile_set(tile, &(nn_channel_tile_content_t){
        .number = channel->number, .name = channel->name,
        .meta = channel->has_now ? channel->now : channel->group ? nn_tv_group_label(channel->group, app->config.vi) : NULL,
        .progress = nn_tv_progress(channel, &app->device), .favorite = nn_tv_favorite(&app->tv, channel->id),
        .current = !strcmp(channel->id, marked_channel(app)),
    });
}

/* A tile outlives a list with the same channels, so it remembers its picture by a key. */
static void set_logo(nn_media_app_t *app, lv_obj_t *tile, const nn_model_channel_t *channel, bool always)
{
    const lv_image_dsc_t *next = image(app, channel->logo);
    const uintptr_t key = channel->logo ? nn_text_key(NN_TEXT_KEY, channel->logo) : 0;
    lv_obj_t *old = lv_obj_get_child(nn_channel_tile_image(tile), 0);
    const void *shown = lv_obj_check_type(old, &lv_image_class) ? lv_image_get_src(old) : NULL;
    if (!always && shown == next && (uintptr_t)lv_obj_get_user_data(tile) == key) return;
    lv_obj_set_user_data(tile, (void *)key);
    nn_channel_tile_set_image(tile, next);
}

/* A child keeps the index of its channel, so a filter hides tiles and never moves them. */
static void apply_filter(nn_media_app_t *app)
{
    const size_t count = item_count(app);
    const nn_tv_groups_t groups = nn_tv_groups(&app->channels);
    size_t shown = 0;
    for (size_t i = 0; i < count; i++) {
        const bool match = nn_tv_matches(app->channels.channels + i, app->filter, &groups, &app->tv);
        lv_obj_t *tile = lv_obj_get_child(app->results, (int32_t)i);
        if (lv_obj_has_flag(tile, LV_OBJ_FLAG_HIDDEN) == match) lv_obj_set_hidden(tile, !match);
        shown += match;
    }
    if (app->nothing) lv_obj_delete(app->nothing);
    app->nothing = shown ? NULL : nn_tv_nothing(app->results, app->filter, app->config.vi);
    if (!app->nothing) return;
    lv_obj_add_flag(app->nothing, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_center(app->nothing);
}

/* In place, so the list keeps its scroll position, a press and its pictures. */
static void refresh_tiles(nn_media_app_t *app)
{
    if (!tv_list(app)) return;
    const size_t count = item_count(app);
    for (size_t i = 0; i < count; i++) fill_tile(app, lv_obj_get_child(app->results, (int32_t)i), app->channels.channels + i);
}

static void choose_filter(lv_event_t *event)
{
    nn_media_app_t *app = lv_event_get_user_data(event);
    app->filter = (size_t)lv_obj_get_index(lv_event_get_current_target(event));
    nn_chips_select(app->chips, app->filter);
    if (!tv_list(app)) return;
    apply_filter(app);
    lv_obj_scroll_to_y(app->results, 0, LV_ANIM_OFF);
}

static void build_chips(nn_media_app_t *app)
{
    if (!app->chips) return;
    const nn_tv_groups_t groups = nn_tv_groups(&app->channels);
    nn_tv_chips(app->chips, &groups, app->config.vi, choose_filter, app);
    if (app->filter >= NN_TV_FILTER_GROUPS + groups.count) app->filter = NN_TV_FILTER_ALL;
    nn_chips_select(app->chips, app->filter);
}

static void refresh_header(nn_media_app_t *app)
{
    if (!app->time) return;
    char time[8] = "--:--";
    if (app->device.has_now_s) {
        int hour, minute;
        nn_tv_clock(app->device.now_s, &app->device, &hour, &minute);
        lv_snprintf(time, sizeof(time), "%02d:%02d", hour, minute);
    }
    if (strcmp(lv_label_get_text(app->time), time)) lv_label_set_text(app->time, time);
    nn_app_header_set_network(app->network, app->device.online ? NULL : copy(app, "Offline", u8"Ngo\u1ea1i tuy\u1ebfn"), NULL);
}

static void closed_player(void *context)
{
    nn_media_app_t *app = context;
    app->session_id[0] = 0;
    if (lv_obj_has_flag(app->root, LV_OBJ_FLAG_HIDDEN)) return;
    if (app->adopted) {
        nn_media_app_hide(app);
        return;
    }
    lv_obj_remove_flag(app->catalog, LV_OBJ_FLAG_HIDDEN);
    refresh_tiles(app);
    if (tv_list(app)) apply_filter(app); /* A star may have changed. */
}

/* Nothing of the lists and their pictures is used after this. */
static void drop_catalogs(nn_media_app_t *app)
{
    app->feed = (nn_model_video_feed_t){0};
    app->channels = (nn_model_channel_catalog_t){0};
    app->channels_known = false;
    app->opened_media = (nn_player_media_t){0};
}

static void load(nn_media_app_t *app)
{
    if (app->keys) lv_obj_add_flag(app->keys, LV_OBJ_FLAG_HIDDEN);
    app->state = NN_MEDIA_CATALOG_LOADING;
    draw(app);
    if (app->config.load) {
        app->config.load(app->config.ctx, app, app->kind, app->field ? lv_textarea_get_text(app->field) : "");
    }
}

static void submit(lv_event_t *event) { load(lv_event_get_user_data(event)); }

static void clear(lv_event_t *event)
{
    nn_media_app_t *app = lv_event_get_user_data(event);
    lv_textarea_set_text(app->field, "");
    lv_obj_add_flag(app->clear_button, LV_OBJ_FLAG_HIDDEN);
    load(app);
}

static void query_changed(lv_event_t *event)
{
    nn_media_app_t *app = lv_event_get_user_data(event);
    if (*lv_textarea_get_text(app->field)) lv_obj_remove_flag(app->clear_button, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(app->clear_button, LV_OBJ_FLAG_HIDDEN);
}

static void open_keys(lv_event_t *event)
{
    nn_media_app_t *app = lv_event_get_user_data(event);
    if (app->keys) lv_obj_remove_flag(app->keys, LV_OBJ_FLAG_HIDDEN);
}

static void close_catalog(lv_event_t *event)
{
    nn_media_app_hide(lv_event_get_user_data(event));
}

static void copy_text(char *out, size_t size, const char *text)
{
    size_t length = 0;
    while (length < size - 1 && text[length]) length++;
    /* The first byte left out must start a character. */
    while (length && ((unsigned char)text[length] & 0xC0) == 0x80) length--;
    memcpy(out, text, length);
    out[length] = 0;
}

static bool begin_session(nn_media_app_t *app, const char *id, nn_player_media_t media)
{
    const size_t length = strlen(id);
    if (length >= sizeof(app->session_id) || nn_player_lvgl_model(app->player)->phase != NN_PLAYER_CLOSED) return false;
    memcpy(app->session_id, id, length + 1);
    copy_text(app->opened_title, sizeof(app->opened_title), media.title);
    media.title = app->opened_title;
    if (media.now) {
        copy_text(app->opened_now, sizeof(app->opened_now), media.now);
        media.now = app->opened_now;
    }
    media.image = NULL;
    media.handle = NULL;
    app->opened_media = media;
    return true;
}

static bool open_card(nn_media_app_t *app, lv_obj_t *card)
{
    const size_t index = (size_t)lv_obj_get_index(card);
    if (index >= item_count(app)) return false;
    const char *id = app->kind == NN_MODEL_MEDIA_KIND_TV ? app->channels.channels[index].id : app->feed.items[index].id;
    if (!begin_session(app, id, catalog_media(app, app->kind, id))) return false;
    nn_player_lvgl_open(app->player, app->kind, app->session_id, app->kind == NN_MODEL_MEDIA_KIND_TV ?
        nn_channel_tile_image(card) : nn_media_card_image(card));
    const bool active = nn_player_lvgl_model(app->player)->phase == NN_PLAYER_ACTIVE;
    if (active) lv_obj_add_flag(app->catalog, LV_OBJ_FLAG_HIDDEN);
    return active;
}

static void open_item(lv_event_t *event)
{
    open_card(lv_event_get_user_data(event), lv_event_get_current_target(event));
}

static int32_t card_width(const nn_media_app_t *app)
{
    return (lv_obj_get_content_width(app->results) -
            (COLUMNS - 1) * lv_obj_get_style_pad_column(app->results, 0)) / COLUMNS;
}

static void draw(nn_media_app_t *app)
{
    const nn_tokens_t *t = nn_ui_tokens();
    nn_player_lvgl_forget_source(app->player);
    lv_obj_clean(app->results);
    app->nothing = NULL;
    lv_obj_scroll_to_y(app->results, 0, LV_ANIM_OFF);
    if (app->state != NN_MEDIA_CATALOG_LOADING && app->state != NN_MEDIA_CATALOG_READY) {
        bool empty = app->state == NN_MEDIA_CATALOG_EMPTY;
        lv_obj_t *status = nn_empty_state_create(app->results, empty ? NN_EMPTY_STATE_EMPTY : NN_EMPTY_STATE_ERROR,
            NULL, empty ? copy(app, "Nothing to show", u8"Kh\u00f4ng c\u00f3 k\u1ebft qu\u1ea3") :
            app->state == NN_MEDIA_CATALOG_OFFLINE ? copy(app, "Offline", u8"Ngo\u1ea1i tuy\u1ebfn") :
            copy(app, "Could not load", u8"Kh\u00f4ng t\u1ea3i \u0111\u01b0\u1ee3c"), NULL,
            empty ? NULL : copy(app, "Retry", u8"Th\u1eed l\u1ea1i"), submit, app);
        lv_obj_add_flag(status, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_center(status);
        return;
    }
    lv_obj_update_layout(app->root);
    bool tv = app->kind == NN_MODEL_MEDIA_KIND_TV;
    const int32_t width = card_width(app);
    const size_t count = app->state == NN_MEDIA_CATALOG_LOADING ? (tv ? LOADING_TILES : COLUMNS) : item_count(app);
    for (size_t i = 0; i < count; i++) {
        if (app->state == NN_MEDIA_CATALOG_LOADING) {
            lv_obj_t *item = nn_media_plate(app->results, NULL, NULL);
            const int32_t height = tv ? t->channel_tile_image_size + 2 * t->channel_tile_padding :
                                        width * 9 / 16 + t->type_body_line_height;
            lv_obj_set_size(item, width, height);
            lv_obj_set_style_radius(item, t->radius_md, 0);
            continue;
        }
        lv_obj_t *card;
        if (tv) {
            const nn_model_channel_t *item = app->channels.channels + i;
            card = nn_channel_tile_create(app->results, NN_CHANNEL_TILE_LAYOUT_CARD);
            lv_obj_set_width(card, width);
            fill_tile(app, card, item);
            set_logo(app, card, item, true);
        } else {
            const nn_model_video_item_t *item = app->feed.items + i;
            card = nn_video_card_create(app->results, width, item, image(app, item->thumb), app->config.vi);
        }
        lv_obj_add_event_cb(card, open_item, LV_EVENT_CLICKED, app);
    }
    if (tv_list(app)) apply_filter(app);
}

static void release(lv_event_t *event)
{
    nn_media_app_t *app = lv_event_get_user_data(event);
    /* On a video plane the player is not a child, so the deletion would miss it. */
    lv_obj_t *player = app->player ? nn_player_lvgl_root(app->player) : NULL;
    if (player && lv_obj_get_parent(player) != app->root) lv_obj_delete(player);
    lv_free(app);
}

nn_media_app_t *nn_media_app_create(lv_obj_t *parent, const nn_media_config_t *config)
{
    nn_media_app_t *app = lv_malloc_zeroed(sizeof(*app));
    if (!app) return NULL;
    app->config = *config;
    app->root = box(parent);
    lv_obj_set_size(app->root, lv_pct(100), lv_pct(100));
    lv_obj_add_flag(app->root, LV_OBJ_FLAG_FLOATING | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(app->root, release, LV_EVENT_DELETE, app);
    app->catalog = box(app->root);
    lv_obj_set_size(app->catalog, lv_pct(100), lv_pct(100));
    lv_obj_set_flex_flow(app->catalog, LV_FLEX_FLOW_COLUMN);
    const nn_player_lvgl_config_t player = { .vi = config->vi, .still_frame = config->still_frame,
        .reduced_motion = config->reduced_motion,
        .ctx = app, .lookup = lookup, .send = send_player, .exiting = exiting_player, .closed = closed_player,
        .list = config->list, .video_brightness = config->video_brightness,
        .channels = player_channels, .image = player_image };
    app->player = nn_player_lvgl_create(app->root, &player);
    if (!app->player) {
        lv_obj_delete(app->root);
        return NULL;
    }
    return app;
}

void nn_media_app_show(nn_media_app_t *app, nn_model_media_kind_t kind)
{
    const nn_tokens_t *t = nn_ui_tokens();
    app->adopted = false; /* Before the abort, which would otherwise leave the app. */
    nn_player_lvgl_abort(app->player);
    app->kind = kind;
    app->field = app->keys = app->clear_button = app->chips = app->nothing = NULL;
    app->filter = NN_TV_FILTER_ALL;
    drop_catalogs(app);
    nn_player_lvgl_forget_source(app->player);
    app->results = NULL;
    lv_obj_clean(app->catalog);
    lv_obj_remove_flag(app->root, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(app->catalog, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(app->catalog, nn_color(t->bg_canvas), 0);
    lv_obj_set_style_bg_opa(app->catalog, LV_OPA_COVER, 0);
    lv_obj_move_foreground(app->root);
    lv_obj_t *header = nn_app_header_create(app->catalog);
    lv_obj_add_event_cb(nn_app_header_button(header, NN_APP_ICON_BACK), close_catalog, LV_EVENT_CLICKED, app);
    nn_app_header_title(header, kind == NN_MODEL_MEDIA_KIND_YT ? "YouTube" : copy(app, "TV", u8"Truy\u1ec1n h\u00ecnh"));
    lv_obj_t *slot = nn_app_header_space(header);
    if (kind == NN_MODEL_MEDIA_KIND_YT) {
        lv_obj_set_style_pad_ver(header, t->space_2xs, 0);
        lv_obj_set_style_pad_left(slot, t->space_xs, 0);
        app->field = nn_chat_keyboard_field(slot, "", QUERY_CHARS, false);
        lv_textarea_set_placeholder_text(app->field, copy(app, "Find videos", u8"T\u00ecm video"));
        nn_chat_keyboard_field_content(app->field);
        lv_obj_add_event_cb(app->field, open_keys, LV_EVENT_CLICKED, app);
        lv_obj_add_event_cb(app->field, submit, LV_EVENT_READY, app);
        app->clear_button = nn_app_header_button(header, LV_SYMBOL_CLOSE);
        lv_obj_remove_local_style_prop(lv_obj_get_child(app->clear_button, 0), LV_STYLE_TEXT_FONT, 0);
        lv_obj_add_event_cb(app->clear_button, clear, LV_EVENT_CLICKED, app);
        lv_obj_add_flag(app->clear_button, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_event_cb(app->field, query_changed, LV_EVENT_VALUE_CHANGED, app);
    }
    app->time = nn_app_header_time(header, "--:--");
    app->network = nn_app_header_network(header);
    lv_obj_add_event_cb(nn_app_header_button(header, NN_APP_ICON_CONTROLS), open_controls, LV_EVENT_CLICKED, app);
    refresh_header(app);
    if (kind == NN_MODEL_MEDIA_KIND_TV) {
        app->chips = nn_chips_create(app->catalog);
        lv_obj_set_style_pad_hor(app->chips, t->space_md, 0);
        build_chips(app);
    }

    app->results = box(app->catalog);
    lv_obj_set_width(app->results, lv_pct(100));
    lv_obj_set_flex_grow(app->results, 1);
    lv_obj_set_flex_flow(app->results, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_hor(app->results, t->space_md, 0);
    lv_obj_set_style_pad_bottom(app->results, t->space_md, 0);
    lv_obj_set_style_pad_gap(app->results, t->space_sm, 0);
    if (app->field) lv_obj_set_style_pad_top(app->results, t->space_sm, 0);
    lv_obj_add_flag(app->results, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(app->results, LV_DIR_VER);
    if (app->field) {
        app->keys = nn_chat_keyboard_create_with_enter(app->catalog, app->field, "Space");
        if (app->keys) lv_obj_add_flag(app->keys, LV_OBJ_FLAG_HIDDEN);
    }
    load(app);
}

void nn_media_app_hide(nn_media_app_t *app)
{
    if (!app || lv_obj_has_flag(app->root, LV_OBJ_FLAG_HIDDEN)) return;
    lv_obj_add_flag(app->root, LV_OBJ_FLAG_HIDDEN);
    nn_player_lvgl_abort(app->player);
    nn_player_lvgl_forget_source(app->player);
    /* This may run inside an event of a catalog control, such as Back. Free the pictures now and let LVGL
     * delete the header after the event. */
    if (app->results) lv_obj_clean(app->results);
    const uint32_t children = lv_obj_get_child_count(app->catalog);
    for (uint32_t i = 0; i < children; i++) lv_obj_delete_async(lv_obj_get_child(app->catalog, (int32_t)i));
    app->results = app->field = app->keys = app->clear_button = app->chips = app->nothing = NULL;
    app->time = app->network = NULL;
    drop_catalogs(app);
    app->tv = (nn_model_tv_state_t){0};
    nn_player_lvgl_set_tv(app->player, NULL);
    app->state = NN_MEDIA_CATALOG_LOADING;
    app->adopted = false;
    if (app->config.left) app->config.left(app->config.ctx, app);
}

void nn_media_app_destroy(nn_media_app_t *app)
{
    if (!app) return;
    nn_player_lvgl_set_plane(app->player, NULL);
    nn_media_app_hide(app);
    lv_obj_delete(app->root);
}

static bool plays_tv(const nn_media_app_t *app)
{
    const nn_player_t *player = nn_player_lvgl_model(app->player);
    return player->phase == NN_PLAYER_ACTIVE && player->report.kind == NN_MODEL_MEDIA_KIND_TV;
}

static bool same_channels(const nn_model_channel_catalog_t *a, const nn_model_channel_catalog_t *b)
{
    if (a->channels_count != b->channels_count) return false;
    for (size_t i = 0; i < a->channels_count; i++) if (strcmp(a->channels[i].id, b->channels[i].id)) return false;
    return true;
}

/* A newer report of the list. Programmes, times and pictures change in place. */
static bool accept_channels(nn_media_app_t *app, nn_media_catalog_state_t state, const nn_model_channel_catalog_t *next)
{
    const bool ready = state == NN_MEDIA_CATALOG_READY && next;
    const bool playing = nn_player_lvgl_model(app->player)->phase == NN_PLAYER_ACTIVE;
    if (!ready && playing && app->channels.channels_count) return false; /* The old list is better, and the host keeps it. */
    const bool shown = app->results && app->kind == NN_MODEL_MEDIA_KIND_TV;
    /* The ids of the old list must still be readable here. */
    const bool in_place = ready && tv_list(app) && same_channels(&app->channels, next);
    app->channels = ready ? *next : (nn_model_channel_catalog_t){0};
    app->channels_known = state != NN_MEDIA_CATALOG_LOADING;
    if (shown) app->state = state;
    nn_player_lvgl_refresh(app->player); /* First, so that no part of the player meets the old list. */
    build_chips(app);
    if (in_place) {
        refresh_tiles(app);
        for (size_t i = 0; i < app->channels.channels_count; i++)
            set_logo(app, lv_obj_get_child(app->results, (int32_t)i), app->channels.channels + i, false);
        apply_filter(app);
    } else if (shown) {
        draw(app);
    }
    return true;
}

bool nn_media_app_catalog(nn_media_app_t *app, nn_model_media_kind_t kind, nn_media_catalog_state_t state,
                          const nn_model_video_feed_t *feed, const nn_model_channel_catalog_t *channels)
{
    if (lv_obj_has_flag(app->root, LV_OBJ_FLAG_HIDDEN)) return false;
    const bool closed = nn_player_lvgl_model(app->player)->phase == NN_PLAYER_CLOSED;
    const bool shown = app->results && app->kind == kind && closed;
    if (kind == NN_MODEL_MEDIA_KIND_TV) return (shown || plays_tv(app)) && accept_channels(app, state, channels);
    if (!shown) return false;
    app->state = state;
    app->feed = feed ? *feed : (nn_model_video_feed_t){0};
    draw(app);
    return true;
}

void nn_media_app_image_ready(nn_media_app_t *app, nn_model_image_handle_t handle)
{
    if (!handle) return;
    const bool tv = app->kind == NN_MODEL_MEDIA_KIND_TV;
    const size_t count = app->results ? item_count(app) : 0;
    for (size_t i = 0; i < count; i++) {
        const nn_model_image_handle_t item = tv ? app->channels.channels[i].logo : app->feed.items[i].thumb;
        if (!item || strcmp(item, handle)) continue;
        lv_obj_t *card = lv_obj_get_child(app->results, (int32_t)i);
        if (tv) set_logo(app, card, app->channels.channels + i, true);
        else nn_media_card_set_image(card, image(app, handle), LV_SYMBOL_PLAY);
    }
    nn_player_lvgl_image_ready(app->player, handle);
}

bool nn_media_app_image_size(const nn_media_app_t *app, int32_t *width, int32_t *height)
{
    if (!app->results && !plays_tv(app)) return false;
    if (plays_tv(app) || app->kind == NN_MODEL_MEDIA_KIND_TV) {
        *width = *height = nn_channel_tile_image_size(NN_CHANNEL_TILE_LAYOUT_CARD);
        return true;
    }
    lv_obj_update_layout(app->root);
    nn_media_card_image_size(card_width(app), width, height);
    return true;
}

void nn_media_app_set_device(nn_media_app_t *app, const nn_model_media_device_t *device)
{
    const nn_model_media_device_t before = app->device;
    app->device = *device;
    if (before.online != device->online || before.has_now_s != device->has_now_s ||
        before.utc_offset_minutes != device->utc_offset_minutes ||
        before.now_s / SECONDS_PER_MINUTE != device->now_s / SECONDS_PER_MINUTE) {
        refresh_header(app);
        refresh_tiles(app);
    }
    nn_player_lvgl_set_device(app->player, device);
}

void nn_media_app_set_tv(nn_media_app_t *app, const nn_model_tv_state_t *state)
{
    app->tv = state ? *state : (nn_model_tv_state_t){0};
    refresh_tiles(app);
    if (tv_list(app) && app->filter == NN_TV_FILTER_FAVORITES) apply_filter(app);
    nn_player_lvgl_set_tv(app->player, state);
}

void nn_media_app_schedule(nn_media_app_t *app, const char *id, nn_media_catalog_state_t state,
                           const nn_model_tv_schedule_t *schedule)
{
    const bool ready = state == NN_MEDIA_CATALOG_READY || state == NN_MEDIA_CATALOG_EMPTY;
    nn_player_lvgl_set_schedule(app->player, id, ready ? NN_PLAYER_SCHEDULE_READY :
        state == NN_MEDIA_CATALOG_LOADING ? NN_PLAYER_SCHEDULE_LOADING : NN_PLAYER_SCHEDULE_ERROR, schedule);
}

bool nn_media_app_filter(nn_media_app_t *app, size_t index)
{
    if (!app->chips || index >= lv_obj_get_child_count(app->chips) ||
        nn_player_lvgl_model(app->player)->phase != NN_PLAYER_CLOSED) return false;
    return lv_obj_send_event(lv_obj_get_child(app->chips, (int32_t)index), LV_EVENT_CLICKED, NULL) == LV_RESULT_OK;
}

bool nn_media_app_search(nn_media_app_t *app, const char *query)
{
    if (!app->field || nn_player_lvgl_model(app->player)->phase != NN_PLAYER_CLOSED) return false;
    lv_textarea_set_text(app->field, query);
    load(app);
    return true;
}

bool nn_media_app_open(nn_media_app_t *app, size_t index)
{
    return app->results && index < item_count(app) && open_card(app, lv_obj_get_child(app->results, (int32_t)index));
}

bool nn_media_app_editing(const nn_media_app_t *app)
{
    return app->keys && lv_obj_is_visible(app->keys);
}

bool nn_media_app_adopt(nn_media_app_t *app, nn_model_media_kind_t kind, const char *id, const char *title)
{
    const nn_player_media_t media = { .title = title ? title : id, .live = kind == NN_MODEL_MEDIA_KIND_TV };
    if (!begin_session(app, id, media)) return false;
    if (lv_obj_has_flag(app->root, LV_OBJ_FLAG_HIDDEN)) {
        app->adopted = true;
        app->kind = kind;
        lv_obj_remove_flag(app->root, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(app->root);
    }
    lv_obj_add_flag(app->catalog, LV_OBJ_FLAG_HIDDEN);
    nn_player_lvgl_adopt(app->player, kind, app->session_id);
    /* The drawer and the bars need the list. */
    if (kind == NN_MODEL_MEDIA_KIND_TV && !app->channels_known && app->config.load)
        app->config.load(app->config.ctx, app, kind, "");
    return true;
}

lv_obj_t *nn_media_app_root(nn_media_app_t *app) { return app->root; }

nn_media_app_info_t nn_media_app_info(const nn_media_app_t *app)
{
    size_t first = 0;
    if (item_count(app)) {
        lv_area_t view, card;
        lv_obj_update_layout(app->root);
        lv_obj_get_coords(app->results, &view);
        for (; first + 1 < item_count(app); first++) {
            const lv_obj_t *child = lv_obj_get_child(app->results, (int32_t)first);
            if (lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN)) continue;
            lv_obj_get_coords(child, &card);
            if (card.y2 >= view.y1) break;
        }
    }
    lv_obj_t *drawer = nn_player_lvgl_drawer(app->player);
    if (drawer) first = nn_channel_drawer_first(drawer);
    return (nn_media_app_info_t){
        .visible = !lv_obj_has_flag(app->root, LV_OBJ_FLAG_HIDDEN), .kind = app->kind, .catalog = app->state,
        .query = app->field ? lv_textarea_get_text(app->field) : "", .count = item_count(app),
        .scroll_y = app->results ? lv_obj_get_scroll_y(app->results) : 0,
        .first_visible = first, .drawer = drawer != NULL,
    };
}

void nn_media_app_report(nn_media_app_t *app, const nn_model_player_report_t *report)
{
    nn_player_lvgl_report(app->player, report);
    const nn_player_t *p = nn_player_lvgl_model(app->player);
    if (p->phase == NN_PLAYER_ACTIVE && p->report.kind == NN_MODEL_MEDIA_KIND_TV &&
        p->report.state == NN_MODEL_PLAYER_STATE_PLAYING) {
        size_t length = strlen(p->report.id);
        if (length < sizeof(app->last_channel)) memcpy(app->last_channel, p->report.id, length + 1);
    }
}

lv_obj_t *nn_media_app_results(nn_media_app_t *app) { return app->results; }
nn_player_lvgl_t *nn_media_app_player(nn_media_app_t *app) { return app->player; }
