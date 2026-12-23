/* Video controls of the player: the middle, the bottom bar, the notices and the drawer with the next videos. */
#include "nn_player_internal.h"

#include "nn_button.h"
#include "nn_content_font.h"
#include "nn_media_action.h"
#include "nn_parts.h"
#include "nn_slider.h"
#include "nn_video_card.h"

#include <string.h>

/* In the middle, from nn_font_media_fill_40. */
#define ICON_BACK_10 u8"\ue059"
#define ICON_FORWARD_10 u8"\ue056"
#define ICON_PAUSE u8"\ue034"
#define ICON_PLAY u8"\ue037"
/* In the bar, from nn_font_media_28. */
#define ICON_PREVIOUS u8"\ue045"
#define ICON_NEXT u8"\ue044"
#define ICON_NEXT_LIST u8"\ue05f"
#define ICON_AUTOPLAY u8"\uf6b5"

/* ---- Middle ---- */

static void skip(lv_event_t *event)
{
    const intptr_t direction = (intptr_t)lv_obj_get_user_data(lv_event_get_current_target(event));
    nn_player_lvgl_action(lv_event_get_user_data(event), NN_PLAYER_SKIP, (int)direction);
}

static void add_skip(nn_player_lvgl_t *ui, lv_obj_t *middle, const char *icon, int direction)
{
    lv_obj_t *button = nn_media_action_create_round(middle, icon, false);
    lv_obj_set_user_data(button, (void *)(intptr_t)direction);
    lv_obj_add_event_cb(button, skip, LV_EVENT_CLICKED, ui);
}

static void paint_middle(nn_player_lvgl_t *ui)
{
    const nn_model_player_report_t *p = &ui->model.report;
    lv_obj_t *middle = nn_stack(ui->controls, LV_FLEX_FLOW_ROW);
    lv_obj_set_width(middle, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_column(middle, nn_ui_tokens()->space_2xl, 0);
    if (p->has_duration_ms) add_skip(ui, middle, ICON_BACK_10, -1);
    lv_obj_t *play = nn_media_action_create_round(middle,
        p->state == NN_MODEL_PLAYER_STATE_PAUSED ? ICON_PLAY : ICON_PAUSE, true);
    lv_obj_set_user_data(play, (void *)(intptr_t)NN_PLAYER_PAUSE);
    lv_obj_add_event_cb(play, nn_player_on_button, LV_EVENT_CLICKED, ui);
    if (p->has_duration_ms) add_skip(ui, middle, ICON_FORWARD_10, 1);
    lv_obj_align(middle, LV_ALIGN_CENTER, 0, nn_player_middle_shift(ui));
}

/* ---- Bottom ---- */

static void seek(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    const uint64_t position = (uint64_t)nn_slider_get_value(lv_event_get_current_target(event)) * 1000;
    if (lv_event_get_code(event) == LV_EVENT_READY) nn_player_lvgl_seek(ui, position);
    else nn_player_lvgl_action(ui, NN_PLAYER_INTERACT, 0);
}

static void paint_position(nn_player_lvgl_t *ui, bool ready)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const nn_model_player_report_t *p = &ui->model.report;
    char duration[24];
    nn_video_card_duration(duration, sizeof(duration), p->duration_ms);
    lv_obj_t *row = nn_stack(ui->bottom, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, t->space_sm, 0);
    ui->elapsed = nn_player_words(row, "", t->type_caption_size, t->font_weight_regular);
    ui->slider = nn_slider_create(row);
    lv_obj_set_flex_grow(ui->slider, 1);
    lv_obj_set_height(ui->slider, t->control_height_sm);
    nn_slider_set_track_border_color(ui->slider, nn_color(t->on_accent));
    nn_slider_set_range(ui->slider, 0, (int32_t)(p->duration_ms / 1000));
    if (!ready) lv_obj_add_state(ui->slider, LV_STATE_DISABLED);
    lv_obj_add_event_cb(ui->slider, seek, LV_EVENT_READY, ui);
    lv_obj_add_event_cb(ui->slider, seek, LV_EVENT_VALUE_CHANGED, ui);
    nn_player_words(row, duration, t->type_caption_size, t->font_weight_regular);
}

