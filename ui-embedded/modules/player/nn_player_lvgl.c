#include "nn_player_internal.h"

#include "nn_badge.h"
#include "nn_content_font.h"
#include "nn_empty_state.h"
#include "nn_media_action.h"
#include "nn_media_card.h"
#include "nn_parts.h"
#include "nn_slider.h"
#include "nn_spinner.h"
#include "nn_video_card.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

nn_player_timing_t nn_player_lvgl_timing(const nn_tokens_t *t)
{
    return (nn_player_timing_t){
        .controls = t->motion_duration_video_controls, .spinner = t->motion_duration_video_spinner,
        .zoom = t->motion_duration_zoom, .fade = t->motion_duration_exit, .label = t->motion_duration_video_label,
        .banner = t->motion_duration_video_banner
    };
}

static nn_player_timing_t timing(void)
{
    return nn_player_lvgl_timing(nn_ui_tokens());
}

const char *nn_player_copy(const nn_player_lvgl_t *ui, const char *en, const char *vi)
{
    return ui->config.vi ? vi : en;
}

static void show(lv_obj_t *obj, bool visible)
{
    if (visible) lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

lv_obj_t *nn_player_layer(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

lv_obj_t *nn_player_words(lv_obj_t *parent, const char *text, int32_t size, uint16_t weight)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_color(label, nn_color(nn_ui_tokens()->on_accent), 0);
    lv_obj_set_style_text_font(label, nn_content_font(size, weight), 0);
    lv_label_set_text(label, text ? text : "");
    return label;
}

static void dispatch(nn_player_lvgl_t *ui, nn_player_event_t event);

void nn_player_on_button(lv_event_t *event)
{
    lv_obj_t *button = lv_event_get_current_target(event);
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    intptr_t command = (intptr_t)lv_obj_get_user_data(button);
    if (command < 0) nn_player_lvgl_action(ui, NN_PLAYER_STEP, -1);
    else nn_player_lvgl_action(ui, (nn_player_event_kind_t)command, 1);
}

lv_obj_t *nn_player_action(nn_player_lvgl_t *ui, lv_obj_t *parent, const char *icon, const char *label, int command)
{
    lv_obj_t *obj = nn_media_action_create(parent, icon, label);
    lv_obj_set_user_data(obj, (void *)(intptr_t)command);
    lv_obj_add_event_cb(obj, nn_player_on_button, LV_EVENT_CLICKED, ui);
    return obj;
}

lv_obj_t *nn_player_line(lv_obj_t *parent, const char *text, int32_t size, uint16_t weight)
{
    lv_obj_t *label = nn_player_words(parent, text, size, weight);
    lv_obj_set_width(label, lv_pct(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_max_lines(label, 1);
    return label;
}

lv_obj_t *nn_player_bar(lv_obj_t *parent, lv_align_t align)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *obj = nn_player_layer(parent);
    lv_obj_set_size(obj, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_align(obj, align, 0, 0);
    lv_obj_set_style_bg_color(obj, nn_color(t->bg_scrim), 0);
    lv_obj_set_style_bg_opa(obj, t->opacity_video_scrim, 0);
    lv_obj_set_style_pad_hor(obj, t->space_md, 0);
    lv_obj_set_style_pad_column(obj, t->space_sm, 0);
    lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(obj, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    return obj;
}

static nn_player_media_t lookup(nn_player_lvgl_t *ui, const char *id)
{
    if (id && ui->config.lookup) return ui->config.lookup(ui->config.ctx, ui->model.report.kind, id);
    return (nn_player_media_t){ .title = id };
}

lv_obj_t *nn_player_live(const nn_player_lvgl_t *ui, lv_obj_t *parent)
{
    lv_obj_t *live = nn_badge_create(parent);
    nn_badge_set_tone(live, NN_BADGE_TONE_CRITICAL);
    nn_badge_set_text(live, nn_player_copy(ui, "LIVE", u8"Tr\u1ef1c ti\u1ebfp"));
    nn_content_font_badge(live);
    return live;
}

/* Back, the names and what the kind adds at the end. */
static void paint_top(nn_player_lvgl_t *ui, const nn_player_media_t *media)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *top = nn_player_bar(ui->controls, LV_ALIGN_TOP_MID);
    nn_player_action(ui, top, NN_PLAYER_ICON_BACK, NULL, NN_PLAYER_CLOSE);
    lv_obj_t *labels = nn_player_layer(top);
    lv_obj_set_size(labels, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(labels, 1);
    lv_obj_set_flex_flow(labels, LV_FLEX_FLOW_COLUMN);
    nn_player_line(labels, media->title, t->type_body_size, t->font_weight_semibold);
    if (ui->model.report.kind == NN_MODEL_MEDIA_KIND_TV) nn_player_tv_top(ui, top, labels);
    else {
        if (media->now) nn_player_line(labels, media->now, t->type_caption_size, t->font_weight_regular);
        if (media->live) nn_player_live(ui, top);
    }
}

/* The open panel, if it is painted already. It survives a rebuild and keeps its scroll position and a press. */
static lv_obj_t *open_panel(const nn_player_lvgl_t *ui)
{
    if (nn_player_drawer(ui->model.overlay)) return ui->drawer;
    return nn_player_popover(&ui->model) && ui->painted_popover == ui->model.overlay ? ui->popover : NULL;
}

static void clean(nn_player_lvgl_t *ui, const lv_obj_t *keep)
{
    for (int32_t i = (int32_t)lv_obj_get_child_count(ui->controls) - 1; i >= 0; i--) {
        lv_obj_t *child = lv_obj_get_child(ui->controls, i);
        if (child != keep) lv_obj_delete(child);
    }
    if (ui->drawer != keep) ui->drawer = NULL;
    if (ui->popover != keep) nn_player_popover_forget(ui);
    ui->slider = ui->elapsed = ui->skip = NULL;
    ui->painted_skip = 0;
    ui->late = false;
    nn_player_tv_forget(ui);
    nn_player_video_forget(ui);
}

int32_t nn_player_side_shift(const nn_player_lvgl_t *ui)
{
    return ui->drawer || ui->popover ? nn_ui_tokens()->layout_drawer_width / 2 : 0;
}

int32_t nn_player_middle_shift(const nn_player_lvgl_t *ui)
{
    if (!ui->bottom || ui->model.report.kind != NN_MODEL_MEDIA_KIND_YT) return 0;
    lv_obj_update_layout(ui->bottom);
    return (nn_ui_tokens()->media_action_height - lv_obj_get_height(ui->bottom)) / 2;
}

/* The spinner and the error sit in the middle of the picture that is still free. */
static void center(const nn_player_lvgl_t *ui, lv_obj_t *obj)
{
    lv_obj_align(obj, LV_ALIGN_CENTER, ui->drawer ? -nn_player_side_shift(ui) : 0, nn_player_middle_shift(ui));
}

static void rebuild_controls(nn_player_lvgl_t *ui)
{
    const nn_model_player_report_t *p = &ui->model.report;
    const bool tv = p->kind == NN_MODEL_MEDIA_KIND_TV;
    clean(ui, open_panel(ui));
    if (nn_player_bars(&ui->model)) {
        const nn_player_media_t media = lookup(ui, p->id);
        paint_top(ui, &media);
    }
    ui->painted_middle = nn_player_middle(&ui->model, ui->now, timing());
    if (!tv) nn_player_video_paint(ui, ui->painted_middle);
    nn_player_tv_paint(ui);
    nn_player_notice_paint(ui);
    ui->painted_spinner = nn_player_spinner(&ui->model, ui->now, timing());
    if (ui->painted_spinner) {
        lv_obj_t *spinner = nn_spinner_create_sized(ui->controls, NN_SPINNER_SIZE_LG);
        center(ui, spinner);
        /* The host composes the picture again for every change, just when it needs its time to refill. */
        if (lv_obj_get_parent(ui->root) != ui->home) nn_spinner_set_stepping(spinner);
    }
    if (p->state == NN_MODEL_PLAYER_STATE_ERROR && !nn_player_popover(&ui->model)) {
        lv_obj_t *error = nn_empty_state_create(ui->controls, NN_EMPTY_STATE_ERROR, LV_SYMBOL_WARNING,
            nn_player_copy(ui, "Could not load", u8"Kh\u00f4ng t\u1ea3i \u0111\u01b0\u1ee3c"), NULL,
            nn_player_copy(ui, "Retry", u8"Th\u1eed l\u1ea1i"), nn_player_on_button, ui);
        lv_obj_set_width(error, LV_SIZE_CONTENT);
        lv_obj_set_user_data(nn_empty_state_action(error), (void *)(intptr_t)NN_PLAYER_RETRY);
        center(ui, error);
    }
}

void nn_player_copy_text(char *out, size_t size, const char *text)
{
    size_t length = 0;
    while (length < size - 1 && text[length]) length++;
    /* The first byte left out must start a character. */
    while (length && ((unsigned char)text[length] & 0xC0) == 0x80) length--;
    memmove(out, text, length);
    out[length] = 0;
}

static void paint(nn_player_lvgl_t *ui, bool rebuild)
{
    if (ui->model.phase != NN_PLAYER_ACTIVE) return;
    const nn_model_player_report_t *p = &ui->model.report;
    const nn_tokens_t *t = nn_ui_tokens();
    if (rebuild) rebuild_controls(ui);

    if (ui->slider) {
        char elapsed[24];
        const int32_t second = (int32_t)(p->position_ms / 1000);
        /* Setting the value redraws the slider, so skip reports within the same second. */
        if (!lv_obj_has_state(ui->slider, LV_STATE_PRESSED) && nn_slider_get_value(ui->slider) != second) {
            nn_slider_set_value(ui->slider, second);
        }
        nn_video_card_duration(elapsed, sizeof(elapsed), (uint64_t)nn_slider_get_value(ui->slider) * 1000);
        if (strcmp(lv_label_get_text(ui->elapsed), elapsed)) lv_label_set_text(ui->elapsed, elapsed);
    }
    if (ui->painted_skip != ui->model.label) {
        if (ui->model.label) {
            if (!ui->skip) ui->skip = nn_badge_create(ui->controls);
            char label[16];
            lv_snprintf(label, sizeof(label), "%+d s", ui->model.label);
            nn_badge_set_text(ui->skip, label);
            lv_obj_align(ui->skip, ui->model.label < 0 ? LV_ALIGN_LEFT_MID : LV_ALIGN_RIGHT_MID,
                         ui->model.label < 0 ? t->space_md : -t->space_md, 0);
        } else {
            lv_obj_delete(ui->skip);
            ui->skip = NULL;
        }
        ui->painted_skip = ui->model.label;
    }
}

/* Paints the controls anew, or after the release: their buttons must outlive a press. */
static bool postpone(nn_player_lvgl_t *ui, bool drawer)
{
    /* A drag on the position may take longer than any tap, and its seek comes with the release. */
    const bool seeking = ui->slider && lv_obj_has_state(ui->slider, LV_STATE_PRESSED);
    if (!nn_press_hold(&ui->hold) && !seeking) return false;
    ui->late = true;
    /* It keeps its rows, but must let go of a list that was released. */
    if (drawer && ui->drawer) nn_channel_drawer_refresh(ui->drawer);
    return true;
}

static void placed(lv_obj_t *obj, const lv_area_t *rect)
{
    lv_obj_set_pos(obj, rect->x1, rect->y1);
    lv_obj_set_size(obj, lv_area_get_width(rect), lv_area_get_height(rect));
}

static bool image_rect(nn_player_lvgl_t *ui)
{
    if (!ui->source || !lv_obj_is_valid(ui->source) || lv_obj_has_flag(ui->source, LV_OBJ_FLAG_HIDDEN)) return false;
    lv_area_t r, clip, panel;
    lv_obj_get_coords(ui->source, &r);
    lv_obj_get_coords(ui->root, &panel);
    lv_obj_t *parent = lv_obj_get_parent(ui->source);
    while (parent && !lv_obj_has_flag(parent, LV_OBJ_FLAG_SCROLLABLE)) {
        if (lv_obj_has_flag(parent, LV_OBJ_FLAG_HIDDEN)) return false;
        parent = lv_obj_get_parent(parent);
    }
    if (parent) lv_obj_get_content_coords(parent, &clip);
    else clip = panel;
    if (r.x1 < clip.x1 || r.y1 < clip.y1 || r.x2 > clip.x2 || r.y2 > clip.y2) return false;
    lv_area_move(&r, -panel.x1, -panel.y1);
    ui->source_rect = r;
    return true;
}

static void zoom_progress(void *context, int32_t value)
{
    nn_player_lvgl_t *ui = context;
    bool reverse = ui->model.phase == NN_PLAYER_EXITING;
    const lv_area_t *from = reverse ? &ui->fullscreen : &ui->source_rect;
    const lv_area_t *to = reverse ? &ui->source_rect : &ui->fullscreen;
    lv_area_t rect = {
        from->x1 + (to->x1 - from->x1) * value / 256,
        from->y1 + (to->y1 - from->y1) * value / 256,
        from->x2 + (to->x2 - from->x2) * value / 256,
        from->y2 + (to->y2 - from->y2) * value / 256,
    };
    placed(ui->zoom, &rect);
}

static const char *zoom_glyph(const nn_player_lvgl_t *ui)
{
    return ui->model.report.kind == NN_MODEL_MEDIA_KIND_TV ? LV_SYMBOL_VIDEO : LV_SYMBOL_PLAY;
}

static uint32_t zoom_key(const nn_player_media_t *media)
{
    return media->handle ? nn_text_key(NN_TEXT_KEY, media->handle) : 0;
}

/* A full-panel picture, so it is painted again only when it differs. */
void nn_player_zoom_refresh(nn_player_lvgl_t *ui, nn_model_image_handle_t handle)
{
    if (!ui->zoom) return;
    const nn_player_media_t media = lookup(ui, ui->model.source_id);
    const uint32_t key = zoom_key(&media);
    if (handle) {
        if (!media.handle || strcmp(media.handle, handle)) return;
    } else {
        const lv_obj_t *old = lv_obj_get_child(ui->zoom, 0);
        const void *shown = old && lv_obj_check_type(old, &lv_image_class) ? lv_image_get_src((lv_obj_t *)old) : NULL;
        if (shown == media.image && key == ui->zoom_key) return;
    }
    ui->zoom_key = key;
    nn_media_plate_set_image(ui->zoom, media.image, zoom_glyph(ui));
}

static void motion(nn_player_lvgl_t *ui)
{
    if (ui->zoom) lv_obj_delete(ui->zoom);
    const nn_player_media_t media = lookup(ui, ui->model.source_id);
    ui->zoom_key = zoom_key(&media);
    ui->zoom = nn_media_plate(ui->root, media.image, zoom_glyph(ui));
    lv_obj_set_user_data(ui->zoom, ui);
    lv_obj_move_to_index(ui->zoom, lv_obj_get_index(ui->controls));
    if (ui->config.reduced_motion) {
        placed(ui->zoom, &ui->fullscreen);
        return;
    }
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, ui);
    lv_anim_set_exec_cb(&anim, zoom_progress);
    lv_anim_set_values(&anim, 0, 256);
    lv_anim_set_duration(&anim, timing().zoom);
    lv_anim_set_path_cb(&anim, nn_anim_path(&nn_ui_tokens()->motion_easing_standard));
    zoom_progress(ui, 0);
    lv_anim_start(&anim);
}

static void faded(lv_anim_t *anim)
{
    lv_obj_t *obj = lv_anim_get_user_data(anim);
    nn_player_lvgl_t *ui = lv_obj_get_user_data(obj);
    ui->zoom = NULL;
    lv_obj_delete(obj);
}

/* The id may stand in a list that the host replaces while it handles the intent. */
static void send_intent(const nn_player_lvgl_t *ui, nn_player_intent_t intent)
{
    char id[sizeof(ui->report_id)];
    if (intent.id) {
        const size_t length = strlen(intent.id);
        if (length >= sizeof(id)) return; /* No report could name it either. */
        memcpy(id, intent.id, length + 1);
        intent.id = id;
    }
    ui->config.send(ui->config.ctx, &intent);
}

static void dispatch(nn_player_lvgl_t *ui, nn_player_event_t event)
{
    uint32_t tick = lv_tick_get();
    ui->now += tick - ui->tick;
    ui->tick = tick;
    const nn_player_t before = ui->model;
    nn_player_timing_t t = timing();
    if (event.kind == NN_PLAYER_CLOSE || (event.kind == NN_PLAYER_REPORT &&
        event.report.state == NN_MODEL_PLAYER_STATE_ENDED)) event.source_hidden = ui->config.reduced_motion || !image_rect(ui);
    nn_player_intent_t intent = nn_player_reduce(&ui->model, event, ui->now, t);

    if (before.phase == NN_PLAYER_CLOSED && ui->model.phase == NN_PLAYER_ACTIVE) {
        show(ui->root, true);
        if (ui->frame) show(ui->frame, true);
        if (ui->backdrop) show(ui->backdrop, lv_obj_get_parent(ui->root) == ui->home);
        if (!event.source_hidden || ui->config.reduced_motion) motion(ui);
    } else if (before.phase == NN_PLAYER_ACTIVE && ui->model.phase == NN_PLAYER_EXITING) {
        ui->tap_pending = false;
        lv_anim_delete(ui, zoom_progress);
        if (ui->zoom) { lv_obj_delete(ui->zoom); ui->zoom = NULL; }
        clean(ui, NULL);
        if (ui->backdrop) show(ui->backdrop, false);
        if (ui->config.exiting) ui->config.exiting(ui->config.ctx);
        if (!event.source_hidden) {
            if (ui->frame) show(ui->frame, false);
            motion(ui);
        } else if (ui->frame) nn_ui_fade(ui->frame, LV_OPA_COVER, LV_OPA_TRANSP, t.fade,
                                       &nn_ui_tokens()->motion_easing_exit, NULL);
    } else if (before.phase == NN_PLAYER_EXITING && ui->model.phase == NN_PLAYER_CLOSED) {
        if (ui->zoom) { lv_obj_delete(ui->zoom); ui->zoom = NULL; }
        show(ui->root, false);
        if (ui->frame) lv_obj_set_style_opa(ui->frame, LV_OPA_COVER, 0);
        if (ui->config.closed) ui->config.closed(ui->config.ctx);
        return;
    }
    if (!before.has_frame && ui->model.has_frame && ui->zoom && ui->model.phase == NN_PLAYER_ACTIVE) {
        lv_anim_delete(ui, zoom_progress);
        if (ui->config.reduced_motion) {
            lv_obj_delete(ui->zoom);
            ui->zoom = NULL;
        } else nn_ui_fade(ui->zoom, LV_OPA_COVER, LV_OPA_TRANSP, t.fade, &nn_ui_tokens()->motion_easing_standard, faded);
    }
    const bool stays = before.phase == NN_PLAYER_ACTIVE && ui->model.phase == NN_PLAYER_ACTIVE;
    bool rebuild = ui->late || before.phase != ui->model.phase || before.controls_visible != ui->model.controls_visible ||
        before.overlay != ui->model.overlay || nn_player_banner(&before) != nn_player_banner(&ui->model) ||
        before.report.state != ui->model.report.state || (before.report.id && ui->model.report.id &&
            strcmp(before.report.id, ui->model.report.id)) ||
        before.report.has_duration_ms != ui->model.report.has_duration_ms ||
        before.report.duration_ms != ui->model.report.duration_ms ||
        before.notice != ui->model.notice || ui->painted_middle != nn_player_middle(&ui->model, ui->now, t) ||
        ui->painted_spinner != nn_player_spinner(&ui->model, ui->now, t);
    /* Read here: the id of before is overwritten below. */
    const bool other = before.report.id && ui->model.report.id && strcmp(before.report.id, ui->model.report.id);
    /* A drag on the position ends with the video it belongs to. Later it would move the new one. */
    const bool seeking = other && ui->slider && lv_obj_has_state(ui->slider, LV_STATE_PRESSED);
    if (ui->model.phase != NN_PLAYER_ACTIVE || other) {
        if (before.phase == NN_PLAYER_ACTIVE) nn_player_video_changed(ui);
    }
    if (event.kind == NN_PLAYER_REPORT && ui->model.report.id == event.report.id) {
        memmove(ui->report_id, event.report.id, strlen(event.report.id) + 1);
        ui->model.report.id = ui->report_id;
    }
    if (ui->model.overlay != before.overlay) nn_player_tv_opened(ui);
    if (stays && rebuild && !seeking && postpone(ui, event.kind != NN_PLAYER_TICK)) rebuild = false;
    paint(ui, rebuild);
    if (intent.kind && !ui->adopting && ui->config.send) send_intent(ui, intent);
}

static void tick_player(lv_timer_t *timer)
{
    nn_player_lvgl_t *ui = lv_timer_get_user_data(timer);
    const bool held = nn_press_hold(&ui->hold); /* Every time, so that each press counts from its start. */
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_TICK });
    if (ui->schedule_late && !held) nn_player_schedule_paint(ui);
    if (ui->tap_pending && ui->now >= ui->tap_at + timing().zoom) {
        ui->tap_pending = false;
        nn_player_lvgl_action(ui, NN_PLAYER_TOGGLE_CONTROLS, 0);
    }
}

static void touch_frame(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    lv_event_code_t code = lv_event_get_code(event);
    lv_indev_t *input = lv_indev_active();
    if (!input || ui->model.phase != NN_PLAYER_ACTIVE) return;
    if (code == LV_EVENT_PRESSED) {
        lv_indev_get_point(input, &ui->down);
        ui->started_touch = true;
    } else if (code == LV_EVENT_PRESS_LOST) {
        ui->started_touch = false;
    } else if (code == LV_EVENT_RELEASED && ui->started_touch) {
        lv_point_t up;
        lv_indev_get_point(input, &up);
        ui->started_touch = false;
        int32_t dx = up.x - ui->down.x, dy = up.y - ui->down.y;
        const nn_tokens_t *t = nn_ui_tokens();
        bool tv = ui->model.report.kind == NN_MODEL_MEDIA_KIND_TV;
        lv_area_t rect;
        lv_obj_get_coords(ui->root, &rect);
        if (ui->down.y - rect.y1 < t->gesture_edge && dy >= t->gesture_travel) return; /* Opens the quick controls. */
        if (abs(dy) >= t->gesture_travel && abs(dx) <= t->gesture_cross) {
            if (tv) nn_player_lvgl_action(ui, NN_PLAYER_SWIPE, dy < 0 ? 1 : -1);
            else if (dy > 0) nn_player_lvgl_action(ui, NN_PLAYER_CLOSE, 0);
        } else if (abs(dx) <= t->gesture_cross && abs(dy) <= t->gesture_cross) {
            int32_t x = up.x - rect.x1, width = lv_area_get_width(&rect);
            int side = x < width / 3 ? -1 : x > width * 2 / 3 ? 1 : 0;
            if (tv || !side || ui->model.overlay != NN_PLAYER_OVERLAY_NONE) {
                ui->tap_pending = false;
                nn_player_lvgl_action(ui, NN_PLAYER_TOGGLE_CONTROLS, 0);
            } else if (ui->tap_pending && ui->tap_side == side) {
                ui->tap_pending = false;
                nn_player_lvgl_action(ui, NN_PLAYER_SKIP, side);
            } else {
                ui->tap_pending = true;
                ui->tap_side = side;
                ui->tap_at = ui->now;
            }
        }
    }
}

static void release(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    lv_anim_delete(ui, zoom_progress);
    lv_timer_delete(ui->timer);
    lv_free(ui);
}

nn_player_lvgl_t *nn_player_lvgl_create(lv_obj_t *parent, const nn_player_lvgl_config_t *config)
{
    nn_player_lvgl_t *ui = lv_malloc_zeroed(sizeof(*ui));
    if (!ui) return NULL;
    ui->config = *config;
    ui->tick = lv_tick_get();
    ui->home = parent;
    ui->root = nn_player_layer(parent);
    lv_obj_set_size(ui->root, lv_pct(100), lv_pct(100));
    lv_obj_add_flag(ui->root, LV_OBJ_FLAG_FLOATING | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_add_event_cb(ui->root, touch_frame, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->root, release, LV_EVENT_DELETE, ui);
    if (config->still_frame) ui->frame = nn_media_plate(ui->root, NULL, LV_SYMBOL_PLAY);
    else {
        ui->backdrop = nn_player_layer(ui->root);
        lv_obj_set_size(ui->backdrop, lv_pct(100), lv_pct(100));
        lv_obj_set_style_bg_color(ui->backdrop, nn_color(nn_ui_tokens()->bg_scrim), 0);
        lv_obj_set_style_bg_opa(ui->backdrop, LV_OPA_COVER, 0);
    }
    ui->controls = nn_player_layer(ui->root);
    lv_obj_set_size(ui->controls, lv_pct(100), lv_pct(100));
    ui->timer = lv_timer_create(tick_player, nn_ui_tokens()->motion_duration_micro / 2, ui);
    show(ui->root, false);
    return ui;
}

void nn_player_lvgl_open(nn_player_lvgl_t *ui, nn_model_media_kind_t kind, const char *id, lv_obj_t *image)
{
    const size_t length = strlen(id);
    if (ui->model.phase != NN_PLAYER_CLOSED || length >= sizeof(ui->source_id)) return;
    memmove(ui->source_id, id, length + 1);
    id = ui->source_id;
    show(ui->root, true);
    lv_obj_update_layout(ui->root);
    int32_t w = lv_obj_get_width(ui->root), h = lv_obj_get_height(ui->root);
    int32_t height = w * 9 / 16, top = (h - height) / 2;
    ui->fullscreen = (lv_area_t){0, top, w - 1, top + height - 1};
    if (ui->frame) placed(ui->frame, &ui->fullscreen);
    ui->source = image;
    bool visible = image_rect(ui);
    if (!visible) ui->source_rect = ui->fullscreen;
    const lv_area_t *r = &ui->source_rect;
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_OPEN, .report = { .kind = kind, .id = id },
        .source_hidden = !visible, .source_rect = { r->x1, r->y1, (uint64_t)lv_area_get_width(r), (uint64_t)lv_area_get_height(r) } });
}

