#include "nn_player.h"

#include <string.h>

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
    touch(player, now, times);
}

static void exit_player(nn_player_t *player, bool source_hidden, uint64_t now,
                        nn_player_timing_t times, nn_player_intent_t *intent)
{
    player->phase = NN_PLAYER_EXITING;
    player->exit_at = now + (source_hidden ? times.fade : times.zoom);
    player->controls_visible = false;
    intent->kind = NN_MEDIA_CLOSE;
}

static void apply_report(nn_player_t *player, const nn_player_event_t *event,
                         uint64_t now, nn_player_timing_t times, nn_player_intent_t *intent)
{
    const nn_model_player_report_t *report = &event->report;
    if (!report->id || player->report.kind != report->kind ||
        (strcmp(player->report.id, report->id) &&
         (report->kind != NN_MODEL_MEDIA_KIND_TV || report->state != NN_MODEL_PLAYER_STATE_SWITCHING))) return;
    if (report->state == NN_MODEL_PLAYER_STATE_PLAYING && !player->has_frame) {
        player->has_frame = true;
        player->frame_at = now;
    }
    if (player->report.state != report->state &&
        (report->state == NN_MODEL_PLAYER_STATE_ERROR || report->state == NN_MODEL_PLAYER_STATE_PAUSED ||
         (report->state == NN_MODEL_PLAYER_STATE_PLAYING && player->controls_visible))) {
        touch(player, now, times);
    }
    player->report = *report;
    if (report->state == NN_MODEL_PLAYER_STATE_ENDED) {
        exit_player(player, event->source_hidden, now, times, intent);
    }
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
            if (player->controls_visible) player->controls_visible = false;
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
                player->label = event.direction * 10;
                player->label_until = now + times.label;
                intent.kind = NN_MEDIA_SEEK_REL;
                intent.delta = player->label * 1000;
            }
            break;
        case NN_PLAYER_STEP:
            if (!yt && directional && (report->state == NN_MODEL_PLAYER_STATE_PLAYING ||
                report->state == NN_MODEL_PLAYER_STATE_SWITCHING || report->state == NN_MODEL_PLAYER_STATE_BUFFERING)) {
                intent.kind = NN_MEDIA_CHANNEL_STEP;
                intent.delta = event.direction;
            }
            break;
        case NN_PLAYER_RETRY:
            if (report->state == NN_MODEL_PLAYER_STATE_ERROR) {
                open_player(player, now, times);
                intent.kind = NN_MEDIA_RETRY;
            }
            break;
        default: break;
        }
        if (intent.kind && player->phase == NN_PLAYER_ACTIVE) touch(player, now, times);
    }

    if (player->phase == NN_PLAYER_EXITING && now >= player->exit_at) *player = (nn_player_t){0};
    if (player->phase == NN_PLAYER_ACTIVE && player->report.state == NN_MODEL_PLAYER_STATE_PLAYING &&
        !player->report.buffering && now >= player->hide_at) player->controls_visible = false;
    if (player->label && now >= player->label_until) player->label = 0;
    return intent;
}

bool nn_player_spinner(const nn_player_t *player, uint64_t now, nn_player_timing_t times)
{
    /* Play has the centre while a paused video loads a new position. */
    if (player->controls_visible && player->report.kind == NN_MODEL_MEDIA_KIND_YT &&
        player->report.state == NN_MODEL_PLAYER_STATE_PAUSED) return false;
    return player->phase == NN_PLAYER_ACTIVE &&
           ((player->report.state == NN_MODEL_PLAYER_STATE_OPENING && now >= player->opened_at + times.spinner) ||
            player->report.state == NN_MODEL_PLAYER_STATE_BUFFERING || player->report.buffering);
}

bool nn_player_crossfade(const nn_player_t *player, uint64_t now, nn_player_timing_t times)
{
    return player->has_frame && now < player->frame_at + times.fade;
}