static void toggle_autoplay(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    nn_player_lvgl_request(ui, NN_MEDIA_AUTOPLAY, NULL, !ui->video.autoplay);
}

static void set_state(lv_obj_t *obj, lv_state_t state, bool on)
{
    if (lv_obj_has_state(obj, state) != on) lv_obj_set_state(obj, state, on);
}

static void refresh_video(nn_player_lvgl_t *ui)
{
    if (!ui->autoplay) return;
    set_state(ui->previous, LV_STATE_DISABLED, !ui->video.previous);
    set_state(ui->next, LV_STATE_DISABLED, !ui->video.next);
    set_state(ui->autoplay, LV_STATE_CHECKED, ui->video.autoplay);
}

static void paint_bottom(nn_player_lvgl_t *ui, bool ready)
{
    const nn_tokens_t *t = nn_ui_tokens();
    ui->bottom = nn_player_bar(ui->controls, LV_ALIGN_BOTTOM_MID);
    lv_obj_set_flex_flow(ui->bottom, LV_FLEX_FLOW_COLUMN);
    if (ui->model.report.has_duration_ms && ui->model.report.duration_ms >= 1000) paint_position(ui, ready);
    else lv_obj_set_style_pad_top(ui->bottom, t->space_xs, 0);
    lv_obj_set_style_pad_bottom(ui->bottom, t->space_xs, 0);
    lv_obj_t *row = nn_stack(ui->bottom, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, t->space_xs, 0);
    ui->previous = nn_player_action(ui, row, ICON_PREVIOUS, nn_player_copy(ui, "Previous", u8"B\u00e0i tr\u01b0\u1edbc"), -1);
    ui->next = nn_player_action(ui, row, ICON_NEXT, nn_player_copy(ui, "Next", u8"B\u00e0i sau"), NN_PLAYER_STEP);
    nn_player_panel_action(ui, row, ICON_NEXT_LIST, nn_player_copy(ui, "Up next", u8"Ti\u1ebfp theo"),
                           NN_PLAYER_OVERLAY_NEXT);
    ui->autoplay = nn_media_action_create(row, ICON_AUTOPLAY, nn_player_copy(ui, "Autoplay", u8"T\u1ef1 ph\u00e1t"));
    lv_obj_add_event_cb(ui->autoplay, toggle_autoplay, LV_EVENT_CLICKED, ui);
    nn_player_panel_actions(ui, row);
    refresh_video(ui);
}

/* ---- Notices ---- */

static void answer(lv_event_t *event)
{
    const intptr_t request = (intptr_t)lv_obj_get_user_data(lv_event_get_current_target(event));
    nn_player_lvgl_request(lv_event_get_user_data(event), (nn_player_intent_kind_t)request, NULL, 0);
}

static void refresh_notice(nn_player_lvgl_t *ui)
{
    char text[64];
    switch (ui->model.notice) {
    case NN_MODEL_MEDIA_NOTICE_KIND_RESUMED: {
        char position[24];
        nn_video_card_duration(position, sizeof(position), ui->notice_position_ms);
        lv_snprintf(text, sizeof(text), nn_player_copy(ui, "Continues from %s", u8"Xem ti\u1ebfp t\u1eeb %s"), position);
        break;
    }
    case NN_MODEL_MEDIA_NOTICE_KIND_NEXT:
        lv_snprintf(text, sizeof(text), nn_player_copy(ui, "Plays in %d s", u8"Ph\u00e1t sau %d gi\u00e2y"), ui->notice_seconds);
        break;
    default:
        lv_snprintf(text, sizeof(text), nn_player_copy(ui, "Stops in %d s", u8"T\u1ef1 d\u1eebng sau %d gi\u00e2y"),
                    ui->notice_seconds);
        lv_obj_set_hidden(ui->notice_line, !ui->notice_seconds);
    }
    nn_text_set(ui->notice_line, text);
}