void nn_player_lvgl_seek(nn_player_lvgl_t *ui, uint64_t position_ms)
{
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_SEEK, .position_ms = position_ms });
}

void nn_player_lvgl_adopt(nn_player_lvgl_t *ui, nn_model_media_kind_t kind, const char *id)
{
    ui->adopting = true;
    nn_player_lvgl_open(ui, kind, id, NULL);
    ui->adopting = false;
}

void nn_player_lvgl_abort(nn_player_lvgl_t *ui)
{
    if (ui->model.phase == NN_PLAYER_ACTIVE) nn_player_lvgl_action(ui, NN_PLAYER_CLOSE, 0);
    if (ui->model.phase != NN_PLAYER_EXITING) return;
    lv_anim_delete(ui, zoom_progress);
    if (ui->now < ui->model.exit_at) ui->now = ui->model.exit_at;
    nn_player_lvgl_action(ui, NN_PLAYER_TICK, 0);
}

void nn_player_lvgl_set_plane(nn_player_lvgl_t *ui, lv_obj_t *plane)
{
    ui->started_touch = false;
    /* LVGL's labels register pending work on their display and look it up again later, so none may be
     * pending across the move: rebuild the controls and finish the layout of the rest. */
    clean(ui, NULL);
    lv_obj_mark_layout_as_dirty(ui->root);
    lv_obj_update_layout(ui->root);
    lv_obj_set_parent(ui->root, plane ? plane : ui->home);
    if (ui->backdrop) show(ui->backdrop, !plane && ui->model.phase == NN_PLAYER_ACTIVE);
    paint(ui, true);
}

