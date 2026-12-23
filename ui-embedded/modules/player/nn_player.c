#include "nn_player.h"

#include <string.h>

enum { SKIP_S = 10 };

static void touch(nn_player_t *player, uint64_t now, nn_player_timing_t times)
{
    player->controls_visible = true;
    player->hide_at = now + times.controls;
}

static void open_player(nn_player_t *player, uint64_t now, nn_player_timing_t times)
{
    player->phase = NN_PLAYER_ACTIVE;
    player->opened_at = now;
    player->has_frame = false;
    player->label = 0;
    player->banner_until = 0;
    player->notice = NN_MODEL_MEDIA_NOTICE_KIND_NONE;
    touch(player, now, times);
}

static void exit_player(nn_player_t *player, bool source_hidden, uint64_t now,
                        nn_player_timing_t times, nn_player_intent_t *intent)
{
    player->phase = NN_PLAYER_EXITING;
    player->exit_at = now + (source_hidden ? times.fade : times.zoom);
    player->controls_visible = false;
    player->overlay = NN_PLAYER_OVERLAY_NONE;
    player->notice = NN_MODEL_MEDIA_NOTICE_KIND_NONE;
    intent->kind = NN_MEDIA_CLOSE;
}

static void apply_report(nn_player_t *player, const nn_player_event_t *event,
                         uint64_t now, nn_player_timing_t times, nn_player_intent_t *intent)
{
    const nn_model_player_report_t *report = &event->report;
    if (!report->id || player->report.kind != report->kind ||
        (strcmp(player->report.id, report->id) && report->state != NN_MODEL_PLAYER_STATE_SWITCHING)) return;
    const bool tv = report->kind == NN_MODEL_MEDIA_KIND_TV;
    if (report->state == NN_MODEL_PLAYER_STATE_PLAYING && !player->has_frame) {
        player->has_frame = true;
        player->frame_at = now;
    }
    if (player->report.state != report->state &&
        (report->state == NN_MODEL_PLAYER_STATE_ERROR || report->state == NN_MODEL_PLAYER_STATE_PAUSED ||
         (report->state == NN_MODEL_PLAYER_STATE_PLAYING && player->controls_visible))) {
        touch(player, now, times);
    }
    if (strcmp(player->report.id, report->id)) {
        player->opened_at = now;
        player->banner_until = tv ? now + times.banner : 0;
        player->notice = NN_MODEL_MEDIA_NOTICE_KIND_NONE; /* It spoke about the old video. */
        player->label = 0;
        if (player->overlay == NN_PLAYER_OVERLAY_SCHEDULE) { /* It names the old channel. */
            player->overlay = NN_PLAYER_OVERLAY_NONE;
            touch(player, now, times);
        }
        if (player->overlay == NN_PLAYER_OVERLAY_NEXT) /* The list of the old video is gone. */
            *intent = (nn_player_intent_t){ .kind = NN_MEDIA_NEXT_LIST, .id = report->id };
    } else if (tv && player->report.state == NN_MODEL_PLAYER_STATE_SWITCHING && player->report.state != report->state) {
        player->banner_until = report->state == NN_MODEL_PLAYER_STATE_ERROR ? 0 : now + times.banner;
    }
    player->report = *report;
    if (report->state == NN_MODEL_PLAYER_STATE_ENDED) {
        exit_player(player, event->source_hidden, now, times, intent);
    }
}

static void close_overlay(nn_player_t *player, uint64_t now, nn_player_timing_t times)
{
    const bool drawer = nn_player_drawer(player->overlay);
    player->overlay = NN_PLAYER_OVERLAY_NONE;
    if (drawer) {
        player->controls_visible = false;
        player->banner_until = 0;
    } else {
        touch(player, now, times);
    }
}

static void show_overlay(nn_player_t *player, nn_player_overlay_t overlay, uint64_t now,
                         nn_player_timing_t times, nn_player_intent_t *intent)
{
    const bool tv = player->report.kind == NN_MODEL_MEDIA_KIND_TV;
    if (!tv && (overlay == NN_PLAYER_OVERLAY_CHANNELS || overlay == NN_PLAYER_OVERLAY_SCHEDULE)) return;
    if (tv && overlay == NN_PLAYER_OVERLAY_NEXT) return;
    if (overlay == player->overlay || overlay == NN_PLAYER_OVERLAY_NONE) {
        if (player->overlay != NN_PLAYER_OVERLAY_NONE) close_overlay(player, now, times);
        return;
    }
    player->overlay = overlay;
    touch(player, now, times);
    if (overlay == NN_PLAYER_OVERLAY_SCHEDULE || overlay == NN_PLAYER_OVERLAY_NEXT) {
        *intent = (nn_player_intent_t){ .id = player->report.id,
            .kind = overlay == NN_PLAYER_OVERLAY_NEXT ? NN_MEDIA_NEXT_LIST : NN_MEDIA_SCHEDULE };
    }
}

