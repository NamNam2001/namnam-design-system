#include "nn_player_lvgl.h"

#include "nn_badge.h"
#include "nn_button.h"
#include "nn_content_font.h"
#include "nn_empty_state.h"
#include "nn_media_card.h"
#include "nn_slider.h"
#include "nn_spinner.h"
#include "nn_video_card.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

struct nn_player_lvgl {
    nn_player_t model;
    nn_player_lvgl_config_t config;
    lv_obj_t *home, *root, *backdrop, *source, *frame, *zoom, *controls, *slider, *elapsed, *skip;
    const lv_obj_t *cover;
    lv_timer_t *timer;
    lv_point_t down;
    lv_area_t fullscreen, source_rect;
    char report_id[481]; /* 120 UTF-8 code points plus terminator. */
    uint64_t now, tap_at;
    uint32_t tick;
    int tap_side, painted_skip;
    bool started_touch, tap_pending, painted_spinner, adopting;
};

nn_player_timing_t nn_player_lvgl_timing(const nn_tokens_t *t)
{
    return (nn_player_timing_t){
        .controls = t->motion_duration_video_controls, .spinner = t->motion_duration_video_spinner,
        .zoom = t->motion_duration_zoom, .fade = t->motion_duration_exit, .label = t->motion_duration_video_label
    };
}

static nn_player_timing_t timing(void)
{
    return nn_player_lvgl_timing(nn_ui_tokens());
}

static const char *copy(nn_player_lvgl_t *ui, const char *en, const char *vi)
{
    return ui->config.vi ? vi : en;
}

