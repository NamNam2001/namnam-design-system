/* TV controls of the player: channel names, the bottom bar, the banner and the drawer. */
#include "nn_player_internal.h"

#include "nn_media_action.h"
#include "nn_parts.h"

#include <inttypes.h>
#include <string.h>

#define ICON_CHANNELS u8"\ue896"
#define ICON_PREVIOUS u8"\ue045"
#define ICON_NEXT u8"\ue044"
#define ICON_LAST u8"\ue8d4"
#define ICON_VOLUME u8"\ue050"
#define ICON_MUTED u8"\ue04f"
#define ICON_MORE u8"\ue5d3"
#define ICON_STAR u8"\ue838"

const nn_model_channel_t *nn_player_tv_channel(const nn_player_lvgl_t *ui)
{
    const nn_model_channel_catalog_t *catalog = ui->config.channels ? ui->config.channels(ui->config.ctx) : NULL;
    const char *id = ui->model.report.id;
    if (!catalog || !id || ui->model.report.kind != NN_MODEL_MEDIA_KIND_TV) return NULL;
    for (size_t i = 0; i < catalog->channels_count; i++)
        if (!strcmp(catalog->channels[i].id, id)) return catalog->channels + i;
    return NULL;
}

/* The catalog is newer than what the host knew when the channel opened. */
static nn_player_media_t media_of(const nn_player_lvgl_t *ui)
{
    const nn_model_channel_t *channel = nn_player_tv_channel(ui);
    if (channel) return (nn_player_media_t){ .title = channel->name, .number = channel->number,
        .now = channel->has_now ? channel->now : channel->group ? nn_tv_group_label(channel->group, ui->config.vi) : NULL };
    if (ui->config.lookup) return ui->config.lookup(ui->config.ctx, ui->model.report.kind, ui->model.report.id);
    return (nn_player_media_t){ .title = ui->model.report.id };
}

static void programme_text(const nn_player_lvgl_t *ui, lv_obj_t *label)
{
    const nn_model_channel_t *channel = nn_player_tv_channel(ui);
    const nn_player_media_t media = media_of(ui);
    const int left = channel ? nn_tv_minutes_left(channel, &ui->device) : -1;
    char text[512];
    if (left >= 0) lv_snprintf(text, sizeof(text), nn_player_copy(ui, u8"%s \u00b7 %d min left", u8"%s \u00b7 c\u00f2n %d ph\u00fat"),
                               media.now, left);
    else lv_snprintf(text, sizeof(text), "%s", media.now ? media.now : "");
    nn_text_set(label, text);
}

static void title_text(const nn_player_lvgl_t *ui, lv_obj_t *label)
{
    const nn_player_media_t media = media_of(ui);
    char number[24] = "";
    if (media.number) lv_snprintf(number, sizeof(number), "%" PRIu64 ". ", media.number);
    const char *name = media.title ? media.title : "";
    if (nn_text_changed(label, nn_text_key(nn_text_key(NN_TEXT_KEY, number), name)))
        lv_label_set_text_fmt(label, "%s%s", number, name);
}

static bool favorite(const nn_player_lvgl_t *ui) { return nn_tv_favorite(&ui->tv, ui->model.report.id); }

static void refresh_actions(nn_player_lvgl_t *ui)
{
    if (ui->title) title_text(ui, ui->title);
    if (ui->programme) programme_text(ui, ui->programme);
    if (ui->star) nn_media_action_set_tone(ui->star, favorite(ui) ? NN_MEDIA_ACTION_TONE_FAVORITE :
                                                                     NN_MEDIA_ACTION_TONE_DEFAULT);
    if (ui->volume_action) nn_media_action_set_icon(ui->volume_action, ui->device.muted ? ICON_MUTED : ICON_VOLUME);
    if (ui->last_action) {
        const bool usable = ui->tv.has_last_id && strcmp(ui->tv.last_id, ui->model.report.id);
        if (lv_obj_has_state(ui->last_action, LV_STATE_DISABLED) == usable)
            lv_obj_set_state(ui->last_action, LV_STATE_DISABLED, !usable);
    }
}

static void toggle_star(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    nn_player_lvgl_request(ui, NN_MEDIA_FAVORITE, ui->model.report.id, !favorite(ui));
}

static void last_channel(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    if (ui->tv.has_last_id) nn_player_lvgl_request(ui, NN_MEDIA_LAST_CHANNEL, ui->tv.last_id, 0);
}

static void open_overlay(lv_event_t *event)
{
    const intptr_t overlay = (intptr_t)lv_obj_get_user_data(lv_event_get_current_target(event));
    nn_player_lvgl_show(lv_event_get_user_data(event), (nn_player_overlay_t)overlay);
}

