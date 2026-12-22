#include "nn_media_app.h"

#include "nn_button.h"
#include "nn_channel_tile.h"
#include "nn_chat_keyboard.h"
#include "nn_content_font.h"
#include "nn_empty_state.h"
#include "nn_media_card.h"
#include "nn_video_card.h"
#include <string.h>

enum { QUERY_CHARS = 100, ID_BYTES = 480 };

struct nn_media_app {
    nn_media_config_t config;
    nn_model_media_kind_t kind;
    nn_model_video_feed_t feed;
    nn_model_channel_catalog_t channels;
    nn_media_catalog_state_t state;
    nn_player_lvgl_t *player;
    lv_obj_t *root, *catalog, *results, *field, *keys, *clear_button;
    nn_player_media_t opened_media;
    char opened_title[ID_BYTES + 1], opened_now[ID_BYTES + 1];
    char session_id[ID_BYTES + 1], last_channel[ID_BYTES + 1];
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

static lv_obj_t *button(nn_media_app_t *app, lv_obj_t *parent, const char *label, lv_event_cb_t click)
{
    lv_obj_t *obj = nn_button_create(parent);
    nn_button_set_variant(obj, NN_BUTTON_VARIANT_SECONDARY);
    nn_button_set_text(obj, label);
    lv_obj_add_event_cb(obj, click, LV_EVENT_CLICKED, app);
    return obj;
}

static lv_obj_t *row(lv_obj_t *parent)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *obj = box(parent);
    lv_obj_set_size(obj, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(obj, t->space_sm, 0);
    lv_obj_set_style_pad_column(obj, t->space_sm, 0);
    lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(obj, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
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
                .image = image(app, item->thumb), .live = item->live };
        }
    } else {
        for (size_t i = 0; i < app->channels.channels_count; i++) {
            const nn_model_channel_t *item = app->channels.channels + i;
            if (!strcmp(id, item->id)) return (nn_player_media_t){ .title = item->name,
                .now = item->has_now ? item->now : NULL, .image = image(app, item->logo),
                .number = item->number, .live = true };
        }
    }
    return (nn_player_media_t){ .title = id };
}

static nn_player_media_t lookup(void *context, nn_model_media_kind_t kind, const char *id)
{
    nn_media_app_t *app = context;
    return !strcmp(id, app->session_id) ? app->opened_media : catalog_media(app, kind, id);
}

static void exiting_player(void *context)
{
    nn_media_app_t *app = context;
    if (!app->adopted) lv_obj_remove_flag(app->catalog, LV_OBJ_FLAG_HIDDEN);
}

static void send_player(void *context, const nn_player_intent_t *intent)
{
    nn_media_app_t *app = context;
    if (app->config.send) app->config.send(app->config.ctx, app, intent);
}

static void draw(nn_media_app_t *app);

static size_t item_count(const nn_media_app_t *app)
{
    if (app->state != NN_MEDIA_CATALOG_READY) return 0;
    return app->kind == NN_MODEL_MEDIA_KIND_TV ? app->channels.channels_count : app->feed.items_count;
}

/* In place, so the list keeps its scroll position. */
static void mark_last_channel(nn_media_app_t *app)
{
    if (!app->results || app->kind != NN_MODEL_MEDIA_KIND_TV) return;
    const size_t count = item_count(app);
    for (size_t i = 0; i < count; i++) {
        nn_channel_tile_set_last_watched(lv_obj_get_child(app->results, (int32_t)i),
            !strcmp(app->channels.channels[i].id, app->last_channel), app->config.vi);
    }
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
    mark_last_channel(app);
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
    app->opened_media = media;
    return true;
}

static bool open_card(nn_media_app_t *app, lv_obj_t *card)
{
    const char *id = lv_obj_get_user_data(card);
    if (!begin_session(app, id, catalog_media(app, app->kind, id))) return false;
    nn_player_lvgl_open(app->player, app->kind, app->session_id, nn_media_card_image(card));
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
    const int32_t columns = app->kind == NN_MODEL_MEDIA_KIND_TV ? 4 : 3;
    return (lv_obj_get_content_width(app->results) - (columns - 1) * nn_ui_tokens()->space_md) / columns;
}