void nn_player_lvgl_set_cover(nn_player_lvgl_t *ui, const lv_obj_t *cover)
{
    ui->cover = cover;
    show(ui->controls, !cover);
}

static size_t add_block(const lv_obj_t *obj, const lv_area_t *bounds, lv_area_t *areas, size_t capacity, size_t count)
{
    if (!obj || lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return count;
    lv_area_t area;
    lv_obj_get_coords(obj, &area);
    const int32_t rim = nn_ui_tokens()->stroke_focus; /* Anti-aliased edges and rings. */
    area = (lv_area_t){
        LV_MAX(area.x1 - rim, bounds->x1), LV_MAX(area.y1 - rim, bounds->y1),
        LV_MIN(area.x2 + rim, bounds->x2), LV_MIN(area.y2 + rim, bounds->y2),
    };
    if (area.x1 > area.x2 || area.y1 > area.y2) return count;
    if (count < capacity) {
        areas[count] = area;
        return count + 1;
    }
    lv_area_t *last = areas + capacity - 1;
    last->x1 = LV_MIN(last->x1, area.x1);
    last->y1 = LV_MIN(last->y1, area.y1);
    last->x2 = LV_MAX(last->x2, area.x2);
    last->y2 = LV_MAX(last->y2, area.y2);
    return count;
}

size_t nn_player_lvgl_blocks(const nn_player_lvgl_t *ui, lv_area_t *areas, size_t capacity)
{
    size_t count = 0;
    if (!capacity || lv_obj_has_flag(ui->root, LV_OBJ_FLAG_HIDDEN)) return 0;
    lv_obj_update_layout(ui->root);
    lv_area_t bounds; /* The root covers the plane. */
    lv_obj_get_coords(ui->root, &bounds);
    count = add_block(ui->backdrop, &bounds, areas, capacity, count);
    count = add_block(ui->frame, &bounds, areas, capacity, count);
    count = add_block(ui->zoom, &bounds, areas, capacity, count);
    count = add_block(ui->cover, &bounds, areas, capacity, count);
    const uint32_t children = ui->cover ? 0 : lv_obj_get_child_count(ui->controls);
    for (uint32_t i = 0; i < children; i++)
        count = add_block(lv_obj_get_child(ui->controls, (int32_t)i), &bounds, areas, capacity, count);
    return count;
}

void nn_player_lvgl_report(nn_player_lvgl_t *ui, const nn_model_player_report_t *report)
{
    if (!report || !report->id || strlen(report->id) >= sizeof(ui->report_id)) return;
    nn_model_player_report_t own = *report; /* dispatch copies the id. */
    own.error_code = NULL; /* Nothing shows it, so it is not kept. */
    own.has_error_code = false;
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_REPORT, .report = own });
}