static void show(lv_obj_t *obj, bool visible)
{
    if (visible) lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

static lv_obj_t *layer(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

static lv_obj_t *words(lv_obj_t *parent, const char *text, int32_t size, uint16_t weight)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_color(label, nn_color(nn_ui_tokens()->on_accent), 0);
    lv_obj_set_style_text_font(label, nn_content_font(size, weight), 0);
    lv_label_set_text(label, text ? text : "");
    return label;
}

static void dispatch(nn_player_lvgl_t *ui, nn_player_event_t event);

static void on_button(lv_event_t *event)
{
    lv_obj_t *button = lv_event_get_current_target(event);
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    intptr_t command = (intptr_t)lv_obj_get_user_data(button);
    if (command < 0) nn_player_lvgl_action(ui, NN_PLAYER_STEP, -1);
    else nn_player_lvgl_action(ui, (nn_player_event_kind_t)command, 1);
}

static lv_obj_t *button(nn_player_lvgl_t *ui, lv_obj_t *parent, const char *text, int command)
{
    lv_obj_t *obj = nn_button_create(parent);
    nn_button_set_variant(obj, NN_BUTTON_VARIANT_SECONDARY);
    nn_button_set_text(obj, text);
    lv_obj_set_user_data(obj, (void *)(intptr_t)command);
    lv_obj_add_event_cb(obj, on_button, LV_EVENT_CLICKED, ui);
    return obj;
}

static void seek(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    uint64_t position = (uint64_t)nn_slider_get_value(lv_event_get_current_target(event)) * 1000;
    if (lv_event_get_code(event) == LV_EVENT_READY) {
        nn_player_lvgl_seek(ui, position);
    } else {
        nn_player_lvgl_action(ui, NN_PLAYER_INTERACT, 0);
    }
}

static lv_obj_t *bar(lv_obj_t *parent, lv_align_t align)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *obj = layer(parent);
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

static void paint(nn_player_lvgl_t *ui, bool rebuild)
{
    if (ui->model.phase != NN_PLAYER_ACTIVE) return;
    const nn_model_player_report_t *p = &ui->model.report;
    const nn_tokens_t *t = nn_ui_tokens();
    bool tv = p->kind == NN_MODEL_MEDIA_KIND_TV;
    bool ready = p->state == NN_MODEL_PLAYER_STATE_PLAYING || p->state == NN_MODEL_PLAYER_STATE_PAUSED;
    if (rebuild) {
        lv_obj_clean(ui->controls);
        ui->slider = ui->elapsed = ui->skip = NULL;
        ui->painted_skip = 0;
        nn_player_media_t media = lookup(ui, p->id);
        if (p->state == NN_MODEL_PLAYER_STATE_SWITCHING) {
            lv_obj_t *shade = layer(ui->controls);
            lv_obj_set_size(shade, lv_pct(100), lv_pct(100));
            lv_obj_set_style_bg_color(shade, nn_color(t->bg_scrim), 0);
            lv_obj_set_style_bg_opa(shade, t->opacity_video_scrim, 0);
            lv_obj_t *plate = nn_media_plate(shade, media.image, LV_SYMBOL_VIDEO);
            int32_t width = t->control_height_lg * 4;
            int32_t height = width * 9 / 16;
            lv_obj_set_size(plate, width, height);
            lv_obj_align(plate, LV_ALIGN_CENTER, 0, -t->type_title_line_height);
            lv_obj_t *identity = words(shade, media.title, t->type_title_size, t->font_weight_semibold);
            lv_obj_align_to(identity, plate, LV_ALIGN_OUT_BOTTOM_MID, 0, t->space_sm);
        }
        if (ui->model.controls_visible) {
            lv_obj_t *top = bar(ui->controls, LV_ALIGN_TOP_MID);
            nn_button_set_size(button(ui, top, LV_SYMBOL_LEFT, NN_PLAYER_CLOSE), NN_BUTTON_SIZE_SM);
            lv_obj_t *labels = layer(top);
            lv_obj_set_size(labels, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_flex_grow(labels, 1);
            lv_obj_set_flex_flow(labels, LV_FLEX_FLOW_COLUMN);
            lv_obj_t *title = words(labels, media.title, t->type_title_size, t->font_weight_semibold);
            lv_obj_set_width(title, lv_pct(100));
            lv_label_set_long_mode(title, LV_LABEL_LONG_MODE_DOTS);
            lv_label_set_max_lines(title, 1);
            if (tv && media.title) lv_label_set_text_fmt(title, "%" PRIu64 "  %s", media.number, media.title);
            if (media.now) {
                lv_obj_t *programme = words(labels, media.now, t->type_caption_size, t->font_weight_regular);
                lv_obj_set_width(programme, lv_pct(100));
                lv_label_set_long_mode(programme, LV_LABEL_LONG_MODE_DOTS);
                lv_label_set_max_lines(programme, 1);
            }
            if (tv || media.live) nn_badge_set_text(nn_badge_create(top), copy(ui, "LIVE", u8"TR\u1ef0C TI\u1ebeP"));
            if (tv && (ready || p->state == NN_MODEL_PLAYER_STATE_SWITCHING ||
                       p->state == NN_MODEL_PLAYER_STATE_BUFFERING)) {
                lv_obj_t *step = layer(ui->controls);
                lv_obj_set_size(step, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                lv_obj_set_style_pad_row(step, t->space_sm, 0);
                lv_obj_set_flex_flow(step, LV_FLEX_FLOW_COLUMN);
                lv_obj_align(step, LV_ALIGN_RIGHT_MID, -t->space_md, 0);
                button(ui, step, LV_SYMBOL_UP, NN_PLAYER_STEP);
                button(ui, step, LV_SYMBOL_DOWN, -1);
            } else if (!tv) {
                if (ready) lv_obj_center(button(ui, ui->controls,
                    p->state == NN_MODEL_PLAYER_STATE_PAUSED ? LV_SYMBOL_PLAY : LV_SYMBOL_PAUSE, NN_PLAYER_PAUSE));
                if (p->has_duration_ms && p->duration_ms >= 1000) {
                    char duration[24];
                    nn_video_card_duration(duration, sizeof(duration), p->duration_ms);
                    lv_obj_t *bottom = bar(ui->controls, LV_ALIGN_BOTTOM_MID);
                    ui->elapsed = words(bottom, "", t->type_caption_size, t->font_weight_regular);
                    ui->slider = nn_slider_create(bottom);
                    lv_obj_set_flex_grow(ui->slider, 1);
                    lv_obj_set_height(ui->slider, t->control_height_sm);
                    nn_slider_set_track_border_color(ui->slider, nn_color(t->on_accent));
                    nn_slider_set_range(ui->slider, 0, (int32_t)(p->duration_ms / 1000));
                    if (!ready) lv_obj_add_state(ui->slider, LV_STATE_DISABLED);
                    lv_obj_add_event_cb(ui->slider, seek, LV_EVENT_READY, ui);
                    lv_obj_add_event_cb(ui->slider, seek, LV_EVENT_VALUE_CHANGED, ui);
                    words(bottom, duration, t->type_caption_size, t->font_weight_regular);
                }
            }
        }
        ui->painted_spinner = nn_player_spinner(&ui->model, ui->now, timing());
        if (ui->painted_spinner) {
            lv_obj_t *spinner = nn_spinner_create_sized(ui->controls, NN_SPINNER_SIZE_LG);
            lv_obj_center(spinner);
            /* The host composes the picture again for every change, just when it needs its time to refill. */
            if (lv_obj_get_parent(ui->root) != ui->home) nn_spinner_set_stepping(spinner);
        }
        if (p->state == NN_MODEL_PLAYER_STATE_ERROR) {
            lv_obj_t *error = nn_empty_state_create(ui->controls, NN_EMPTY_STATE_ERROR, LV_SYMBOL_WARNING,
                copy(ui, "Could not load", u8"Kh\u00f4ng t\u1ea3i \u0111\u01b0\u1ee3c"), NULL, copy(ui, "Retry", u8"Th\u1eed l\u1ea1i"), on_button, ui);
            lv_obj_t *retry = nn_empty_state_action(error);
            lv_obj_set_user_data(retry, (void *)(intptr_t)NN_PLAYER_RETRY);
            lv_obj_center(error);
        }
    }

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

static void motion(nn_player_lvgl_t *ui)
{
    if (ui->zoom) lv_obj_delete(ui->zoom);
    nn_player_media_t media = lookup(ui, ui->model.source_id);
    ui->zoom = nn_media_plate(ui->root, media.image, ui->model.report.kind == NN_MODEL_MEDIA_KIND_TV ?
                            LV_SYMBOL_VIDEO : LV_SYMBOL_PLAY);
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
        lv_obj_clean(ui->controls);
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
    bool rebuild = before.phase != ui->model.phase || before.controls_visible != ui->model.controls_visible ||
        before.report.state != ui->model.report.state || (before.report.id && ui->model.report.id &&
            strcmp(before.report.id, ui->model.report.id)) ||
        before.report.has_duration_ms != ui->model.report.has_duration_ms ||
        before.report.duration_ms != ui->model.report.duration_ms ||
        ui->painted_spinner != nn_player_spinner(&ui->model, ui->now, t);
    if (event.kind == NN_PLAYER_REPORT && ui->model.report.id == event.report.id) {
        memmove(ui->report_id, event.report.id, strlen(event.report.id) + 1);
        ui->model.report.id = ui->report_id;
    }
    paint(ui, rebuild);
    if (intent.kind && !ui->adopting && ui->config.send) ui->config.send(ui->config.ctx, &intent);
}

static void tick_player(lv_timer_t *timer)
{
    nn_player_lvgl_t *ui = lv_timer_get_user_data(timer);
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_TICK });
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
            if (tv) nn_player_lvgl_action(ui, NN_PLAYER_STEP, dy < 0 ? 1 : -1);
            else if (dy > 0) nn_player_lvgl_action(ui, NN_PLAYER_CLOSE, 0);
        } else if (abs(dx) <= t->gesture_cross && abs(dy) <= t->gesture_cross) {
            int32_t x = up.x - rect.x1, width = lv_area_get_width(&rect);
            int side = x < width / 3 ? -1 : x > width * 2 / 3 ? 1 : 0;
            if (tv || !side) {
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
    ui->root = layer(parent);
    lv_obj_set_size(ui->root, lv_pct(100), lv_pct(100));
    lv_obj_add_flag(ui->root, LV_OBJ_FLAG_FLOATING | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_add_event_cb(ui->root, touch_frame, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->root, release, LV_EVENT_DELETE, ui);
    if (config->still_frame) ui->frame = nn_media_plate(ui->root, NULL, LV_SYMBOL_PLAY);
    else {
        ui->backdrop = layer(ui->root);
        lv_obj_set_size(ui->backdrop, lv_pct(100), lv_pct(100));
        lv_obj_set_style_bg_color(ui->backdrop, nn_color(nn_ui_tokens()->bg_scrim), 0);
        lv_obj_set_style_bg_opa(ui->backdrop, LV_OPA_COVER, 0);
    }
    ui->controls = layer(ui->root);
    lv_obj_set_size(ui->controls, lv_pct(100), lv_pct(100));
    ui->timer = lv_timer_create(tick_player, nn_ui_tokens()->motion_duration_micro / 2, ui);
    show(ui->root, false);
    return ui;
}

void nn_player_lvgl_open(nn_player_lvgl_t *ui, nn_model_media_kind_t kind, const char *id, lv_obj_t *image)
{
    if (ui->model.phase != NN_PLAYER_CLOSED) return;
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
    lv_obj_clean(ui->controls);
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
    dispatch(ui, (nn_player_event_t){ .kind = NN_PLAYER_REPORT, .report = *report });
}

void nn_player_lvgl_action(nn_player_lvgl_t *ui, nn_player_event_kind_t kind, int direction)
{
    dispatch(ui, (nn_player_event_t){ .kind = kind, .direction = direction });
}

void nn_player_lvgl_forget_source(nn_player_lvgl_t *ui) { ui->source = NULL; }
lv_obj_t *nn_player_lvgl_root(nn_player_lvgl_t *ui) { return ui->root; }
const nn_player_t *nn_player_lvgl_model(const nn_player_lvgl_t *ui) { return &ui->model; }