static bool can_step(const nn_player_t *player, int direction)
{
    const nn_model_player_state_t state = player->report.state;
    return (direction == -1 || direction == 1) &&
           (player->report.kind == NN_MODEL_MEDIA_KIND_YT || state == NN_MODEL_PLAYER_STATE_PLAYING || state == NN_MODEL_PLAYER_STATE_SWITCHING ||
            state == NN_MODEL_PLAYER_STATE_BUFFERING || state == NN_MODEL_PLAYER_STATE_ERROR);
}

/* Another channel makes an open popover meaningless. The drawer stays for the next choice. */
static void leave_popover(nn_player_t *player)
{
    if (!nn_player_drawer(player->overlay)) player->overlay = NN_PLAYER_OVERLAY_NONE;
}

/* The button of a notice takes it away. */
static bool answer(nn_player_t *player, nn_model_media_notice_kind_t notice)
{
    if (player->notice != notice) return false;
    player->notice = NN_MODEL_MEDIA_NOTICE_KIND_NONE;
    return true;
}

static void request(nn_player_t *player, const nn_player_event_t *event, nn_player_intent_t *intent)
{
    const bool tv = player->report.kind == NN_MODEL_MEDIA_KIND_TV;
    const bool named = event->id && *event->id;
    const bool channel = tv && named;
    switch (event->request) {
    case NN_MEDIA_TUNE:
    case NN_MEDIA_LAST_CHANNEL:
        if (!channel || !strcmp(event->id, player->report.id)) return;
        leave_popover(player);
        break;
    case NN_MEDIA_FAVORITE:
    case NN_MEDIA_SCHEDULE:
        if (!channel) return;
        break;
    case NN_MEDIA_PLAY:
        if (tv || !named || !strcmp(event->id, player->report.id)) return;
        player->overlay = NN_PLAYER_OVERLAY_NONE; /* Chosen, so the picture is free again. */
        break;
    case NN_MEDIA_NEXT_LIST:
        if (tv || !named) return;
        break;
    case NN_MEDIA_AUTOPLAY:
        if (tv || event->value < 0) return;
        break;
    case NN_MEDIA_CANCEL_NEXT:
        if (!answer(player, NN_MODEL_MEDIA_NOTICE_KIND_NEXT)) return;
        break;
    case NN_MEDIA_STILL_WATCHING:
        if (!answer(player, NN_MODEL_MEDIA_NOTICE_KIND_STILL_WATCHING)) return;
        break;
    case NN_MEDIA_VOLUME:
    case NN_MEDIA_BRIGHTNESS:
    case NN_MEDIA_MUTE:
    case NN_MEDIA_SLEEP:
        if (event->value < 0) return;
        break;
    default: return;
    }
    *intent = (nn_player_intent_t){ .kind = event->request, .id = event->id, .value = event->value };
}

