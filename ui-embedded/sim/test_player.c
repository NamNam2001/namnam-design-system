#include "nn_player_lvgl.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL F21:%d %s\n", __LINE__, #expr); exit(1); } } while (0)

static const nn_player_timing_t times = {3000, 400, 275, 150, 800};
static nn_player_t player;
static uint64_t now;

static nn_player_intent_t send(nn_player_event_kind_t kind, int direction, uint64_t position)
{
    return nn_player_reduce(&player, (nn_player_event_t){ .kind = kind, .direction = direction, .position_ms = position },
                            now, times);
}

static nn_player_intent_t report(nn_model_player_state_t state, const char *id)
{
    nn_model_player_report_t next = player.report;
    next.state = state;
    if (id) next.id = id;
    next.has_duration_ms = next.kind == NN_MODEL_MEDIA_KIND_YT;
    next.duration_ms = next.has_duration_ms ? 213000 : 0;
    return nn_player_reduce(&player, (nn_player_event_t){ .kind = NN_PLAYER_REPORT, .report = next }, now, times);
}

static void open_player(nn_model_media_kind_t kind, const char *id)
{
    const nn_player_event_t event = { .kind = NN_PLAYER_OPEN, .report = { .kind = kind, .id = id },
        .source_rect = { .x = 20, .y = 80, .width = 240, .height = 135 } };
    nn_player_intent_t intent = nn_player_reduce(&player, event, now, times);
    CHECK(intent.kind == NN_MEDIA_OPEN && intent.source_rect.y == 80 && intent.id == id);
}

int main(void)
{
    CHECK(send(NN_PLAYER_CLOSE, 0, 0).kind == NN_MEDIA_NONE);
    open_player(NN_MODEL_MEDIA_KIND_YT, "coffeeVN001");
    CHECK(!nn_player_spinner(&player, 399, times));
    CHECK(nn_player_spinner(&player, 400, times));
    CHECK(send(NN_PLAYER_PAUSE, 0, 0).kind == NN_MEDIA_NONE);
    report(NN_MODEL_PLAYER_STATE_PLAYING, "walkHanoi01");
    CHECK(player.report.state == NN_MODEL_PLAYER_STATE_OPENING);
    now = 650;
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    CHECK(nn_player_crossfade(&player, now, times));
    CHECK(!nn_player_crossfade(&player, now + times.fade, times));
    CHECK(send(NN_PLAYER_PAUSE, 0, 0).kind == NN_MEDIA_TOGGLE_PAUSE);
    CHECK(player.report.state == NN_MODEL_PLAYER_STATE_PLAYING);
    report(NN_MODEL_PLAYER_STATE_PAUSED, NULL);
    CHECK(send(NN_PLAYER_SEEK, 0, 250000).position_ms == 213000);
    CHECK(send(NN_PLAYER_SKIP, -1, 0).delta == -10000 && player.label == -10);
    CHECK(send(NN_PLAYER_SKIP, 1, 0).delta == 10000 && player.label == 10);
    CHECK(send(NN_PLAYER_SKIP, 0, 0).kind == NN_MEDIA_NONE);
    CHECK(send(NN_PLAYER_STEP, 1, 0).kind == NN_MEDIA_NONE);
    report(NN_MODEL_PLAYER_STATE_BUFFERING, NULL);
    CHECK(nn_player_spinner(&player, now, times));
    now += times.label;
    send(NN_PLAYER_TICK, 0, 0);
    CHECK(!player.label);
    send(NN_PLAYER_TOGGLE_CONTROLS, 0, 0);
    CHECK(!player.controls_visible);
    send(NN_PLAYER_TOGGLE_CONTROLS, 0, 0);
    now += times.controls;
    send(NN_PLAYER_TICK, 0, 0);
    CHECK(!player.controls_visible);
    CHECK(send(NN_PLAYER_RETRY, 0, 0).kind == NN_MEDIA_NONE);
    report(NN_MODEL_PLAYER_STATE_ERROR, NULL);
    CHECK(player.controls_visible);
    CHECK(send(NN_PLAYER_RETRY, 0, 0).kind == NN_MEDIA_RETRY);
    report(NN_MODEL_PLAYER_STATE_OPENING, NULL);
    CHECK(report(NN_MODEL_PLAYER_STATE_ENDED, NULL).kind == NN_MEDIA_CLOSE);
    CHECK(player.phase == NN_PLAYER_EXITING);
    now += times.zoom;
    send(NN_PLAYER_TICK, 0, 0);
    CHECK(player.phase == NN_PLAYER_CLOSED);
    open_player(NN_MODEL_MEDIA_KIND_TV, "vtv1");
    CHECK(send(NN_PLAYER_STEP, 1, 0).kind == NN_MEDIA_NONE);
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    CHECK(send(NN_PLAYER_SEEK, 0, 0).kind == NN_MEDIA_NONE);
    CHECK(send(NN_PLAYER_PAUSE, 0, 0).kind == NN_MEDIA_NONE);
    CHECK(send(NN_PLAYER_STEP, 1, 0).delta == 1);
    report(NN_MODEL_PLAYER_STATE_SWITCHING, "vtv2");
    CHECK(send(NN_PLAYER_STEP, -1, 0).delta == -1);
    report(NN_MODEL_PLAYER_STATE_PLAYING, "vtv1");
    CHECK(player.report.state == NN_MODEL_PLAYER_STATE_SWITCHING);
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    CHECK(send(NN_PLAYER_CLOSE, 0, 0).kind == NN_MEDIA_CLOSE);
    printf("ok   F21 player: delayed spinner, desired controls, END, retry and TV switch\n");
    return 0;
}