static void paint_notice(nn_player_lvgl_t *ui)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const bool resumed = ui->model.notice == NN_MODEL_MEDIA_NOTICE_KIND_RESUMED;
    const bool next = ui->model.notice == NN_MODEL_MEDIA_NOTICE_KIND_NEXT;
    ui->painted_notice = ui->model.notice;
    lv_obj_t *box = nn_stack(ui->controls, LV_FLEX_FLOW_ROW);
    lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE); /* A tap beside the button must not reach the picture. */
    lv_obj_set_width(box, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(box, nn_color(t->bg_surface_1), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(box, nn_color(t->border_default), 0);
    lv_obj_set_style_border_width(box, t->stroke_border, 0);
    lv_obj_set_style_radius(box, t->radius_md, 0);
    lv_obj_set_style_pad_hor(box, t->space_md, 0);
    lv_obj_set_style_pad_ver(box, t->space_xs, 0);
    lv_obj_set_style_pad_column(box, t->space_sm, 0);

    lv_obj_t *words = nn_stack(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(words, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    /* One width for every title, so that the box does not depend on the video. */
    lv_obj_set_width(words, next ? t->layout_drawer_width : LV_SIZE_CONTENT);
    if (!resumed) {
        lv_obj_t *title = next ? nn_player_line(words, ui->notice_title, t->type_body_size, t->font_weight_semibold) :
            nn_player_words(words, nn_player_copy(ui, "Still watching?", u8"B\u1ea1n c\u00f2n xem kh\u00f4ng?"),
                            t->type_body_size, t->font_weight_semibold);
        lv_obj_set_style_text_color(title, nn_color(t->text_primary), 0);
    }
    ui->notice_line = nn_player_words(words, "", resumed ? t->type_body_size : t->type_caption_size, t->font_weight_regular);
    lv_obj_set_style_text_color(ui->notice_line, nn_color(resumed ? t->text_primary : t->text_secondary), 0);
    refresh_notice(ui);
    if (!resumed) {
        lv_obj_t *button = nn_button_create(box);
        nn_button_set_variant(button, NN_BUTTON_VARIANT_SECONDARY);
        nn_button_set_size(button, NN_BUTTON_SIZE_SM);
        nn_button_set_text(button, next ? nn_player_copy(ui, "Cancel", u8"H\u1ee7y") :
                                          nn_player_copy(ui, "Continue", u8"Xem ti\u1ebfp"));
        lv_obj_set_style_text_font(button, nn_content_font(t->button_font_size, t->button_font_weight), 0);
        lv_obj_set_user_data(button, (void *)(intptr_t)(next ? NN_MEDIA_CANCEL_NEXT : NN_MEDIA_STILL_WATCHING));
        lv_obj_add_event_cb(button, answer, LV_EVENT_CLICKED, ui);
    }
    int32_t lift = t->space_md;
    if (ui->bottom) {
        lv_obj_update_layout(ui->bottom);
        lift = lv_obj_get_height(ui->bottom) + t->space_xs;
    }
    lv_obj_align(box, LV_ALIGN_BOTTOM_MID, -nn_player_side_shift(ui), -lift);
}

/* ---- Drawer ---- */

static const nn_model_video_feed_t *drawer_videos(void *ctx)
{
    const nn_player_lvgl_t *ui = ctx;
    return ui->next_state == NN_PLAYER_SCHEDULE_READY ? &ui->next_videos : NULL;
}
static bool drawer_failed(void *ctx) { return ((const nn_player_lvgl_t *)ctx)->next_state == NN_PLAYER_SCHEDULE_ERROR; }
static void drawer_retry(void *ctx)
{
    nn_player_lvgl_t *ui = ctx;
    nn_player_lvgl_set_next(ui, ui->model.report.id, NN_PLAYER_SCHEDULE_LOADING, NULL);
    nn_player_lvgl_request(ui, NN_MEDIA_NEXT_LIST, ui->model.report.id, 0);
}
static void drawer_pick(void *ctx, const char *id) { nn_player_lvgl_request(ctx, NN_MEDIA_PLAY, id, 0); }
static void drawer_close(void *ctx) { nn_player_lvgl_show(ctx, NN_PLAYER_OVERLAY_NEXT); }

static void paint_drawer(nn_player_lvgl_t *ui)
{
    if (ui->drawer) {
        nn_channel_drawer_refresh(ui->drawer);
        return;
    }
    const nn_channel_drawer_config_t config = {
        .vi = ui->config.vi, .ctx = ui, .videos = drawer_videos, .failed = drawer_failed, .retry = drawer_retry,
        .image = nn_player_drawer_image, .pick = drawer_pick, .close = drawer_close,
    };
    ui->drawer = nn_channel_drawer_create(ui->controls, &config, &ui->place);
}

/* ---- Frame ---- */

void nn_player_video_paint(nn_player_lvgl_t *ui, bool middle)
{
    const nn_model_player_state_t state = ui->model.report.state;
    if (nn_player_bars(&ui->model))
        paint_bottom(ui, state == NN_MODEL_PLAYER_STATE_PLAYING || state == NN_MODEL_PLAYER_STATE_PAUSED);
    if (middle) paint_middle(ui);
    if (ui->model.overlay == NN_PLAYER_OVERLAY_NEXT) paint_drawer(ui);
}

void nn_player_notice_paint(nn_player_lvgl_t *ui)
{
    if (ui->model.notice != NN_MODEL_MEDIA_NOTICE_KIND_NONE) paint_notice(ui);
}

void nn_player_video_forget(nn_player_lvgl_t *ui)
{
    ui->previous = ui->next = ui->autoplay = ui->notice_line = NULL;
}

void nn_player_video_changed(nn_player_lvgl_t *ui)
{
    ui->next_videos = (nn_model_video_feed_t){0};
    ui->next_state = NN_PLAYER_SCHEDULE_LOADING;
    /* The channel drawer stays open over a change of channel, with its filter and position. */
    if (ui->model.report.kind == NN_MODEL_MEDIA_KIND_YT) ui->place = (nn_channel_drawer_place_t){0};
}

/* ---- Reported state ---- */

void nn_player_lvgl_set_video(nn_player_lvgl_t *ui, const nn_model_video_state_t *state)
{
    ui->video = *state;
    refresh_video(ui);
}

void nn_player_lvgl_notice(nn_player_lvgl_t *ui, const nn_model_media_notice_t *notice)
{
    const nn_model_media_notice_kind_t kind = notice ? notice->kind : NN_MODEL_MEDIA_NOTICE_KIND_NONE;
    const char *title = notice && notice->has_title && notice->title ? notice->title : "";
    const bool other = strcmp(ui->notice_title, title) != 0;
    if (other) nn_player_copy_text(ui->notice_title, sizeof(ui->notice_title), title);
    ui->notice_position_ms = notice ? notice->position_ms : 0;
    ui->notice_seconds = notice ? (int)notice->seconds : 0;
    nn_player_lvgl_set_notice(ui, kind, other);
    if (ui->notice_line && ui->painted_notice == kind) refresh_notice(ui);
}

bool nn_player_lvgl_set_next(nn_player_lvgl_t *ui, const char *id, nn_player_list_state_t state,
                             const nn_model_video_feed_t *feed)
{
    if (ui->model.phase != NN_PLAYER_ACTIVE || ui->model.report.kind != NN_MODEL_MEDIA_KIND_YT || !id ||
        strcmp(id, ui->model.report.id)) return false;
    ui->next_state = state;
    ui->next_videos = state == NN_PLAYER_SCHEDULE_READY && feed ? *feed : (nn_model_video_feed_t){0};
    if (ui->drawer) nn_channel_drawer_refresh(ui->drawer);
    return true;
}