nn_player_intent_t nn_player_reduce(nn_player_t *player, nn_player_event_t event,
                                   uint64_t now, nn_player_timing_t times)
{
    nn_player_intent_t intent = {0};
    if (event.kind == NN_PLAYER_OPEN && player->phase == NN_PLAYER_CLOSED && event.report.id) {
        open_player(player, now, times);
        player->report = (nn_model_player_report_t){
            .kind = event.report.kind, .id = event.report.id, .state = NN_MODEL_PLAYER_STATE_OPENING
        };
        player->source_id = event.report.id;
        player->source_rect = event.source_rect;
        intent = (nn_player_intent_t){
            .kind = NN_MEDIA_OPEN, .media_kind = event.report.kind, .id = event.report.id,
            .source_rect = event.source_rect
        };
    } else if (player->phase == NN_PLAYER_ACTIVE) {
        const nn_model_player_report_t *report = &player->report;
        bool yt = report->kind == NN_MODEL_MEDIA_KIND_YT;
        bool stable = report->state == NN_MODEL_PLAYER_STATE_PLAYING || report->state == NN_MODEL_PLAYER_STATE_PAUSED;
        bool directional = event.direction == -1 || event.direction == 1;
        switch (event.kind) {
        case NN_PLAYER_REPORT: apply_report(player, &event, now, times, &intent); break;
        case NN_PLAYER_TOGGLE_CONTROLS:
            if (player->overlay != NN_PLAYER_OVERLAY_NONE) close_overlay(player, now, times);
            else if (player->controls_visible) player->controls_visible = false;
            else touch(player, now, times);
            break;
        case NN_PLAYER_INTERACT: touch(player, now, times); break;
        case NN_PLAYER_CLOSE: exit_player(player, event.source_hidden, now, times, &intent); break;
        case NN_PLAYER_PAUSE:
            if (yt && stable) intent.kind = NN_MEDIA_TOGGLE_PAUSE;
            break;
        case NN_PLAYER_SEEK:
            if (yt && stable && report->has_duration_ms) {
                intent.kind = NN_MEDIA_SEEK;
                intent.position_ms = event.position_ms < report->duration_ms ? event.position_ms : report->duration_ms;
            }
            break;
        case NN_PLAYER_SKIP:
            if (yt && stable && report->has_duration_ms && directional) {
                /* Taps in a row add up. Each one is an intent of its own. */
                const bool more = player->label * event.direction > 0 && now < player->label_until;
                player->label = (more ? player->label : 0) + event.direction * SKIP_S;
                player->label_until = now + times.label;
                intent.kind = NN_MEDIA_SEEK_REL;
                intent.delta = event.direction * SKIP_S * 1000;
            }
            break;
        case NN_PLAYER_STEP:
        case NN_PLAYER_SWIPE:
            if (can_step(player, event.direction) && (!yt || event.kind == NN_PLAYER_STEP)) {
                leave_popover(player);
                intent.kind = yt ? NN_MEDIA_VIDEO_STEP : NN_MEDIA_CHANNEL_STEP;
                intent.delta = event.direction;
            }
            break;
        case NN_PLAYER_RETRY:
            if (report->state == NN_MODEL_PLAYER_STATE_ERROR) {
                open_player(player, now, times);
                intent.kind = NN_MEDIA_RETRY;
            }
            break;
        case NN_PLAYER_SHOW: show_overlay(player, event.overlay, now, times, &intent); break;
        case NN_PLAYER_REQUEST: request(player, &event, &intent); break;
        case NN_PLAYER_NOTICE:
            if (yt) player->notice = event.notice;
            break;
        default: break;
        }
        if (intent.kind && player->phase == NN_PLAYER_ACTIVE) touch(player, now, times);
        if (intent.kind && event.kind == NN_PLAYER_SWIPE) player->controls_visible = false;
    }

    if (player->phase == NN_PLAYER_EXITING && now >= player->exit_at) *player = (nn_player_t){0};
    if (player->phase == NN_PLAYER_ACTIVE && player->report.state == NN_MODEL_PLAYER_STATE_PLAYING &&
        !player->report.buffering && player->controls_visible && now >= player->hide_at &&
        (player->overlay == NN_PLAYER_OVERLAY_NONE || nn_player_drawer(player->overlay))) {
        player->controls_visible = false;
        player->banner_until = 0; /* The bar has named the channel. */
    }
    if (player->report.state != NN_MODEL_PLAYER_STATE_SWITCHING && now >= player->banner_until) player->banner_until = 0;
    if (player->label && now >= player->label_until) player->label = 0;
    return intent;
}

bool nn_player_spinner(const nn_player_t *player, uint64_t now, nn_player_timing_t times)
{
    /* Play has the centre while a paused video loads a new position. */
    if (player->controls_visible && player->report.kind == NN_MODEL_MEDIA_KIND_YT &&
        player->report.state == NN_MODEL_PLAYER_STATE_PAUSED) return false;
    return player->phase == NN_PLAYER_ACTIVE &&
           (((player->report.state == NN_MODEL_PLAYER_STATE_OPENING ||
              player->report.state == NN_MODEL_PLAYER_STATE_SWITCHING) && now >= player->opened_at + times.spinner) ||
            player->report.state == NN_MODEL_PLAYER_STATE_BUFFERING || player->report.buffering);
}

bool nn_player_bars(const nn_player_t *player)
{
    return player->controls_visible && !nn_player_drawer(player->overlay);
}

bool nn_player_banner(const nn_player_t *player)
{
    return player->phase == NN_PLAYER_ACTIVE && player->banner_until && !player->controls_visible &&
           player->overlay == NN_PLAYER_OVERLAY_NONE;
}

bool nn_player_middle(const nn_player_t *player, uint64_t now, nn_player_timing_t times)
{
    const nn_model_player_state_t state = player->report.state;
    return nn_player_bars(player) && player->overlay == NN_PLAYER_OVERLAY_NONE &&
           player->report.kind == NN_MODEL_MEDIA_KIND_YT &&
           (state == NN_MODEL_PLAYER_STATE_PLAYING || state == NN_MODEL_PLAYER_STATE_PAUSED) &&
           player->notice != NN_MODEL_MEDIA_NOTICE_KIND_NEXT &&
           player->notice != NN_MODEL_MEDIA_NOTICE_KIND_STILL_WATCHING && !nn_player_spinner(player, now, times);
}

bool nn_player_crossfade(const nn_player_t *player, uint64_t now, nn_player_timing_t times)
{
    return player->has_frame && now < player->frame_at + times.fade;
}