void nn_player_tv_top(nn_player_lvgl_t *ui, lv_obj_t *top, lv_obj_t *labels)
{
    const nn_tokens_t *t = nn_ui_tokens();
    ui->title = lv_obj_get_child(labels, 0);
    ui->programme = nn_player_line(labels, "", t->type_caption_size, t->font_weight_regular);
    nn_player_live(ui, top);
    ui->star = nn_media_action_create(top, ICON_STAR, NULL);
    lv_obj_add_event_cb(ui->star, toggle_star, LV_EVENT_CLICKED, ui);
    refresh_actions(ui);
}

lv_obj_t *nn_player_panel_action(nn_player_lvgl_t *ui, lv_obj_t *parent, const char *icon, const char *label,
                                 nn_player_overlay_t overlay)
{
    lv_obj_t *action = nn_media_action_create(parent, icon, label);
    lv_obj_set_user_data(action, (void *)(intptr_t)overlay);
    lv_obj_add_event_cb(action, open_overlay, LV_EVENT_CLICKED, ui);
    const bool open = ui->model.overlay == overlay ||
        (overlay == NN_PLAYER_OVERLAY_MORE && ui->model.overlay == NN_PLAYER_OVERLAY_SCHEDULE);
    lv_obj_set_state(action, LV_STATE_CHECKED, open);
    return action;
}

void nn_player_panel_actions(nn_player_lvgl_t *ui, lv_obj_t *parent)
{
    ui->volume_action = nn_player_panel_action(ui, parent, ui->device.muted ? ICON_MUTED : ICON_VOLUME,
        nn_player_copy(ui, "Volume", u8"\u00c2m l\u01b0\u1ee3ng"), NN_PLAYER_OVERLAY_VOLUME);
    nn_player_panel_action(ui, parent, ICON_MORE, nn_player_copy(ui, "More", u8"Th\u00eam"), NN_PLAYER_OVERLAY_MORE);
    const uint32_t count = lv_obj_get_child_count(parent);
    for (uint32_t i = 0; i < count; i++) lv_obj_set_flex_grow(lv_obj_get_child(parent, (int32_t)i), 1);
}

static void paint_bottom(nn_player_lvgl_t *ui)
{
    const nn_tokens_t *t = nn_ui_tokens();
    ui->bottom = nn_player_bar(ui->controls, LV_ALIGN_BOTTOM_MID);
    lv_obj_set_style_pad_ver(ui->bottom, t->space_xs, 0);
    lv_obj_set_style_pad_column(ui->bottom, t->space_xs, 0);
    nn_player_panel_action(ui, ui->bottom, ICON_CHANNELS, nn_player_copy(ui, "Channels", u8"K\u00eanh"),
                           NN_PLAYER_OVERLAY_CHANNELS);
    nn_player_action(ui, ui->bottom, ICON_PREVIOUS, nn_player_copy(ui, "Previous", u8"L\u00f9i k\u00eanh"), -1);
    nn_player_action(ui, ui->bottom, ICON_NEXT, nn_player_copy(ui, "Next", u8"K\u00eanh k\u1ebf"), NN_PLAYER_STEP);
    ui->last_action = nn_media_action_create(ui->bottom, ICON_LAST, nn_player_copy(ui, "Last", u8"V\u1eeba xem"));
    lv_obj_add_event_cb(ui->last_action, last_channel, LV_EVENT_CLICKED, ui);
    nn_player_panel_actions(ui, ui->bottom);
    refresh_actions(ui);
}