void nn_player_lvgl_action(nn_player_lvgl_t *ui, nn_player_event_kind_t kind, int direction)
{
    dispatch(ui, (nn_player_event_t){ .kind = kind, .direction = direction });
}

void nn_player_lvgl_show(nn_player_lvgl_t *ui, nn_player_overlay_t overlay)
{
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_SHOW, .overlay = overlay });
}

void nn_player_lvgl_request(nn_player_lvgl_t *ui, nn_player_intent_kind_t kind, const char *id, int value)
{
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_REQUEST, .request = kind, .id = id, .value = value });
}

void nn_player_lvgl_set_notice(nn_player_lvgl_t *ui, nn_model_media_notice_kind_t kind, bool changed)
{
    const bool same = ui->model.notice == kind;
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_NOTICE, .notice = kind });
    if (same && changed && kind != NN_MODEL_MEDIA_NOTICE_KIND_NONE && !postpone(ui, false)) paint(ui, true);
}

lv_obj_t *nn_player_lvgl_drawer(nn_player_lvgl_t *ui) { return ui->drawer; }
void nn_player_lvgl_forget_source(nn_player_lvgl_t *ui) { ui->source = NULL; }
lv_obj_t *nn_player_lvgl_root(nn_player_lvgl_t *ui) { return ui->root; }
const nn_player_t *nn_player_lvgl_model(const nn_player_lvgl_t *ui) { return &ui->model; }