static void draw(nn_media_app_t *app)
{
    const nn_tokens_t *t = nn_ui_tokens();
    nn_player_lvgl_forget_source(app->player);
    lv_obj_clean(app->results);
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
    const size_t count = app->state == NN_MEDIA_CATALOG_LOADING ? (tv ? 4 : 3) : item_count(app);
    for (size_t i = 0; i < count; i++) {
        if (app->state == NN_MEDIA_CATALOG_LOADING) {
            lv_obj_t *item = nn_media_plate(app->results, NULL, NULL);
            int32_t height = width * 9 / 16 + t->type_body_line_height;
            lv_obj_set_size(item, width, height);
            lv_obj_set_style_radius(item, t->radius_md, 0);
            continue;
        }
        const char *id;
        lv_obj_t *card;
        if (tv) {
            const nn_model_channel_t *item = app->channels.channels + i;
            id = item->id;
            card = nn_channel_tile_create(app->results, width, item, image(app, item->logo),
                                          !strcmp(id, app->last_channel), app->config.vi);
        } else {
            const nn_model_video_item_t *item = app->feed.items + i;
            id = item->id;
            card = nn_video_card_create(app->results, width, item, image(app, item->thumb), app->config.vi);
        }
        lv_obj_set_user_data(card, (void *)id);
        lv_obj_add_event_cb(card, open_item, LV_EVENT_CLICKED, app);
    }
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
        .ctx = app, .lookup = lookup, .send = send_player, .exiting = exiting_player, .closed = closed_player };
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
    app->field = app->keys = app->clear_button = NULL;
    lv_obj_clean(app->catalog);
    lv_obj_remove_flag(app->root, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(app->catalog, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(app->catalog, nn_color(t->bg_canvas), 0);
    lv_obj_set_style_bg_opa(app->catalog, LV_OPA_COVER, 0);
    lv_obj_move_foreground(app->root);
    lv_obj_t *header = row(app->catalog);
    button(app, header, LV_SYMBOL_LEFT, close_catalog);
    lv_obj_t *title = lv_label_create(header);
    lv_obj_set_style_text_color(title, nn_color(t->text_primary), 0);
    const lv_font_t *title_font = nn_content_font(t->type_title_size, t->font_weight_semibold);
    lv_obj_set_style_text_font(title, title_font, 0);
    lv_obj_set_style_translate_y(title, nn_content_font_center_shift(title_font), 0);
    lv_label_set_text(title, kind == NN_MODEL_MEDIA_KIND_YT ? "YouTube" : copy(app, "TV", u8"Truy\u1ec1n h\u00ecnh"));

    if (kind == NN_MODEL_MEDIA_KIND_YT) {
        lv_obj_set_style_pad_ver(header, t->space_2xs, 0);
        lv_obj_t *slot = box(header);
        lv_obj_set_flex_flow(slot, LV_FLEX_FLOW_ROW);
        lv_obj_set_height(slot, t->control_height_md);
        lv_obj_set_flex_grow(slot, 1);
        app->field = nn_chat_keyboard_field(slot, "", QUERY_CHARS, false);
        lv_textarea_set_placeholder_text(app->field, copy(app, "Find videos", u8"T\u00ecm video"));
        nn_chat_keyboard_field_content(app->field);
        lv_obj_add_event_cb(app->field, open_keys, LV_EVENT_CLICKED, app);
        lv_obj_add_event_cb(app->field, submit, LV_EVENT_READY, app);
        app->clear_button = button(app, header, LV_SYMBOL_CLOSE, clear);
        lv_obj_add_flag(app->clear_button, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_event_cb(app->field, query_changed, LV_EVENT_VALUE_CHANGED, app);
    }

    app->results = box(app->catalog);
    lv_obj_set_width(app->results, lv_pct(100));
    lv_obj_set_flex_grow(app->results, 1);
    lv_obj_set_flex_flow(app->results, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(app->results, t->space_md, 0);
    lv_obj_set_style_pad_gap(app->results, t->space_md, 0);
    lv_obj_add_flag(app->results, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(app->results, LV_DIR_VER);
    if (app->field) {
        lv_obj_set_style_pad_ver(app->results, t->space_xs, 0);
        lv_obj_set_style_pad_row(app->results, t->space_sm, 0);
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
    app->results = app->field = app->keys = app->clear_button = NULL;
    app->feed = (nn_model_video_feed_t){0};
    app->channels = (nn_model_channel_catalog_t){0};
    app->opened_media = (nn_player_media_t){0};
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

bool nn_media_app_catalog(nn_media_app_t *app, nn_model_media_kind_t kind, nn_media_catalog_state_t state,
                          const nn_model_video_feed_t *feed, const nn_model_channel_catalog_t *channels)
{
    if (!app->results || app->kind != kind || lv_obj_has_flag(app->root, LV_OBJ_FLAG_HIDDEN) ||
        nn_player_lvgl_model(app->player)->phase != NN_PLAYER_CLOSED) return false;
    app->state = state;
    if (kind == NN_MODEL_MEDIA_KIND_YT) app->feed = feed ? *feed : (nn_model_video_feed_t){0};
    else app->channels = channels ? *channels : (nn_model_channel_catalog_t){0};
    draw(app);
    return true;
}

void nn_media_app_image_ready(nn_media_app_t *app, nn_model_image_handle_t handle)
{
    if (!app->results || !handle) return;
    const bool tv = app->kind == NN_MODEL_MEDIA_KIND_TV;
    const size_t count = item_count(app);
    for (size_t i = 0; i < count; i++) {
        const nn_model_image_handle_t item = tv ? app->channels.channels[i].logo : app->feed.items[i].thumb;
        if (item && !strcmp(item, handle)) nn_media_card_set_image(lv_obj_get_child(app->results, (int32_t)i),
            image(app, handle), tv ? LV_SYMBOL_VIDEO : LV_SYMBOL_PLAY);
    }
}

bool nn_media_app_image_size(const nn_media_app_t *app, int32_t *width, int32_t *height)
{
    if (!app->results) return false;
    lv_obj_update_layout(app->root);
    nn_media_card_image_size(card_width(app), width, height);
    return true;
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
            lv_obj_get_coords(lv_obj_get_child(app->results, (int32_t)first), &card);
            if (card.y2 >= view.y1) break;
        }
    }
    return (nn_media_app_info_t){
        .visible = !lv_obj_has_flag(app->root, LV_OBJ_FLAG_HIDDEN), .kind = app->kind, .catalog = app->state,
        .query = app->field ? lv_textarea_get_text(app->field) : "", .count = item_count(app),
        .scroll_y = app->results ? lv_obj_get_scroll_y(app->results) : 0,
        .first_visible = first,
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