/* Names the channel while the bars are away. Small, so that a step costs little to blend. */
static void paint_banner(nn_player_lvgl_t *ui)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const nn_player_media_t media = media_of(ui);
    lv_obj_t *banner = nn_player_bar(ui->controls, LV_ALIGN_TOP_LEFT);
    lv_obj_set_width(banner, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(banner, lv_pct(60), 0);
    lv_obj_align(banner, LV_ALIGN_TOP_LEFT, t->space_lg, t->space_lg);
    lv_obj_set_style_radius(banner, t->radius_md, 0);
    lv_obj_set_style_pad_ver(banner, t->space_xs, 0);
    lv_obj_set_style_pad_column(banner, t->space_md, 0);
    if (media.number) {
        lv_obj_t *number = nn_player_words(banner, "", t->type_display_size, t->font_weight_semibold);
        lv_label_set_text_fmt(number, "%" PRIu64, media.number);
    }
    lv_obj_t *labels = nn_player_layer(banner);
    lv_obj_set_size(labels, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(labels, LV_FLEX_FLOW_COLUMN);
    nn_player_words(labels, media.title, t->type_body_size, t->font_weight_semibold);
    if (media.now) nn_player_words(labels, media.now, t->type_caption_size, t->font_weight_regular);
}

/* ---- Drawer ---- */

static const nn_model_channel_catalog_t *drawer_channels(void *ctx)
{
    const nn_player_lvgl_t *ui = ctx;
    return ui->config.channels ? ui->config.channels(ui->config.ctx) : NULL;
}
const lv_image_dsc_t *nn_player_drawer_image(void *ctx, nn_model_image_handle_t handle)
{
    const nn_player_lvgl_t *ui = ctx;
    return ui->config.image ? ui->config.image(ui->config.ctx, handle) : NULL;
}
static const char *drawer_current(void *ctx) { return ((const nn_player_lvgl_t *)ctx)->model.report.id; }
static const nn_model_tv_state_t *drawer_state(void *ctx) { return &((const nn_player_lvgl_t *)ctx)->tv; }
static void drawer_pick(void *ctx, const char *id) { nn_player_lvgl_request(ctx, NN_MEDIA_TUNE, id, 0); }
static void drawer_close(void *ctx) { nn_player_lvgl_show(ctx, NN_PLAYER_OVERLAY_CHANNELS); }

static void paint_drawer(nn_player_lvgl_t *ui)
{
    if (ui->drawer) {
        nn_channel_drawer_refresh(ui->drawer);
        return;
    }
    const nn_channel_drawer_config_t config = {
        .vi = ui->config.vi, .ctx = ui,
        .channels = drawer_channels, .image = nn_player_drawer_image, .current = drawer_current, .state = drawer_state,
        .pick = drawer_pick, .close = drawer_close,
    };
    ui->drawer = nn_channel_drawer_create(ui->controls, &config, &ui->place);
}

void nn_player_tv_paint(nn_player_lvgl_t *ui)
{
    if (ui->model.report.kind == NN_MODEL_MEDIA_KIND_TV) {
        if (nn_player_bars(&ui->model)) paint_bottom(ui);
        if (nn_player_banner(&ui->model)) paint_banner(ui);
        if (ui->model.overlay == NN_PLAYER_OVERLAY_CHANNELS) paint_drawer(ui);
    }
    if (!nn_player_popover(&ui->model)) return;
    if (ui->popover) lv_obj_move_foreground(ui->popover); /* The bars are new. */
    else nn_player_popover_paint(ui);
}

void nn_player_tv_forget(nn_player_lvgl_t *ui)
{
    ui->title = ui->programme = ui->star = ui->volume_action = ui->last_action = ui->bottom = NULL;
}

void nn_player_tv_opened(nn_player_lvgl_t *ui)
{
    if (nn_player_drawer(ui->model.overlay)) ui->place = (nn_channel_drawer_place_t){0};
    /* Its texts are borrowed, so nothing stays when the schedule closes. */
    ui->schedule = (nn_model_tv_schedule_t){0};
    ui->schedule_state = NN_PLAYER_SCHEDULE_LOADING;
}

/* ---- Reported state ---- */

void nn_player_lvgl_set_device(nn_player_lvgl_t *ui, const nn_model_media_device_t *device)
{
    ui->device = *device;
    refresh_actions(ui);
    nn_player_popover_refresh(ui);
}

void nn_player_lvgl_set_tv(nn_player_lvgl_t *ui, const nn_model_tv_state_t *state)
{
    ui->tv = state ? *state : (nn_model_tv_state_t){0};
    refresh_actions(ui);
    nn_player_popover_refresh(ui);
    if (ui->drawer) nn_channel_drawer_refresh(ui->drawer);
}

void nn_player_lvgl_set_schedule(nn_player_lvgl_t *ui, const char *id, nn_player_schedule_state_t state,
                                 const nn_model_tv_schedule_t *schedule)
{
    if (ui->model.overlay != NN_PLAYER_OVERLAY_SCHEDULE || !id || strcmp(id, ui->model.report.id)) return;
    ui->schedule_state = state;
    ui->schedule = schedule ? *schedule : (nn_model_tv_schedule_t){0};
    if (ui->popover) lv_obj_delete(ui->popover);
    nn_player_popover_forget(ui);
    nn_player_popover_paint(ui);
}

void nn_player_lvgl_image_ready(nn_player_lvgl_t *ui, nn_model_image_handle_t handle)
{
    if (!handle) return;
    nn_player_zoom_refresh(ui, handle);
    if (!ui->drawer) return;
    nn_channel_drawer_forget_picture(ui->drawer, handle);
    nn_channel_drawer_refresh(ui->drawer);
}

void nn_player_lvgl_refresh(nn_player_lvgl_t *ui)
{
    refresh_actions(ui);
    nn_player_popover_refresh(ui);
    nn_player_zoom_refresh(ui, NULL);
    if (ui->drawer) nn_channel_drawer_refresh(ui->drawer);
}
