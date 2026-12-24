#include "nn_media_app.h"
#include "nn_chat_app.h"
#include "nn_content_font.h"
#include "nn_dialog.h"
#include "nn_media_card.h"
#include "nn_channel_drawer.h"
#include "nn_channel_tile.h"
#include "nn_media_action.h"
#include "nn_empty_state.h"
#include "nn_slider.h"
#include "test_player.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL F21:%d %s\n", __LINE__, #expr); exit(1); } } while (0)

static nn_player_timing_t times;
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

static void test_model(void)
{
    CHECK(send(NN_PLAYER_CLOSE, 0, 0).kind == NN_MEDIA_NONE);
    open_player(NN_MODEL_MEDIA_KIND_YT, "coffeeVN001");
    CHECK(!nn_player_spinner(&player, times.spinner - 1, times));
    CHECK(nn_player_spinner(&player, times.spinner, times));
    CHECK(send(NN_PLAYER_PAUSE, 0, 0).kind == NN_MEDIA_NONE);
    report(NN_MODEL_PLAYER_STATE_PLAYING, "walkHanoi01");
    CHECK(player.report.state == NN_MODEL_PLAYER_STATE_OPENING);
    now = times.spinner + 1;
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    CHECK(nn_player_crossfade(&player, now, times));
    CHECK(!nn_player_crossfade(&player, now + times.fade, times));
    CHECK(send(NN_PLAYER_PAUSE, 0, 0).kind == NN_MEDIA_TOGGLE_PAUSE);
    CHECK(player.report.state == NN_MODEL_PLAYER_STATE_PLAYING);
    report(NN_MODEL_PLAYER_STATE_PAUSED, NULL);
    now += times.controls;
    send(NN_PLAYER_TICK, 0, 0);
    CHECK(player.controls_visible);
    CHECK(send(NN_PLAYER_SEEK, 0, 250000).position_ms == 213000);
    CHECK(send(NN_PLAYER_SKIP, -1, 0).delta == -10000 && player.label == -10);
    CHECK(send(NN_PLAYER_SKIP, 1, 0).delta == 10000 && player.label == 10);
    CHECK(send(NN_PLAYER_SKIP, 0, 0).kind == NN_MEDIA_NONE);
    CHECK(send(NN_PLAYER_STEP, 1, 0).kind == NN_MEDIA_VIDEO_STEP);
    /* Paused, but a new position still loads: Play stays in reach and takes the place of the spinner. */
    player.report.buffering = true;
    report(NN_MODEL_PLAYER_STATE_PAUSED, NULL);
    CHECK(player.controls_visible && !nn_player_spinner(&player, now, times));
    CHECK(send(NN_PLAYER_PAUSE, 0, 0).kind == NN_MEDIA_TOGGLE_PAUSE);
    send(NN_PLAYER_TOGGLE_CONTROLS, 0, 0);
    CHECK(nn_player_spinner(&player, now, times));
    send(NN_PLAYER_TOGGLE_CONTROLS, 0, 0);
    player.report.buffering = false;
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
    CHECK(player.controls_visible);
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    now += times.controls;
    send(NN_PLAYER_TICK, 0, 0);
    CHECK(!player.controls_visible);
    CHECK(send(NN_PLAYER_RETRY, 0, 0).kind == NN_MEDIA_NONE);
    report(NN_MODEL_PLAYER_STATE_ERROR, NULL);
    CHECK(player.controls_visible);
    now += times.controls;
    send(NN_PLAYER_TICK, 0, 0);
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
    CHECK(send(NN_PLAYER_SKIP, 1, 0).kind == NN_MEDIA_NONE && !player.label);
    now += times.label;
    send(NN_PLAYER_TICK, 0, 0);
    CHECK(!player.label && player.controls_visible);
    now += times.controls - times.label;
    send(NN_PLAYER_TICK, 0, 0);
    CHECK(!player.label && !player.controls_visible);
    CHECK(send(NN_PLAYER_STEP, 1, 0).delta == 1);
    report(NN_MODEL_PLAYER_STATE_SWITCHING, "vtv2");
    CHECK(send(NN_PLAYER_STEP, -1, 0).delta == -1);
    report(NN_MODEL_PLAYER_STATE_PLAYING, "vtv1");
    CHECK(player.report.state == NN_MODEL_PLAYER_STATE_SWITCHING);
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    CHECK(send(NN_PLAYER_CLOSE, 0, 0).kind == NN_MEDIA_CLOSE);
    now += times.zoom;
    send(NN_PLAYER_TICK, 0, 0);
    CHECK(player.phase == NN_PLAYER_CLOSED);
    open_player(NN_MODEL_MEDIA_KIND_YT, "short");
    nn_player_event_t wrong = { .kind = NN_PLAYER_REPORT,
        .report = { .kind = NN_MODEL_MEDIA_KIND_TV, .state = NN_MODEL_PLAYER_STATE_PLAYING, .id = "short" } };
    CHECK(nn_player_reduce(&player, wrong, now, times).kind == NN_MEDIA_NONE);
    CHECK(player.report.state == NN_MODEL_PLAYER_STATE_OPENING);
    nn_player_event_t no_duration = { .kind = NN_PLAYER_REPORT,
        .report = { .kind = NN_MODEL_MEDIA_KIND_YT, .state = NN_MODEL_PLAYER_STATE_PLAYING, .id = "short" } };
    nn_player_reduce(&player, no_duration, now, times);
    CHECK(send(NN_PLAYER_SEEK, 0, 1000).kind == NN_MEDIA_NONE);

    const nn_model_player_state_t states[] = { NN_MODEL_PLAYER_STATE_OPENING, NN_MODEL_PLAYER_STATE_BUFFERING,
        NN_MODEL_PLAYER_STATE_ERROR, NN_MODEL_PLAYER_STATE_SWITCHING };
    for (unsigned i = 0; i < sizeof(states) / sizeof(states[0]); i++) {
        player = (nn_player_t){0};
        open_player(NN_MODEL_MEDIA_KIND_TV, "vtv1");
        report(states[i], NULL);
        nn_player_event_t close_hidden = { .kind = NN_PLAYER_CLOSE, .source_hidden = true };
        CHECK(nn_player_reduce(&player, close_hidden, now, times).kind == NN_MEDIA_CLOSE);
        CHECK(player.phase == NN_PLAYER_EXITING && player.exit_at == now + times.fade);
        CHECK(send(NN_PLAYER_CLOSE, 0, 0).kind == NN_MEDIA_NONE);
        nn_player_event_t open_during_exit = { .kind = NN_PLAYER_OPEN,
            .report = { .kind = NN_MODEL_MEDIA_KIND_YT, .id = "short" } };
        CHECK(nn_player_reduce(&player, open_during_exit, now, times).kind == NN_MEDIA_NONE);
        now += times.fade - 1;
        send(NN_PLAYER_TICK, 0, 0);
        CHECK(player.phase == NN_PLAYER_EXITING);
        now++;
        send(NN_PLAYER_TICK, 0, 0);
        CHECK(player.phase == NN_PLAYER_CLOSED);
    }
    puts("ok   F21 player: statechart controls, report filtering, fade, retry and TV switching");
}

static nn_player_intent_t show(nn_player_overlay_t overlay)
{
    return nn_player_reduce(&player, (nn_player_event_t){ .kind = NN_PLAYER_SHOW, .overlay = overlay }, now, times);
}

static nn_player_intent_t request(nn_player_intent_kind_t kind, const char *id, int value)
{
    return nn_player_reduce(&player, (nn_player_event_t){ .kind = NN_PLAYER_REQUEST, .request = kind, .id = id,
        .value = value }, now, times);
}

static void pass(uint32_t ms)
{
    now += ms;
    send(NN_PLAYER_TICK, 0, 0);
}

static void test_tv_model(void)
{
    player = (nn_player_t){0};
    CHECK(show(NN_PLAYER_OVERLAY_MORE).kind == NN_MEDIA_NONE && !player.overlay);
    open_player(NN_MODEL_MEDIA_KIND_TV, "vtv1");
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    CHECK(nn_player_bars(&player) && !nn_player_banner(&player));

    /* The drawer takes the place of the bars and stays until it is closed. */
    show(NN_PLAYER_OVERLAY_CHANNELS);
    CHECK(player.overlay == NN_PLAYER_OVERLAY_CHANNELS && !nn_player_bars(&player));
    pass(times.controls * 3);
    CHECK(player.overlay == NN_PLAYER_OVERLAY_CHANNELS);
    nn_player_intent_t intent = request(NN_MEDIA_TUNE, "htv7", 0);
    CHECK(intent.kind == NN_MEDIA_TUNE && !strcmp(intent.id, "htv7"));
    CHECK(request(NN_MEDIA_TUNE, "vtv1", 0).kind == NN_MEDIA_NONE); /* On air already. */
    CHECK(request(NN_MEDIA_TUNE, "", 0).kind == NN_MEDIA_NONE && request(NN_MEDIA_TUNE, NULL, 0).kind == NN_MEDIA_NONE);
    report(NN_MODEL_PLAYER_STATE_SWITCHING, "htv7");
    CHECK(player.overlay == NN_PLAYER_OVERLAY_CHANNELS && !nn_player_banner(&player));
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    CHECK(player.overlay == NN_PLAYER_OVERLAY_CHANNELS);
    send(NN_PLAYER_TOGGLE_CONTROLS, 0, 0);
    CHECK(!player.overlay && !player.controls_visible && !nn_player_banner(&player));

    /* A swipe leaves the picture free and the banner names the channel for a moment. */
    pass(times.banner);
    CHECK(send(NN_PLAYER_SWIPE, 1, 0).delta == 1 && !player.controls_visible && !nn_player_banner(&player));
    report(NN_MODEL_PLAYER_STATE_SWITCHING, "htv9");
    CHECK(nn_player_banner(&player) && !nn_player_spinner(&player, now, times));
    CHECK(nn_player_spinner(&player, now + times.spinner, times));
    pass(times.banner * 2);
    CHECK(nn_player_banner(&player)); /* Still switching. */
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    pass(times.banner - 1);
    CHECK(nn_player_banner(&player));
    pass(1);
    CHECK(!nn_player_banner(&player));
    /* The step buttons keep the bars, which name the channel themselves. */
    CHECK(send(NN_PLAYER_STEP, 1, 0).kind == NN_MEDIA_CHANNEL_STEP && player.controls_visible);
    CHECK(!nn_player_banner(&player));

    /* One popover at a time. It holds the bars, and a tap on the picture closes only the popover. */
    CHECK(show(NN_PLAYER_OVERLAY_VOLUME).kind == NN_MEDIA_NONE && player.overlay == NN_PLAYER_OVERLAY_VOLUME);
    CHECK(request(NN_MEDIA_VOLUME, NULL, 40).value == 40 && request(NN_MEDIA_MUTE, NULL, 1).kind == NN_MEDIA_MUTE);
    CHECK(request(NN_MEDIA_VOLUME, NULL, -1).kind == NN_MEDIA_NONE);
    show(NN_PLAYER_OVERLAY_MORE);
    CHECK(player.overlay == NN_PLAYER_OVERLAY_MORE);
    pass(times.controls * 2);
    CHECK(player.controls_visible && nn_player_bars(&player));
    CHECK(request(NN_MEDIA_SLEEP, NULL, 30).value == 30 && request(NN_MEDIA_BRIGHTNESS, NULL, 70).value == 70);
    intent = show(NN_PLAYER_OVERLAY_SCHEDULE);
    CHECK(intent.kind == NN_MEDIA_SCHEDULE && !strcmp(intent.id, "htv9"));
    send(NN_PLAYER_TOGGLE_CONTROLS, 0, 0);
    CHECK(!player.overlay && player.controls_visible);
    show(NN_PLAYER_OVERLAY_MORE);
    show(NN_PLAYER_OVERLAY_MORE); /* The same button closes it. */
    CHECK(!player.overlay && player.controls_visible);
    show(NN_PLAYER_OVERLAY_VOLUME);
    CHECK(request(NN_MEDIA_LAST_CHANNEL, "vtv1", 0).kind == NN_MEDIA_LAST_CHANNEL && !player.overlay);
    intent = request(NN_MEDIA_FAVORITE, "htv9", 1);
    CHECK(intent.kind == NN_MEDIA_FAVORITE && intent.value == 1);
    CHECK(request(NN_MEDIA_SEEK, NULL, 1).kind == NN_MEDIA_NONE); /* Has its own event. */

    /* Another channel by voice or a button closes the schedule, which names the old one. A level may stay in use. */
    show(NN_PLAYER_OVERLAY_SCHEDULE);
    pass(times.controls * 2);
    report(NN_MODEL_PLAYER_STATE_SWITCHING, "vtv3");
    CHECK(!player.overlay && player.controls_visible);
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    pass(times.controls - 1);
    CHECK(player.controls_visible); /* The bars start their time again. */
    show(NN_PLAYER_OVERLAY_VOLUME);
    report(NN_MODEL_PLAYER_STATE_SWITCHING, "htv9");
    CHECK(player.overlay == NN_PLAYER_OVERLAY_VOLUME);
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);

    /* A channel that fails must not trap the viewer. */
    report(NN_MODEL_PLAYER_STATE_ERROR, NULL);
    CHECK(send(NN_PLAYER_STEP, 1, 0).kind == NN_MEDIA_CHANNEL_STEP);
    CHECK(request(NN_MEDIA_TUNE, "vtv1", 0).kind == NN_MEDIA_TUNE);
    show(NN_PLAYER_OVERLAY_CHANNELS);
    send(NN_PLAYER_CLOSE, 0, 0);
    CHECK(player.phase == NN_PLAYER_EXITING && !player.overlay);
    pass(times.zoom);

    /* A video has a volume but no channels. */
    open_player(NN_MODEL_MEDIA_KIND_YT, "short");
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    show(NN_PLAYER_OVERLAY_CHANNELS);
    CHECK(!player.overlay && show(NN_PLAYER_OVERLAY_SCHEDULE).kind == NN_MEDIA_NONE && !player.overlay);
    CHECK(request(NN_MEDIA_TUNE, "vtv1", 0).kind == NN_MEDIA_NONE);
    show(NN_PLAYER_OVERLAY_VOLUME);
    CHECK(player.overlay == NN_PLAYER_OVERLAY_VOLUME);
    player = (nn_player_t){0};
    puts("ok   F21 TV player: drawer, popovers, banner, tune, last channel, favourite, volume, sleep timer and schedule");
}

static void notice(nn_model_media_notice_kind_t kind)
{
    nn_player_reduce(&player, (nn_player_event_t){ .kind = NN_PLAYER_NOTICE, .notice = kind }, now, times);
}

static void test_video_model(void)
{
    player = (nn_player_t){0};
    notice(NN_MODEL_MEDIA_NOTICE_KIND_RESUMED);
    CHECK(!player.notice);
    open_player(NN_MODEL_MEDIA_KIND_YT, "a");
    CHECK(send(NN_PLAYER_STEP, 1, 0).kind == NN_MEDIA_VIDEO_STEP); /* A video that does not load must not trap the viewer. */
    CHECK(!nn_player_middle(&player, now, times));
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    CHECK(nn_player_middle(&player, now, times));

    /* Taps in a row add up on the label. Each one asks for its own ten seconds. */
    CHECK(send(NN_PLAYER_SKIP, 1, 0).delta == 10000 && player.label == 10);
    CHECK(send(NN_PLAYER_SKIP, 1, 0).delta == 10000 && player.label == 20);
    CHECK(send(NN_PLAYER_SKIP, -1, 0).delta == -10000 && player.label == -10);
    pass(times.label);
    CHECK(send(NN_PLAYER_SKIP, -1, 0).delta == -10000 && player.label == -10);

    nn_player_intent_t intent = send(NN_PLAYER_STEP, -1, 0);
    CHECK(intent.kind == NN_MEDIA_VIDEO_STEP && intent.delta == -1 && send(NN_PLAYER_SWIPE, 1, 0).kind == NN_MEDIA_NONE);
    CHECK(request(NN_MEDIA_AUTOPLAY, NULL, 1).value == 1 && request(NN_MEDIA_AUTOPLAY, NULL, -1).kind == NN_MEDIA_NONE);

    /* The drawer asks for its list, and a choice frees the picture. */
    intent = show(NN_PLAYER_OVERLAY_NEXT);
    CHECK(intent.kind == NN_MEDIA_NEXT_LIST && !strcmp(intent.id, "a") && !nn_player_bars(&player));
    CHECK(!nn_player_middle(&player, now, times));
    CHECK(request(NN_MEDIA_PLAY, "a", 0).kind == NN_MEDIA_NONE && request(NN_MEDIA_PLAY, NULL, 0).kind == NN_MEDIA_NONE);
    CHECK(player.overlay == NN_PLAYER_OVERLAY_NEXT);
    CHECK(request(NN_MEDIA_PLAY, "b", 0).kind == NN_MEDIA_PLAY && !player.overlay && nn_player_bars(&player));
    notice(NN_MODEL_MEDIA_NOTICE_KIND_RESUMED);
    CHECK(nn_player_middle(&player, now, times));
    report(NN_MODEL_PLAYER_STATE_SWITCHING, "b");
    CHECK(!strcmp(player.report.id, "b") && !player.notice && !nn_player_banner(&player));
    CHECK(!nn_player_spinner(&player, now, times) && nn_player_spinner(&player, now + times.spinner, times));
    report(NN_MODEL_PLAYER_STATE_PLAYING, "a"); /* Late. */
    CHECK(player.report.state == NN_MODEL_PLAYER_STATE_SWITCHING);
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    show(NN_PLAYER_OVERLAY_NEXT);
    intent = report(NN_MODEL_PLAYER_STATE_SWITCHING, "c"); /* By autoplay, under the open drawer. */
    CHECK(intent.kind == NN_MEDIA_NEXT_LIST && !strcmp(intent.id, "c") && player.overlay == NN_PLAYER_OVERLAY_NEXT);
    show(NN_PLAYER_OVERLAY_NEXT);
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);

    /* A question takes the place of the middle. Its button sends one answer. */
    CHECK(request(NN_MEDIA_CANCEL_NEXT, NULL, 0).kind == NN_MEDIA_NONE);
    notice(NN_MODEL_MEDIA_NOTICE_KIND_NEXT);
    send(NN_PLAYER_INTERACT, 0, 0);
    CHECK(!nn_player_middle(&player, now, times) && request(NN_MEDIA_STILL_WATCHING, NULL, 0).kind == NN_MEDIA_NONE);
    CHECK(request(NN_MEDIA_CANCEL_NEXT, NULL, 0).kind == NN_MEDIA_CANCEL_NEXT && !player.notice);
    CHECK(request(NN_MEDIA_CANCEL_NEXT, NULL, 0).kind == NN_MEDIA_NONE);
    notice(NN_MODEL_MEDIA_NOTICE_KIND_STILL_WATCHING);
    CHECK(request(NN_MEDIA_STILL_WATCHING, NULL, 0).kind == NN_MEDIA_STILL_WATCHING && !player.notice);
    notice(NN_MODEL_MEDIA_NOTICE_KIND_NEXT);
    send(NN_PLAYER_CLOSE, 0, 0);
    CHECK(!player.notice);
    pass(times.zoom);

    open_player(NN_MODEL_MEDIA_KIND_TV, "vtv1");
    report(NN_MODEL_PLAYER_STATE_PLAYING, NULL);
    notice(NN_MODEL_MEDIA_NOTICE_KIND_NEXT);
    CHECK(!player.notice && show(NN_PLAYER_OVERLAY_NEXT).kind == NN_MEDIA_NONE && !player.overlay);
    CHECK(request(NN_MEDIA_PLAY, "b", 0).kind == NN_MEDIA_NONE && request(NN_MEDIA_AUTOPLAY, NULL, 1).kind == NN_MEDIA_NONE);
    player = (nn_player_t){0};
    puts("ok   F21 video player: steps, skips, next list, choice, autoplay, notices and late reports");
}

static void test_guide(void)
{
    const nn_model_channel_t channels[] = {
        { .id = "a", .group = "VTV", .has_now = true, .now = "News", .has_now_start_s = true, .now_start_s = 1000,
          .has_now_end_s = true, .now_end_s = 1600 },
        { .id = "b", .group = "Phim" }, { .id = "c", .group = "VTV" }, { .id = "d", .group = "" },
    };
    const nn_model_channel_catalog_t catalog = { channels, 4 };
    const char *const favorites[] = { "c", "gone" };
    const nn_model_tv_state_t state = { .favorites = favorites, .favorites_count = 2 };
    const nn_tv_groups_t groups = nn_tv_groups(&catalog);
    CHECK(groups.count == 2 && !strcmp(groups.names[0], "VTV") && !strcmp(groups.names[1], "Phim"));
    CHECK(!strcmp(nn_tv_group_label("Phim", false), "Movies") && !strcmp(nn_tv_group_label("Phim", true), "Phim"));
    unsigned shown[4] = {0};
    for (size_t filter = 0; filter < 4; filter++) for (size_t i = 0; i < 4; i++)
        shown[filter] += nn_tv_matches(channels + i, filter, &groups, &state);
    CHECK(shown[0] == 4 && shown[1] == 1 && shown[2] == 2 && shown[3] == 1);
    nn_model_media_device_t device = { .has_now_s = true, .now_s = 1150, .utc_offset_minutes = 420 };
    CHECK(nn_tv_progress(channels, &device) == 25 && nn_tv_minutes_left(channels, &device) == 8);
    CHECK(nn_tv_progress(channels + 1, &device) == -1 && nn_tv_minutes_left(channels + 1, &device) == -1);
    device.now_s = 1600; /* Over, and the next report is not here yet. */
    CHECK(nn_tv_minutes_left(channels, &device) <= 0);
    device.has_now_s = false;
    CHECK(nn_tv_progress(channels, &device) == -1);
    int hour, minute;
    nn_tv_clock(18 * 3600 + 5 * 60, &device, &hour, &minute);
    CHECK(hour == 1 && minute == 5); /* The next day in UTC+7. */
    puts("ok   F21 TV guide: groups, filters, favourites, progress, minutes left and local time");
}

static uint32_t tick_ms;

static uint32_t tick(void) { return tick_ms; }

static uint16_t *copied_frame;
static unsigned flushes;
void test_frame(uint16_t *frame) { copied_frame = frame; }
unsigned test_flushes(void) { return flushes; }

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    const size_t row = (size_t)lv_area_get_width(area) * 2;
    flushes++;
    for (int32_t y = area->y1; copied_frame && y <= area->y2; y++, pixels += row)
        memcpy(copied_frame + y * TEST_WIDTH + area->x1, pixels, row);
    lv_display_flush_ready(display);
}

static void advance(uint32_t ms)
{
    while (ms) {
        uint32_t step = ms < 10 ? ms : 10;
        tick_ms += step;
        ms -= step;
        lv_timer_handler();
    }
}

void test_advance(uint32_t ms) { advance(ms); }

static void count_delete(lv_event_t *event)
{
    unsigned *deleted = lv_event_get_user_data(event);
    ++*deleted;
}

static void capture_query(void *ctx, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query)
{
    LV_UNUSED(app);
    LV_UNUSED(kind);
    lv_snprintf(ctx, 32, "%s", query);
}

static void test_lvgl(void)
{
    lv_init();
    lv_tick_set_cb(tick);
    lv_display_t *display = lv_display_create(800, 480);
    static uint32_t buffer[800 * 40 / 2];
    lv_display_set_buffers(display, buffer, NULL, sizeof(buffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);
    nn_ui_init(&nn_tokens_dark_4in3);
    char query[32];
    const nn_media_config_t config = { .still_frame = true, .ctx = query, .load = capture_query };
    nn_media_app_t *app = nn_media_app_create(lv_screen_active(), &config);
    CHECK(app);
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    lv_obj_t *root = nn_player_lvgl_root(ui);
    lv_obj_t *results = nn_media_app_results(app);
    lv_obj_t *catalog = lv_obj_get_parent(results);
    lv_obj_t *header = lv_obj_get_child(catalog, 0);
    lv_obj_t *clear = lv_obj_get_child(header, 3);
    lv_obj_t *field = lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(header, 2), 0), 0);
    lv_obj_t *keyboard = lv_obj_get_child(catalog, -1);
    CHECK(lv_obj_has_flag(clear, LV_OBJ_FLAG_HIDDEN));
    lv_obj_send_event(field, LV_EVENT_CLICKED, NULL);
    lv_textarea_set_text(field, "coffee");
    CHECK(!lv_obj_has_flag(clear, LV_OBJ_FLAG_HIDDEN));
    const char *const *map = lv_buttonmatrix_get_map(keyboard);
    uint32_t enter = 0;
    for (; *map[0] && strcmp(map[0], "Enter"); map++)
        if (strcmp(map[0], "\n")) enter++;
    CHECK(*map[0]);
    lv_buttonmatrix_set_selected_button(keyboard, enter);
    lv_obj_send_event(keyboard, LV_EVENT_VALUE_CHANGED, NULL);
    CHECK(!strcmp(query, "coffee") && lv_obj_has_flag(keyboard, LV_OBJ_FLAG_HIDDEN));
    lv_obj_send_event(clear, LV_EVENT_CLICKED, NULL);
    CHECK(!*query && lv_obj_has_flag(clear, LV_OBJ_FLAG_HIDDEN));

    nn_model_video_item_t videos[12];
    for (size_t i = 0; i < sizeof(videos) / sizeof(videos[0]); i++)
        videos[i] = (nn_model_video_item_t){ .id = "coffee", .title = "Coffee in Hanoi" };
    const nn_model_video_feed_t feed = { .items = videos, .items_count = sizeof(videos) / sizeof(videos[0]) };
    nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_YT, NN_MEDIA_CATALOG_READY, &feed, NULL);
    lv_obj_update_layout(results);
    lv_area_t clip, second_row;
    lv_obj_get_content_coords(results, &clip);
    lv_obj_get_coords(lv_obj_get_child(results, 3), &second_row);
    CHECK(clip.y2 - second_row.y1 + 1 >= lv_area_get_height(&second_row) / 2);
    lv_obj_t *card = lv_obj_get_child(results, 0);
    lv_obj_send_event(card, LV_EVENT_CLICKED, NULL);
    CHECK(lv_obj_has_flag(catalog, LV_OBJ_FLAG_HIDDEN));
    CHECK(lv_obj_get_child_count(root) == 3); /* Frame, zoom and controls. */
    char id[] = "coffee";
    nn_model_player_report_t report = { .kind = NN_MODEL_MEDIA_KIND_YT, .id = id,
        .state = NN_MODEL_PLAYER_STATE_PLAYING, .has_duration_ms = true, .duration_ms = 180000 };
    nn_media_app_report(app, &report);
    id[0] = 'x';
    CHECK(!strcmp(nn_player_lvgl_model(ui)->report.id, "coffee"));
    id[0] = 'c';
    nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_YT, NN_MEDIA_CATALOG_EMPTY, NULL, NULL);
    CHECK(lv_obj_get_child_count(results) == 12 && lv_obj_get_child(results, 0) == card);
    advance(times.fade + 20);

    lv_obj_t *controls = lv_obj_get_child(root, -1);
    CHECK(lv_obj_get_child_count(root) == 2);
    CHECK(lv_obj_get_child_count(controls) == 3); /* Top, bottom and middle. */
    lv_obj_t *parts[3];
    unsigned deleted = 0;
    for (unsigned i = 0; i < 3; i++) {
        parts[i] = lv_obj_get_child(controls, (int32_t)i);
        lv_obj_add_event_cb(parts[i], count_delete, LV_EVENT_DELETE, &deleted);
    }
    lv_obj_update_layout(root);
    CHECK(lv_obj_get_height(parts[0]) <= nn_tokens_dark_4in3.media_action_height);
    CHECK(lv_obj_get_height(parts[1]) <= nn_tokens_dark_4in3.media_action_height + nn_tokens_dark_4in3.control_height_sm +
          2 * nn_tokens_dark_4in3.space_xs);
    const uint32_t report_interval = 250; /* Four reports per second. */
    for (uint32_t elapsed = report_interval; elapsed + times.fade + 20 < times.controls; elapsed += report_interval) {
        advance(report_interval);
        report.position_ms = elapsed;
        nn_media_app_report(app, &report);
        CHECK(!deleted && lv_obj_get_child_count(controls) == 3);
        for (unsigned i = 0; i < 3; i++) CHECK(lv_obj_get_child(controls, (int32_t)i) == parts[i]);
    }

    nn_player_lvgl_action(ui, NN_PLAYER_CLOSE, 0);
    CHECK(!lv_obj_has_flag(catalog, LV_OBJ_FLAG_HIDDEN));
    CHECK(lv_obj_get_child_count(root) == 3);
    CHECK(lv_obj_has_flag(lv_obj_get_child(root, 0), LV_OBJ_FLAG_HIDDEN));
    advance(times.zoom + 60);
    CHECK(nn_player_lvgl_model(ui)->phase == NN_PLAYER_CLOSED);

    lv_obj_send_event(card, LV_EVENT_CLICKED, NULL);
    nn_media_app_report(app, &report);
    advance(times.fade + 20);
    /* Scroll the retained results while they are hidden, as a viewport change can. */
    lv_obj_scroll_to_y(results, 300, LV_ANIM_OFF);
    lv_area_t source;
    lv_obj_get_coords(nn_media_card_image(card), &source);
    CHECK(source.y2 < clip.y1);
    const uint32_t close_at = tick_ms;
    nn_player_lvgl_action(ui, NN_PLAYER_CLOSE, 0);
    CHECK(!lv_obj_has_flag(catalog, LV_OBJ_FLAG_HIDDEN));
    CHECK(lv_obj_get_child_count(root) == 2);
    CHECK(!lv_obj_has_flag(lv_obj_get_child(root, 0), LV_OBJ_FLAG_HIDDEN));
    CHECK(nn_player_lvgl_model(ui)->exit_at == (uint64_t)close_at + times.fade);
    advance(times.fade + 60);
    CHECK(nn_player_lvgl_model(ui)->phase == NN_PLAYER_CLOSED);
    nn_media_app_destroy(app);
    puts("ok   F21 LVGL: header Enter and clear, compact geometry, 4 Hz control identity, reverse zoom and scrolled-source fade");
}

/* Firmware setup: the opening uses the panel, playback a transparent plane that the host blends over the video. */

enum { WIDTH = 800, HEIGHT = 480, BLOCKS = 8 };
static uint32_t plane_pixels[WIDTH * HEIGHT];
static unsigned plane_flushes, left_calls, sent_opens, sent_closes;

static void flush_plane(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    LV_UNUSED(area);
    LV_UNUSED(pixels);
    plane_flushes += lv_display_flush_is_last(display); /* One per redraw. */
    lv_display_flush_ready(display);
}

static const lv_image_dsc_t *no_image_yet;
static const lv_image_dsc_t *find_image(void *ctx, nn_model_image_handle_t handle)
{
    LV_UNUSED(ctx);
    return !strcmp(handle, "logo-1") ? no_image_yet : NULL;
}

static void count_left(void *ctx, nn_media_app_t *app)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    left_calls++;
}

static void count_intent(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    sent_opens += intent->kind == NN_MEDIA_OPEN;
    sent_closes += intent->kind == NN_MEDIA_CLOSE;
}

static bool inside(const lv_area_t *areas, size_t count, int32_t x, int32_t y)
{
    for (size_t i = 0; i < count; i++)
        if (x >= areas[i].x1 && x <= areas[i].x2 && y >= areas[i].y1 && y <= areas[i].y2) return true;
    return false;
}

/* The host blends only the reported blocks, so nothing may be painted outside them. */
static size_t check_blocks(nn_player_lvgl_t *ui)
{
    lv_area_t areas[BLOCKS];
    const size_t count = nn_player_lvgl_blocks(ui, areas, BLOCKS);
    size_t painted = 0;
    for (size_t i = 0; i < count; i++) CHECK(areas[i].x1 >= 0 && areas[i].x1 <= areas[i].x2 && areas[i].x2 < WIDTH &&
        areas[i].y1 >= 0 && areas[i].y1 <= areas[i].y2 && areas[i].y2 < HEIGHT);
    for (int32_t y = 0; y < HEIGHT; y++) for (int32_t x = 0; x < WIDTH; x++) {
        if (!(plane_pixels[y * WIDTH + x] >> 24)) continue;
        painted++;
        CHECK(inside(areas, count, x, y));
    }
    lv_area_t one;
    CHECK(nn_player_lvgl_blocks(ui, &one, 1) == (count ? 1 : 0));
    for (size_t i = 0; i < count; i++) CHECK(one.x1 <= areas[i].x1 && one.y2 >= areas[i].y2);
    return painted;
}

/* Tears an app down while video plays, by its own call or with its parent. */
static void test_teardown(lv_obj_t *plane, bool with_parent)
{
    lv_obj_t *parent = lv_obj_create(lv_layer_top());
    const nn_media_config_t config = { .reduced_motion = true };
    nn_media_app_t *app = nn_media_app_create(parent, &config);
    CHECK(nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_TV, "ch-1", NULL));
    nn_player_lvgl_set_plane(nn_media_app_player(app), plane);
    CHECK(lv_obj_get_child_count(plane) == 1);
    if (!with_parent) {
        nn_media_app_destroy(app);
        CHECK(lv_obj_get_child_count(parent) == 0);
    }
    lv_obj_delete(parent);
    CHECK(lv_obj_get_child_count(plane) == 0);
    advance(100); /* A leaked timer would use the freed app. */
}

/* Hidden controls redraw nothing. Waiting costs a few redraws per second and leaves nothing behind. */
static void check_hidden(nn_media_app_t *app, nn_player_lvgl_t *ui, nn_model_player_report_t *report)
{
    enum { SECONDS = 4, REDRAWS_PER_SECOND = 5 };
    CHECK(!nn_player_lvgl_model(ui)->controls_visible);
    unsigned before = plane_flushes;
    for (int i = 0; i < 4 * SECONDS; i++) {
        report->position_ms += 250;
        nn_media_app_report(app, report);
        advance(250);
    }
    CHECK(plane_flushes == before);

    report->state = NN_MODEL_PLAYER_STATE_BUFFERING;
    nn_media_app_report(app, report);
    advance(300);
    CHECK(check_blocks(ui) > 0);
    before = plane_flushes;
    advance(SECONDS * 1000);
    CHECK(plane_flushes > before && plane_flushes - before <= SECONDS * REDRAWS_PER_SECOND + 1);

    report->state = NN_MODEL_PLAYER_STATE_PLAYING;
    nn_media_app_report(app, report);
    advance(100);
    CHECK(check_blocks(ui) == 0);
    before = plane_flushes;
    advance(SECONDS * 1000);
    CHECK(plane_flushes == before);
    nn_player_lvgl_action(ui, NN_PLAYER_TOGGLE_CONTROLS, 0);
    advance(100);
    CHECK(check_blocks(ui) > 0);
    advance(times.controls + 100);
    CHECK(check_blocks(ui) == 0);
}

static void test_plane(void)
{
    lv_display_t *main_display = lv_display_get_default();
    lv_display_t *display = lv_display_create(WIDTH, HEIGHT);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
    lv_display_set_buffers(display, plane_pixels, NULL, sizeof(plane_pixels), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(display, flush_plane);
    lv_obj_t *plane = lv_display_get_screen_active(display);
    lv_obj_remove_style_all(plane);
    lv_obj_remove_flag(plane, LV_OBJ_FLAG_SCROLLABLE);
    lv_display_set_default(main_display);

    const nn_media_config_t config = { .reduced_motion = true, .image = find_image, .send = count_intent,
        .left = count_left };
    nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
    CHECK(app && !nn_media_app_info(app).visible);
    CHECK(!nn_media_app_open(app, 0) && !nn_media_app_search(app, "x"));
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    CHECK(!nn_media_app_open(app, 0) && !nn_media_app_search(app, "x"));

    nn_model_channel_t channels[16];
    char ids[16][8];
    for (int i = 0; i < 16; i++) {
        lv_snprintf(ids[i], sizeof(ids[i]), "ch-%d", i);
        channels[i] = (nn_model_channel_t){ .id = ids[i], .name = "Channel", .number = (uint64_t)i + 1,
            .logo = i == 1 ? "logo-1" : "logo-x" };
    }
    const nn_model_channel_catalog_t catalog = { channels, 16 };
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &catalog));
    lv_obj_t *results = nn_media_app_results(app);
    lv_obj_t *tile = lv_obj_get_child(results, 1);
    CHECK(lv_obj_check_type(lv_obj_get_child(nn_channel_tile_image(tile), 0), &lv_label_class));

    /* An image that arrives later replaces the glyph in place and is not scaled. */
    int32_t width, height;
    CHECK(nn_media_app_image_size(app, &width, &height));
    static uint16_t pixels[256 * 160];
    const lv_image_dsc_t logo = { .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
        .w = (uint32_t)width, .h = (uint32_t)height, .stride = (uint32_t)width * 2 },
        .data_size = (uint32_t)(width * height * 2), .data = (const uint8_t *)pixels };
    no_image_yet = &logo;
    nn_media_app_image_ready(app, "logo-1");
    CHECK(lv_obj_get_child(results, 1) == tile);
    lv_obj_t *photo = lv_obj_get_child(nn_channel_tile_image(tile), 0);
    CHECK(lv_obj_check_type(photo, &lv_image_class));
    lv_obj_update_layout(photo);
    CHECK(lv_obj_get_width(photo) == width && lv_obj_get_height(photo) == height);

    lv_obj_update_layout(results);
    CHECK(nn_media_app_info(app).first_visible == 0);
    lv_obj_scroll_to_y(results, 120, LV_ANIM_OFF);
    CHECK(nn_media_app_info(app).scroll_y == 120 && nn_media_app_info(app).count == 16);
    CHECK(nn_media_app_info(app).first_visible == 3);
    CHECK(!nn_media_app_open(app, 16) && nn_media_app_open(app, 5) && sent_opens == 1);
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    lv_obj_t *root = nn_player_lvgl_root(ui);
    lv_obj_t *backdrop = lv_obj_get_child(root, 0);
    CHECK(!lv_obj_has_flag(backdrop, LV_OBJ_FLAG_HIDDEN)); /* The chatbot must not shine through. */
    lv_obj_update_layout(root);
    CHECK(lv_obj_get_child_count(root) == 3 && lv_obj_get_width(lv_obj_get_child(root, 1)) == WIDTH);
    advance(times.spinner + 200);
    CHECK(nn_player_spinner(nn_player_lvgl_model(ui), 1u << 30, times));

    nn_model_player_report_t report = { .kind = NN_MODEL_MEDIA_KIND_TV, .id = "ch-5",
        .state = NN_MODEL_PLAYER_STATE_PLAYING };
    nn_player_lvgl_set_plane(ui, plane);
    CHECK(lv_obj_get_display(root) == display && lv_obj_has_flag(backdrop, LV_OBJ_FLAG_HIDDEN));
    nn_media_app_report(app, &report);
    CHECK(lv_obj_get_child_count(root) == 2); /* No fade: the picture is already on the panel. */
    advance(200);
    CHECK(plane_flushes && check_blocks(ui) > 0);
    CHECK(!(plane_pixels[HEIGHT / 2 * WIDTH + WIDTH / 3] >> 24));

    /* A steady picture costs nothing: neither ticks nor unchanged reports may redraw the plane. */
    nn_player_lvgl_action(ui, NN_PLAYER_INTERACT, 0);
    advance(200);
    const unsigned steady = plane_flushes;
    for (int i = 0; i < 8; i++) { nn_media_app_report(app, &report); advance(100); }
    CHECK(plane_flushes == steady);
    advance(times.controls);
    CHECK(plane_flushes > steady && check_blocks(ui) == 0);
    check_hidden(app, ui, &report);
    report.state = NN_MODEL_PLAYER_STATE_ERROR;
    nn_media_app_report(app, &report);
    advance(100);
    CHECK(check_blocks(ui) > 0);
    nn_player_lvgl_set_plane(ui, NULL);
    CHECK(lv_obj_get_display(root) == main_display && !lv_obj_has_flag(backdrop, LV_OBJ_FLAG_HIDDEN));

    /* Closing cuts back to the same tiles at the same place. */
    nn_player_lvgl_action(ui, NN_PLAYER_CLOSE, 0);
    CHECK(sent_closes == 1 && lv_obj_has_flag(backdrop, LV_OBJ_FLAG_HIDDEN));
    CHECK(!nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_EMPTY, NULL, NULL));
    advance(times.fade + 60);
    CHECK(nn_player_lvgl_model(ui)->phase == NN_PLAYER_CLOSED);
    CHECK(lv_obj_get_child(results, 1) == tile && lv_obj_get_scroll_y(results) == 120);
    CHECK(lv_obj_has_state(lv_obj_get_child(results, 5), LV_STATE_CHECKED)); /* Last watched. */
    CHECK(!lv_obj_has_state(tile, LV_STATE_CHECKED));

    /* YouTube repaints once a second while the controls show the time. */
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    CHECK(nn_media_app_search(app, u8"c\u00e0 ph\u00ea") && !strcmp(nn_media_app_info(app).query, u8"c\u00e0 ph\u00ea"));
    CHECK(nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_YT, "adoptedYT01", u8"C\u00e0 ph\u00ea H\u00e0 N\u1ed9i"));
    CHECK(!nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_YT, "other", NULL) && sent_opens == 1);
    nn_player_lvgl_set_plane(ui, plane);
    report = (nn_model_player_report_t){ .kind = NN_MODEL_MEDIA_KIND_YT, .id = "adoptedYT01",
        .state = NN_MODEL_PLAYER_STATE_PAUSED, .has_duration_ms = true, .duration_ms = 60000 };
    nn_media_app_report(app, &report);
    advance(300);
    CHECK(check_blocks(ui) > 0);
    const unsigned second = plane_flushes;
    report.position_ms = 900;
    nn_media_app_report(app, &report);
    advance(300);
    CHECK(plane_flushes == second);
    report.position_ms = 1100;
    nn_media_app_report(app, &report);
    advance(300);
    CHECK(plane_flushes > second);
    report.state = NN_MODEL_PLAYER_STATE_PLAYING;
    nn_media_app_report(app, &report);
    advance(times.controls + 100);
    check_hidden(app, ui, &report);

    /* Leaving ends the session at once and drops every reference. */
    nn_player_lvgl_set_plane(ui, NULL);
    nn_media_app_hide(app);
    CHECK(sent_closes == 2 && left_calls == 1 && !nn_media_app_info(app).visible);
    CHECK(nn_player_lvgl_model(ui)->phase == NN_PLAYER_CLOSED && !nn_media_app_results(app));
    nn_media_app_hide(app);
    CHECK(left_calls == 1);
    advance(50);

    /* A session from the console over another screen returns there. */
    CHECK(nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_TV, "ch-1", NULL) && nn_media_app_info(app).visible);
    /* Its list is welcome: the drawer needs it. Videos are not. */
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &catalog));
    CHECK(!nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_YT, NN_MEDIA_CATALOG_EMPTY, NULL, NULL));
    CHECK(!nn_media_app_results(app));
    report = (nn_model_player_report_t){ .kind = NN_MODEL_MEDIA_KIND_TV, .id = "ch-1",
        .state = NN_MODEL_PLAYER_STATE_ENDED };
    nn_media_app_report(app, &report);
    advance(times.fade + 60);
    CHECK(left_calls == 2 && !nn_media_app_info(app).visible);

    /* Opening a catalog replaces such a session without leaving in between. */
    CHECK(nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_TV, "ch-1", NULL));
    const unsigned closes = sent_closes;
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    CHECK(sent_closes == closes + 1 && left_calls == 2 && nn_media_app_info(app).visible);
    CHECK(!lv_obj_has_flag(lv_obj_get_child(nn_media_app_root(app), 0), LV_OBJ_FLAG_HIDDEN));

    /* A title over 480 bytes ends at a character boundary. Its letters take three bytes and start at 0, 1 or 2. */
    enum { LETTERS = 170, KEPT_BYTES = 480 };
    for (size_t shift = 0; shift < 3; shift++) {
        char title[3 * LETTERS + 3];
        memset(title, 'x', shift);
        for (size_t i = 0; i < LETTERS; i++) memcpy(title + shift + 3 * i, u8"\u1ebf", 3);
        title[shift + 3 * LETTERS] = 0;
        CHECK(nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_YT, "adoptedYT02", title));
        lv_obj_t *top = lv_obj_get_child(lv_obj_get_child(nn_player_lvgl_root(ui), -1), 0);
        const char *shown = lv_label_get_text(lv_obj_get_child(lv_obj_get_child(top, 1), 0));
        CHECK(strlen(shown) == shift + (KEPT_BYTES - shift) / 3 * 3);
        CHECK(!memcmp(shown, title, strlen(shown)));
        nn_player_lvgl_abort(ui);
    }
    nn_media_app_destroy(app);
    test_teardown(plane, false);
    test_teardown(plane, true);
    lv_display_delete(display);
    puts("ok   F21 video plane: painted blocks, no idle redraws, late images, retained scroll, adopt, abort and cut transitions");
}

/* The media app covers the chatbot, so it must leave when the chatbot has something to show. */
static nn_hal_wall_time_t no_clock(void *context)
{
    LV_UNUSED(context);
    return (nn_hal_wall_time_t){0};
}

static void test_assistant(void)
{
    left_calls = 0;
    const nn_hal_t hal = { .wall_clock = no_clock };
    const nn_media_config_t media = { .left = count_left };
    const nn_chat_config_t config = { .media = &media, .request_ms = 1000 };
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    nn_chat_app_t *chat = nn_chat_app_create(screen, &hal, &config);
    nn_media_app_t *app = nn_chat_app_media(chat);
    CHECK(app);
    nn_chat_event_t event = { .kind = NN_CHAT_NETWORK,
        .data.network = { .wifi = NN_CHAT_CONNECTED, .online = true, .ssid = "Lab", .saved = "Lab" } };
    nn_chat_app_event(chat, &event, 0);
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_APPS }, 0);
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    event.data.network.bars = 2;
    nn_chat_app_event(chat, &event, 10); /* A periodic report must not disturb the video. */
    nn_chat_app_poll(chat, 10);
    CHECK(nn_media_app_info(app).visible);
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_PHASE,
        .data.phase = { 1, 1, NN_CHAT_LISTENING } }, 20);
    nn_chat_app_poll(chat, 20);
    CHECK(!nn_media_app_info(app).visible && left_calls == 1);
    CHECK(nn_chat_app_state(chat)->route == NN_CHAT_CHAT);
    lv_screen_load(lv_obj_create(NULL));
    lv_obj_delete(screen);
    puts("ok   F21 chatbot: a conversation closes the media app, periodic reports do not");
}

static struct { lv_point_t at; bool down; } touch;

static void read_touch(lv_indev_t *input, lv_indev_data_t *data)
{
    LV_UNUSED(input);
    data->point = touch.at;
    data->state = touch.down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void drag(nn_chat_app_t *chat, int32_t x, int32_t from, int32_t to)
{
    enum { STEPS = 8, STEP_MS = 40 };
    touch.down = true;
    for (int i = 0; i <= STEPS; i++) {
        touch.at = (lv_point_t){ x, from + (to - from) * i / STEPS };
        advance(STEP_MS);
    }
    touch.down = false;
    advance(STEP_MS);
    nn_chat_app_poll(chat, tick_ms);
    advance(STEP_MS);
}

static bool panel_open(nn_chat_app_t *chat) { return nn_chat_app_state(chat)->panel; }

static nn_chat_app_t *quick_chat;
static void leave_plane(void *ctx, nn_media_app_t *app)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    left_calls++;
    nn_chat_app_set_plane(quick_chat, NULL);
}

static lv_indev_t *touch_device(lv_display_t *display)
{
    lv_indev_t *input = lv_indev_create();
    lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(input, read_touch);
    lv_indev_set_display(input, display);
    return input;
}

/* Pulls down from the top edge, checks that the contact did nothing else, and closes again. */
static void check_list(nn_chat_app_t *chat, nn_media_app_t *app)
{
    lv_obj_t *results = nn_media_app_results(app);
    lv_obj_scroll_to_y(results, 60, LV_ANIM_OFF);
    lv_obj_t *layer = lv_layer_top();
    const int32_t starts[] = { 30, 300, 700 }; /* Back, the title or search field, and the rest of the header. */
    for (size_t i = 0; i < sizeof(starts) / sizeof(*starts); i++) {
        drag(chat, starts[i], 10, 200);
        CHECK(panel_open(chat) && nn_media_app_info(app).visible && !nn_media_app_editing(app));
        CHECK(lv_obj_get_index(nn_media_app_root(app)) < (int32_t)lv_obj_get_child_count(layer) - 1);
        CHECK(nn_media_app_results(app) == results && lv_obj_get_scroll_y(results) == 60);
        if (i) drag(chat, 400, 470, 470); /* A tap outside. */
        else drag(chat, 400, 470, 300);
        CHECK(!panel_open(chat) && nn_media_app_info(app).visible && lv_obj_get_scroll_y(results) == 60);
        CHECK(nn_player_lvgl_model(nn_media_app_player(app))->phase == NN_PLAYER_CLOSED);
    }
    if (nn_media_app_info(app).kind == NN_MODEL_MEDIA_KIND_TV) drag(chat, 300, 30, 220); /* Below the edge. */
    drag(chat, 300, 400, 250);
    CHECK(!panel_open(chat) && lv_obj_get_scroll_y(results) > 60);
}

static void test_quick_controls(void)
{
    lv_display_t *main_display = lv_display_get_default();
    lv_display_t *display = lv_display_create(WIDTH, HEIGHT);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
    lv_display_set_buffers(display, plane_pixels, NULL, sizeof(plane_pixels), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(display, flush_plane);
    lv_obj_t *plane = lv_display_get_screen_active(display);
    lv_obj_remove_style_all(plane);
    lv_obj_remove_flag(plane, LV_OBJ_FLAG_SCROLLABLE);
    lv_display_set_default(main_display);
    lv_indev_t *main_input = touch_device(main_display);

    left_calls = sent_opens = sent_closes = 0;
    const nn_hal_t hal = { .wall_clock = no_clock };
    const nn_media_config_t media = { .reduced_motion = true, .send = count_intent, .left = leave_plane };
    const nn_chat_config_t config = { .media = &media, .request_ms = 1000 };
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    nn_chat_app_t *chat = quick_chat = nn_chat_app_create(screen, &hal, &config);
    nn_media_app_t *app = nn_chat_app_media(chat);
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_NETWORK,
        .data.network = { .wifi = NN_CHAT_CONNECTED, .online = true, .ssid = "Lab", .saved = "Lab" } }, tick_ms);
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_APPS }, tick_ms);
    nn_chat_app_poll(chat, tick_ms);

    nn_model_channel_t channels[24];
    nn_model_video_item_t videos[12];
    char ids[24][8];
    for (int i = 0; i < 24; i++) {
        lv_snprintf(ids[i], sizeof(ids[i]), "id-%d", i);
        channels[i] = (nn_model_channel_t){ .id = ids[i], .name = "Channel", .number = (uint64_t)i + 1, .logo = "x" };
        if (i < 12) videos[i] = (nn_model_video_item_t){ .id = ids[i], .title = "Video", .channel = "Maker", .thumb = "x" };
    }
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    CHECK(nn_media_app_search(app, "music"));
    const nn_model_video_feed_t feed = { .items = videos, .items_count = 12 };
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_YT, NN_MEDIA_CATALOG_READY, &feed, NULL));
    advance(50);
    check_list(chat, app);
    CHECK(!strcmp(nn_media_app_info(app).query, "music"));

    /* A tap in the edge still reaches the header, and the keyboard keeps every contact. */
    lv_area_t header;
    lv_obj_get_coords(lv_obj_get_child(lv_obj_get_child(nn_media_app_root(app), 0), 0), &header);
    drag(chat, 300, header.y1 + 14, header.y1 + 14);
    CHECK(nn_media_app_editing(app));
    drag(chat, 300, 10, 200);
    CHECK(!panel_open(chat));
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    const nn_model_channel_catalog_t catalog = { channels, 24 };
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &catalog));
    advance(50);
    check_list(chat, app);

    /* Over video. Neither channel steps nor closing may follow from the pull. */
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    for (int tv = 1; tv >= 0; tv--) {
        const nn_model_media_kind_t kind = tv ? NN_MODEL_MEDIA_KIND_TV : NN_MODEL_MEDIA_KIND_YT;
        if (tv) CHECK(nn_media_app_open(app, 0));
        else CHECK(nn_media_app_adopt(app, kind, "id-0", "Video"));
        lv_indev_t *input = touch_device(display);
        lv_indev_enable(main_input, false); /* The host sends touches to one display. */
        nn_chat_app_set_plane(chat, plane);
        nn_chat_app_poll(chat, tick_ms);
        nn_model_player_report_t report = { .kind = kind, .id = "id-0", .state = NN_MODEL_PLAYER_STATE_PLAYING };
        nn_media_app_report(app, &report);
        advance(times.controls + 200);
        CHECK(check_blocks(ui) == 0);
        const unsigned closes = sent_closes;
        drag(chat, 400, 10, 200);
        advance(50);
        CHECK(panel_open(chat) && sent_closes == closes && nn_player_lvgl_model(ui)->phase == NN_PLAYER_ACTIVE);
        CHECK(!strcmp(nn_player_lvgl_model(ui)->report.id, "id-0") && check_blocks(ui) > 0);
        lv_area_t panel;
        CHECK(nn_player_lvgl_blocks(ui, &panel, 1) == 1 && panel.y1 == 0 && panel.y2 < HEIGHT * 3 / 4);
        const unsigned still = plane_flushes;
        advance(2000);
        CHECK(plane_flushes == still);

        /* A new owner of the panel takes the quick controls along. */
        nn_chat_app_set_plane(chat, NULL);
        CHECK(lv_obj_get_child_count(plane) == 0 && panel_open(chat));
        advance(50);
        CHECK(check_blocks(ui) == 0 || lv_obj_get_display(nn_player_lvgl_root(ui)) == main_display);
        nn_chat_app_set_plane(chat, plane);
        nn_chat_app_poll(chat, tick_ms);
        CHECK(lv_obj_get_child_count(plane) == 2);
        drag(chat, 400, 470, 470);
        advance(50);
        CHECK(!panel_open(chat) && lv_obj_get_child_count(plane) == 1 && check_blocks(ui) == 0);
        CHECK(!nn_player_lvgl_model(ui)->controls_visible);

        if (tv) {
            nn_player_lvgl_action(ui, NN_PLAYER_CLOSE, 0);
            advance(times.fade + 60);
            nn_chat_app_set_plane(chat, NULL);
        } else {
            /* Wi-Fi leaves the media app from inside a contact on the plane. */
            drag(chat, 400, 10, 200);
            advance(50);
            CHECK(panel_open(chat));
            nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_ASK }, tick_ms);
            CHECK(!nn_media_app_info(app).visible && left_calls == 1 && lv_obj_get_child_count(plane) == 0);
            nn_chat_app_poll(chat, tick_ms);
            CHECK(nn_chat_app_state(chat)->confirm && nn_dialog_is_open());
        }
        lv_indev_delete(input);
        lv_indev_enable(main_input, true);
    }
    lv_screen_load(lv_obj_create(NULL));
    lv_obj_delete(screen);
    lv_indev_delete(main_input);
    lv_display_delete(display);
    puts("ok   F21 quick controls: top edge over both lists and the player, scroll and query kept, keyboard and edge taps");
}

/* The drawer and the popovers over a video plane, driven by touch. */
enum { DRAWER_CHANNELS = 60 };
static nn_player_intent_t last_intent;
static void keep_intent(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    static char id[64];
    last_intent = *intent;
    if (!intent->id) return;
    lv_strlcpy(id, intent->id, sizeof(id)); /* Borrowed for this call only. */
    last_intent.id = id;
}

static void swipe(int32_t x, int32_t from, int32_t to, uint32_t hold_ms)
{
    enum { STEPS = 6, STEP_MS = 30 };
    touch.down = true;
    for (int i = 0; i <= STEPS; i++) {
        touch.at = (lv_point_t){ x, from + (to - from) * i / STEPS };
        advance(STEP_MS);
    }
    advance(hold_ms); /* Without a throw at the end. */
    touch.down = false;
    advance(STEP_MS);
}

static void tap(lv_obj_t *obj)
{
    lv_area_t area;
    lv_obj_update_layout(obj);
    lv_obj_get_coords(obj, &area);
    swipe((area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2, (area.y1 + area.y2) / 2, 0);
}

lv_display_t *test_plane_open(lv_indev_t **input)
{
    lv_display_t *main_display = lv_display_get_default();
    lv_display_t *display = lv_display_create(WIDTH, HEIGHT);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
    lv_display_set_buffers(display, plane_pixels, NULL, sizeof(plane_pixels), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(display, flush_plane);
    lv_obj_t *plane = lv_display_get_screen_active(display);
    lv_obj_remove_style_all(plane);
    lv_obj_remove_flag(plane, LV_OBJ_FLAG_SCROLLABLE);
    lv_display_set_default(main_display);
    *input = touch_device(display);
    return display;
}
unsigned test_plane_redraws(void) { return plane_flushes; }
size_t test_check_blocks(nn_player_lvgl_t *ui) { return check_blocks(ui); }
void test_tap(lv_obj_t *obj) { tap(obj); }
void test_finger(int32_t x, int32_t y, bool down)
{
    touch.at = (lv_point_t){ x, y };
    touch.down = down;
    advance(120); /* At least one turn of the player's timer. */
}
void test_tap_at(int32_t x, int32_t y) { swipe(x, y, y, 0); }

/* Every handle ends in a letter that names its picture. Each picture has one colour. "a" has not arrived. */
enum { PICTURES = 7, PICTURE_SIDE = 80 };
static uint16_t picture_pixels[PICTURES][PICTURE_SIDE * PICTURE_SIDE];
static lv_image_dsc_t pictures[PICTURES];
static const lv_image_dsc_t *picture_of[PICTURES];

static void colour(int index, uint16_t value)
{
    for (int i = 0; i < PICTURE_SIDE * PICTURE_SIDE; i++) picture_pixels[index][i] = value;
}

static void prepare_pictures(void)
{
    for (int i = 0; i < PICTURES; i++) {
        colour(i, (uint16_t)(0x1111 * (i + 1)));
        pictures[i] = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
            .w = PICTURE_SIDE, .h = PICTURE_SIDE, .stride = PICTURE_SIDE * 2 },
            .data_size = sizeof(picture_pixels[i]), .data = (const uint8_t *)picture_pixels[i] };
        picture_of[i] = i ? pictures + i : NULL;
    }
}

static const lv_image_dsc_t *find_picture(void *ctx, nn_model_image_handle_t handle)
{
    LV_UNUSED(ctx);
    return picture_of[handle[strlen(handle) - 1] - 'a'];
}

/* The first pixel of the picture on a tile, or -1 for the placeholder. */
static int shown_colour(lv_obj_t *tile)
{
    lv_obj_t *photo = lv_obj_get_child(nn_channel_tile_image(tile), 0);
    if (!lv_obj_check_type(photo, &lv_image_class)) return -1;
    const lv_image_dsc_t *image = lv_image_get_src(photo);
    return *(const uint16_t *)(const void *)image->data;
}

/* What check_rows expects of the rows. */
static struct {
    const nn_model_channel_t *channels;
    const nn_model_tv_state_t *state;
    nn_player_lvgl_t *ui;
} guide;

static void check_row(lv_obj_t *row, unsigned number)
{
    const nn_model_channel_t *channel = guide.channels + number - 1;
    lv_obj_t *words = lv_obj_get_child(row, 2), *mark = lv_obj_get_child(row, 3);
    CHECK(!strcmp(lv_label_get_text(lv_obj_get_child(words, 0)), channel->name));
    CHECK(!strcmp(lv_label_get_text(lv_obj_get_child(words, 1)),
                  channel->has_now ? channel->now : nn_tv_group_label(channel->group, false)));
    const bool current = !strcmp(channel->id, nn_player_lvgl_model(guide.ui)->report.id);
    CHECK(lv_obj_has_state(row, LV_STATE_CHECKED) == current);
    const char *glyph = current ? u8"\ue01d" : guide.state && nn_tv_favorite(guide.state, channel->id) ? u8"\ue838" : NULL;
    CHECK(glyph ? mark && !strcmp(lv_label_get_text(mark), glyph) : !mark);
    const lv_image_dsc_t *image = find_picture(NULL, channel->logo);
    CHECK(shown_colour(row) == (image ? *(const uint16_t *)(const void *)image->data : -1));
}

static unsigned number_of(lv_obj_t *row) { return (unsigned)atoi(lv_label_get_text(lv_obj_get_child(row, 0))); }

/* Rows in view must follow each other without a hole or a double. Returns the first number. */
static unsigned check_rows(lv_obj_t *list, bool consecutive, unsigned *count)
{
    lv_area_t view, area;
    lv_obj_update_layout(list);
    lv_obj_get_coords(list, &view);
    unsigned seen[DRAWER_CHANNELS + 1] = {0}, first = DRAWER_CHANNELS + 1, last = 0, rows = 0;
    for (uint32_t i = 1; i < lv_obj_get_child_count(list); i++) {
        lv_obj_t *row = lv_obj_get_child(list, (int32_t)i);
        if (!lv_obj_check_type(row, &lv_button_class) || lv_obj_is_hidden(row)) continue;
        lv_obj_get_coords(row, &area);
        if (area.y2 < view.y1 || area.y1 > view.y2) continue;
        const unsigned number = number_of(row);
        CHECK(number >= 1 && number <= DRAWER_CHANNELS && !seen[number]++);
        check_row(row, number);
        first = LV_MIN(first, number);
        last = LV_MAX(last, number);
        rows++;
    }
    if (consecutive && rows) CHECK(last - first + 1 == rows);
    if (count) *count = rows;
    return first;
}

static lv_obj_t *action(nn_player_lvgl_t *ui, int bar, int index)
{
    return lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(nn_player_lvgl_root(ui), -1), bar), index);
}

/* Answers with a state and returns its message, which must carry the title. */
static lv_obj_t *schedule_status(nn_media_app_t *app, lv_obj_t *controls, nn_media_catalog_state_t state, const char *title)
{
    nn_media_app_schedule(app, "ch-0", state, NULL);
    lv_obj_t *message = lv_obj_get_child(lv_obj_get_child(controls, 2), 1);
    bool found = false;
    for (uint32_t i = 0; i < lv_obj_get_child_count(message); i++) {
        const lv_obj_t *child = lv_obj_get_child(message, (int32_t)i);
        found |= lv_obj_check_type(child, &lv_label_class) && !strcmp(lv_label_get_text(child), title);
    }
    CHECK(found);
    return message;
}

static void test_drawer(void)
{
    lv_display_t *main_display = lv_display_get_default();
    lv_display_t *display = lv_display_create(WIDTH, HEIGHT);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
    lv_display_set_buffers(display, plane_pixels, NULL, sizeof(plane_pixels), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(display, flush_plane);
    lv_obj_t *plane = lv_display_get_screen_active(display);
    lv_obj_remove_style_all(plane);
    lv_obj_remove_flag(plane, LV_OBJ_FLAG_SCROLLABLE);
    lv_display_set_default(main_display);
    lv_indev_t *input = touch_device(display);

    const nn_media_config_t config = { .reduced_motion = true, .send = keep_intent, .image = find_picture };
    nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
    nn_model_channel_t channels[DRAWER_CHANNELS];
    char ids[DRAWER_CHANNELS][8], names[DRAWER_CHANNELS][16];
    static const char *const logos[PICTURES] = { "logo-a", "logo-b", "logo-c", "logo-d", "logo-e", "logo-f", "logo-g" };
    prepare_pictures();
    for (int i = 0; i < DRAWER_CHANNELS; i++) {
        lv_snprintf(ids[i], sizeof(ids[i]), "ch-%d", i);
        lv_snprintf(names[i], sizeof(names[i]), "Channel %d", i);
        channels[i] = (nn_model_channel_t){ .id = ids[i], .name = names[i], .number = (uint64_t)i + 1,
            .group = i < 20 ? "VTV" : "Phim", .logo = logos[i % PICTURES], .has_now = i % 3 == 0, .now = "On air" };
    }
    const nn_model_channel_catalog_t catalog = { channels, DRAWER_CHANNELS };
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &catalog);
    CHECK(nn_media_app_open(app, 30));
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    guide.channels = channels;
    guide.state = NULL;
    guide.ui = ui;
    nn_player_lvgl_set_plane(ui, plane);
    nn_model_player_report_t report = { .kind = NN_MODEL_MEDIA_KIND_TV, .id = "ch-30",
        .state = NN_MODEL_PLAYER_STATE_PLAYING };
    nn_media_app_report(app, &report);
    advance(200);
    CHECK(check_blocks(ui) > 0);

    /* The button opens it with the current channel marked and in view. */
    tap(action(ui, 1, 0));
    lv_obj_t *drawer = nn_player_lvgl_drawer(ui), *controls = lv_obj_get_child(nn_player_lvgl_root(ui), -1);
    CHECK(drawer && nn_media_app_info(app).drawer && lv_obj_get_child_count(controls) == 1);
    lv_obj_t *list = nn_channel_drawer_list(drawer);
    CHECK(lv_obj_get_child_count(list) <= 9); /* Rows for one view, not for the list. */
    unsigned rows;
    unsigned first = check_rows(list, true, &rows);
    CHECK(first <= 31 && first + rows > 31);
    lv_area_t block;
    CHECK(nn_player_lvgl_blocks(ui, &block, 1) == 1 && block.x1 > WIDTH / 2 && block.x2 == WIDTH - 1);
    CHECK(check_blocks(ui) >= (size_t)nn_ui_tokens()->layout_drawer_width * HEIGHT);
    advance(times.controls * 2);
    const unsigned still = plane_flushes;
    for (int i = 0; i < 8; i++) { nn_media_app_report(app, &report); advance(250); }
    CHECK(plane_flushes == still && nn_player_lvgl_drawer(ui) == drawer);

    /* Down to the end and back up. */
    const int32_t x = WIDTH - 100;
    const unsigned before = first;
    swipe(x, 420, 220, 300);
    first = check_rows(list, true, &rows);
    CHECK(first > before && last_intent.kind != NN_MEDIA_TUNE);
    for (int i = 0; i < 30; i++) swipe(x, 440, 160, 0);
    advance(1500);
    first = check_rows(list, true, &rows);
    CHECK(first + rows == DRAWER_CHANNELS + 1);
    for (int i = 0; i < 40; i++) swipe(x, 160, 440, 0);
    advance(1500);
    CHECK(check_rows(list, true, NULL) == 1);

    /* Choosing switches and leaves the drawer where it is. */
    swipe(x, 180, 180, 0);
    CHECK(last_intent.kind == NN_MEDIA_TUNE && !strcmp(last_intent.id, "ch-0"));
    report.id = "ch-0";
    report.state = NN_MODEL_PLAYER_STATE_SWITCHING;
    nn_media_app_report(app, &report);
    report.state = NN_MODEL_PLAYER_STATE_PLAYING;
    nn_media_app_report(app, &report);
    advance(100);
    CHECK(nn_player_lvgl_drawer(ui) == drawer && check_rows(list, true, NULL) == 1);
    CHECK(lv_obj_has_state(lv_obj_get_child(list, 1), LV_STATE_CHECKED) ||
          lv_obj_has_state(lv_obj_get_child(list, 2), LV_STATE_CHECKED));

    /* So it does in the middle of a group. */
    lv_obj_t *chips = lv_obj_get_child(drawer, 1);
    CHECK(lv_obj_get_child_count(chips) == 4);
    tap(lv_obj_get_child(chips, 2));
    swipe(x, 420, 220, 300);
    advance(1500);
    const int32_t place = lv_obj_get_scroll_y(list);
    CHECK(place > 0);
    swipe(x, 300, 300, 0);
    CHECK(last_intent.kind == NN_MEDIA_TUNE && strcmp(last_intent.id, "ch-0"));
    static char tuned[8];
    lv_strlcpy(tuned, last_intent.id, sizeof(tuned));
    for (int i = 0; i < 2; i++) {
        report.id = i ? "ch-0" : tuned;
        report.state = NN_MODEL_PLAYER_STATE_SWITCHING;
        nn_media_app_report(app, &report);
        report.state = NN_MODEL_PLAYER_STATE_PLAYING;
        nn_media_app_report(app, &report);
        advance(100);
        CHECK(nn_player_lvgl_drawer(ui) == drawer && lv_obj_get_scroll_y(list) == place);
        CHECK(lv_obj_has_state(lv_obj_get_child(chips, 2), LV_STATE_CHECKED));
    }

    /* Favourites: empty, then filled in place. */
    tap(lv_obj_get_child(chips, 1));
    check_rows(list, false, &rows);
    CHECK(rows == 0 && check_blocks(ui) > 0);
    const char *const favorites[] = { "ch-59", "ch-3" };
    const nn_model_tv_state_t state = { .favorites = favorites, .favorites_count = 2, .has_last_id = true, .last_id = "ch-30" };
    nn_media_app_set_tv(app, &state);
    guide.state = &state;
    CHECK(check_rows(list, false, &rows) == 4 && rows == 2);

    /* Another owner of the panel must find the same place. */
    nn_player_lvgl_set_plane(ui, NULL);
    nn_player_lvgl_set_plane(ui, plane);
    drawer = nn_player_lvgl_drawer(ui);
    list = nn_channel_drawer_list(drawer);
    CHECK(check_rows(list, false, &rows) == 4 && rows == 2);
    advance(100);

    /* A newer list with the same channels changes in place, without a new drawer. */
    channels[3].has_now = true;
    channels[3].now = "Fresh programme";
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &catalog));
    CHECK(nn_player_lvgl_drawer(ui) == drawer && check_rows(list, false, NULL) == 4);
    tap(lv_obj_get_child(chips = lv_obj_get_child(drawer, 1), 0));
    check_rows(list, true, NULL); /* All channels again, with the stars. */

    /* A tap on the picture closes it and hides everything. */
    swipe(100, 240, 240, 0);
    CHECK(!nn_player_lvgl_drawer(ui) && !nn_media_app_info(app).drawer);
    advance(100);
    CHECK(check_blocks(ui) == 0);

    /* Last channel, star and the popovers. */
    nn_player_lvgl_action(ui, NN_PLAYER_TOGGLE_CONTROLS, 0);
    tap(action(ui, 1, 3));
    CHECK(last_intent.kind == NN_MEDIA_LAST_CHANNEL && !strcmp(last_intent.id, "ch-30"));
    tap(action(ui, 0, 3));
    CHECK(last_intent.kind == NN_MEDIA_FAVORITE && last_intent.value == 1 && !strcmp(last_intent.id, "ch-0"));
    tap(action(ui, 1, 4));
    CHECK(nn_player_lvgl_model(ui)->overlay == NN_PLAYER_OVERLAY_VOLUME && lv_obj_get_child_count(controls) == 3);
    nn_model_media_device_t device = { .has_now_s = true, .now_s = 6000, .online = true,
        .volume = { .ready = true, .value = 35, .max = 100, .step = 5 } };
    nn_media_app_set_device(app, &device);
    lv_obj_t *slider = lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(controls, 2), 0), 1);
    CHECK(nn_slider_get_value(slider) == 35 && check_blocks(ui) > 0);
    advance(200);
    const unsigned quiet = plane_flushes;
    device.now_s += 1;
    nn_media_app_set_device(app, &device);
    advance(200);
    CHECK(plane_flushes == quiet); /* The clock alone redraws nothing. */
    tap(action(ui, 1, 5));
    CHECK(nn_player_lvgl_model(ui)->overlay == NN_PLAYER_OVERLAY_MORE);
    tap(lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(controls, 2), 1), 2));
    CHECK(last_intent.kind == NN_MEDIA_SLEEP && last_intent.value == 30);
    tap(lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(controls, 2), 2), 0));
    CHECK(last_intent.kind == NN_MEDIA_SCHEDULE && !strcmp(last_intent.id, "ch-0"));
    const nn_model_tv_programme_t items[] = { { .title = "News", .start_s = 5000, .has_end_s = true, .end_s = 7000 },
        { .title = "Film", .start_s = 7000 } };
    const nn_model_tv_schedule_t schedule = { .id = "ch-0", .items = items, .items_count = 2 };
    nn_media_app_schedule(app, "ch-9", NN_MEDIA_CATALOG_READY, &schedule); /* Too late, for another channel. */
    CHECK(!lv_obj_is_scrollable(lv_obj_get_child(lv_obj_get_child(controls, 2), 1)));
    nn_media_app_schedule(app, "ch-0", NN_MEDIA_CATALOG_READY, &schedule);
    CHECK(lv_obj_get_child_count(lv_obj_get_child(lv_obj_get_child(controls, 2), 1)) == 2);
    lv_obj_t *message = schedule_status(app, controls, NN_MEDIA_CATALOG_ERROR, "Could not load");
    last_intent = (nn_player_intent_t){0};
    tap(nn_empty_state_action(message));
    CHECK(last_intent.kind == NN_MEDIA_SCHEDULE && !strcmp(last_intent.id, "ch-0"));
    CHECK(!nn_empty_state_action(schedule_status(app, controls, NN_MEDIA_CATALOG_EMPTY, "No schedule for this channel")));
    advance(100);
    CHECK(check_blocks(ui) > 0);
    swipe(100, 240, 240, 0);
    CHECK(!nn_player_lvgl_model(ui)->overlay && nn_player_lvgl_model(ui)->controls_visible);

    /* Swipes still step, with a banner in place of the bars. */
    swipe(200, 340, 180, 0);
    CHECK(last_intent.kind == NN_MEDIA_CHANNEL_STEP && last_intent.delta == 1);
    report.id = "ch-1";
    report.state = NN_MODEL_PLAYER_STATE_SWITCHING;
    nn_media_app_report(app, &report);
    advance(50);
    CHECK(lv_obj_get_child_count(controls) == 1 && check_blocks(ui) > 0);
    report.state = NN_MODEL_PLAYER_STATE_PLAYING;
    nn_media_app_report(app, &report);
    advance(times.banner + 100);
    CHECK(check_blocks(ui) == 0);
    nn_player_lvgl_set_plane(ui, NULL);
    nn_media_app_destroy(app);
    lv_indev_delete(input);
    lv_display_delete(display);
    puts("ok   F21 channel drawer: pooled rows, choice, filters, place, popovers and banner over a video plane");
}

/* The list screen: filters hide tiles in place, reports keep the scroll position. */
static void test_list(void)
{
    const nn_media_config_t config = { .reduced_motion = true, .send = keep_intent };
    nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    nn_model_channel_t channels[40];
    char ids[40][8];
    for (int i = 0; i < 40; i++) {
        lv_snprintf(ids[i], sizeof(ids[i]), "ch-%d", i);
        channels[i] = (nn_model_channel_t){ .id = ids[i], .name = "Channel", .number = (uint64_t)i + 1,
            .group = i < 20 ? "VTV" : "Phim", .has_now = true, .now = "News", .has_now_start_s = true, .now_start_s = 600,
            .has_now_end_s = true, .now_end_s = 1200 };
    }
    nn_model_channel_catalog_t catalog = { channels, 40 };
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &catalog));
    lv_obj_t *results = nn_media_app_results(app), *tile = lv_obj_get_child(results, 25);
    lv_obj_update_layout(results);
    CHECK(lv_obj_get_y(lv_obj_get_child(results, 2)) == lv_obj_get_y(lv_obj_get_child(results, 0)));
    CHECK(lv_obj_get_y(lv_obj_get_child(results, 3)) > lv_obj_get_y(lv_obj_get_child(results, 0)));

    /* The clock gives the bars their length. */
    lv_obj_t *words = lv_obj_get_child(tile, 1);
    CHECK(lv_obj_get_child_count(words) == 2);
    const nn_model_media_device_t device = { .has_now_s = true, .now_s = 900, .online = true };
    nn_media_app_set_device(app, &device);
    CHECK(lv_obj_get_child_count(words) == 3 && lv_bar_get_value(lv_obj_get_child(words, 2)) == 50);

    lv_obj_scroll_to_y(results, 200, LV_ANIM_OFF);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &catalog));
    CHECK(lv_obj_get_child(results, 25) == tile && lv_obj_get_scroll_y(results) == 200);

    CHECK(nn_media_app_filter(app, 3) && !nn_media_app_filter(app, 4));
    CHECK(lv_obj_is_hidden(lv_obj_get_child(results, 0)) && !lv_obj_is_hidden(tile));
    CHECK(nn_media_app_info(app).first_visible == 20 && nn_media_app_info(app).count == 40);
    CHECK(nn_media_app_filter(app, 1) && lv_obj_is_hidden(tile) && lv_obj_get_child_count(results) == 41);
    const char *const favorites[] = { "ch-25" };
    nn_media_app_set_tv(app, &(nn_model_tv_state_t){ .favorites = favorites, .favorites_count = 1 });
    CHECK(!lv_obj_is_hidden(tile) && lv_obj_get_child_count(results) == 40);
    CHECK(nn_media_app_open(app, 25) && last_intent.kind == NN_MEDIA_OPEN && !strcmp(last_intent.id, "ch-25"));
    nn_media_app_destroy(app);
    puts("ok   F21 TV list: three columns, progress, filters, favourites and reports in place");
}

/* ---- What the host may free, and when. Released data is overwritten, so that a late use shows. ---- */

enum { OWNED_ROWS = 40 };
typedef struct {
    nn_model_channel_t channels[OWNED_ROWS];
    char ids[OWNED_ROWS][8], names[OWNED_ROWS][320], now[OWNED_ROWS][320], logos[OWNED_ROWS][8], group[8];
    nn_model_channel_catalog_t catalog;
} owned_list_t;
static owned_list_t old_list, new_list;
static unsigned loads;

static void count_load(void *ctx, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    LV_UNUSED(query);
    loads += kind == NN_MODEL_MEDIA_KIND_TV;
}

static const nn_model_channel_catalog_t *fill_list(owned_list_t *list, const char *name, unsigned first_id)
{
    *list = (owned_list_t){ .group = "VTV" };
    for (unsigned i = 0; i < OWNED_ROWS; i++) {
        lv_snprintf(list->ids[i], sizeof(list->ids[i]), "ch-%u", first_id + i);
        lv_snprintf(list->names[i], sizeof(list->names[i]), "%s %u", name, i);
        lv_snprintf(list->now[i], sizeof(list->now[i]), "News %u", i);
        lv_snprintf(list->logos[i], sizeof(list->logos[i]), "logo-%c", 'a' + (int)i % PICTURES);
        list->channels[i] = (nn_model_channel_t){ .id = list->ids[i], .name = list->names[i], .number = i + 1,
            .group = list->group, .logo = list->logos[i], .has_now = true, .now = list->now[i] };
    }
    list->catalog = (nn_model_channel_catalog_t){ list->channels, OWNED_ROWS };
    return &list->catalog;
}

static void spoil(void *data, size_t size) { memset(data, 0xDD, size); }

static nn_media_app_t *media_app(bool reduced_motion)
{
    prepare_pictures();
    const nn_media_config_t config = { .reduced_motion = reduced_motion, .send = keep_intent, .load = count_load,
        .image = find_picture };
    return nn_media_app_create(lv_layer_top(), &config);
}

static void play(nn_media_app_t *app, const char *id, nn_model_player_state_t state)
{
    nn_media_app_report(app, &(nn_model_player_report_t){ .kind = NN_MODEL_MEDIA_KIND_TV, .id = id, .state = state });
}

/* The app with a list, playing one of its channels. */
static nn_media_app_t *watching(const nn_model_channel_catalog_t *catalog, size_t index)
{
    nn_media_app_t *app = media_app(true);
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, catalog));
    CHECK(nn_media_app_open(app, index));
    play(app, catalog->channels[index].id, NN_MODEL_PLAYER_STATE_PLAYING);
    return app;
}

static lv_obj_t *controls_of(nn_media_app_t *app)
{
    return lv_obj_get_child(nn_player_lvgl_root(nn_media_app_player(app)), -1);
}

/* The drawer's row with this number. */
static lv_obj_t *drawer_row(nn_media_app_t *app, unsigned number)
{
    lv_obj_t *drawer = nn_player_lvgl_drawer(nn_media_app_player(app));
    CHECK(drawer);
    lv_obj_t *list = nn_channel_drawer_list(drawer);
    for (uint32_t i = 1; i < lv_obj_get_child_count(list); i++) {
        lv_obj_t *row = lv_obj_get_child(list, (int32_t)i);
        if (lv_obj_check_type(row, &lv_button_class) && !lv_obj_is_hidden(row) && number_of(row) == number) return row;
    }
    CHECK(!"row in view");
    return NULL;
}

static const char *tile_name(lv_obj_t *row) { return lv_label_get_text(lv_obj_get_child(lv_obj_get_child(row, 2), 0)); }

/* A list that fails while TV plays is refused, so the host keeps the old one until it has a new one. */
static void test_refused_list(void)
{
    nn_media_app_t *app = watching(fill_list(&old_list, "Old", 0), 3);
    const nn_media_catalog_state_t states[] = { NN_MEDIA_CATALOG_LOADING, NN_MEDIA_CATALOG_EMPTY,
        NN_MEDIA_CATALOG_OFFLINE, NN_MEDIA_CATALOG_ERROR };
    for (size_t i = 0; i < sizeof(states) / sizeof(*states); i++)
        CHECK(!nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, states[i], NULL, NULL));
    nn_player_lvgl_show(nn_media_app_player(app), NN_PLAYER_OVERLAY_CHANNELS);
    CHECK(!strcmp(tile_name(drawer_row(app, 4)), "Old 3"));

    /* An accepted one releases it, whether its channels are the same or not. */
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, fill_list(&new_list, "New", 0)));
    spoil(&old_list, sizeof(old_list));
    nn_media_app_set_tv(app, NULL);
    play(app, "ch-3", NN_MODEL_PLAYER_STATE_BUFFERING);
    advance(100);
    CHECK(!strcmp(tile_name(drawer_row(app, 4)), "New 3"));
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, fill_list(&old_list, "Third", 1)));
    spoil(&new_list, sizeof(new_list));
    nn_media_app_set_tv(app, NULL);
    advance(100);
    CHECK(!strcmp(tile_name(drawer_row(app, 4)), "Third 3"));
    nn_player_lvgl_action(nn_media_app_player(app), NN_PLAYER_CLOSE, 0);
    advance(times.fade + 60);
    CHECK(nn_media_app_filter(app, 2) && nn_media_app_open(app, 0) && !strcmp(last_intent.id, "ch-1"));
    nn_media_app_destroy(app);
}

/* Hiding releases the favourites, the last channel and the schedule. */
static void test_hidden_state(void)
{
    static char texts[3][16];
    static const char *favorites[1];
    static nn_model_tv_programme_t programme[1];
    strcpy(texts[0], "ch-3");
    strcpy(texts[1], "ch-5");
    strcpy(texts[2], "Film");
    favorites[0] = texts[0];
    programme[0] = (nn_model_tv_programme_t){ .title = texts[2], .start_s = 60 };
    nn_media_app_t *app = watching(fill_list(&old_list, "Old", 0), 0);
    nn_media_app_set_tv(app, &(nn_model_tv_state_t){ .favorites = favorites, .favorites_count = 1, .has_last_id = true,
        .last_id = texts[1] });
    nn_player_lvgl_show(nn_media_app_player(app), NN_PLAYER_OVERLAY_SCHEDULE);
    nn_media_app_schedule(app, "ch-0", NN_MEDIA_CATALOG_READY, &(nn_model_tv_schedule_t){ .id = "ch-0", .items = programme,
        .items_count = 1 });
    nn_media_app_hide(app);
    spoil(texts, sizeof(texts));
    favorites[0] = "ch-1"; /* A reader of the released list would put a star here. */
    spoil(programme, sizeof(programme));
    spoil(&old_list, sizeof(old_list));

    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, fill_list(&new_list, "New", 0)));
    lv_obj_t *results = nn_media_app_results(app);
    CHECK(lv_obj_get_child_count(lv_obj_get_child(results, 1)) == 2); /* Picture and words, no star. */
    CHECK(nn_media_app_open(app, 1));
    play(app, "ch-1", NN_MODEL_PLAYER_STATE_PLAYING);
    CHECK(lv_obj_has_state(action(nn_media_app_player(app), 1, 3), LV_STATE_DISABLED)); /* No last channel. */
    nn_player_lvgl_action(nn_media_app_player(app), NN_PLAYER_CLOSE, 0);
    advance(times.fade + 60);
    nn_media_app_destroy(app);
}

/* Another catalog on screen releases the TV list. A TV session that starts later asks for it again. */
static void test_other_catalog(void)
{
    nn_media_app_t *app = media_app(true);
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, fill_list(&old_list, "Old", 0)));
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    spoil(&old_list, sizeof(old_list));
    loads = 0;
    CHECK(nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_TV, "ch-3", NULL) && loads == 1);
    play(app, "ch-3", NN_MODEL_PLAYER_STATE_PLAYING);
    nn_player_lvgl_show(nn_media_app_player(app), NN_PLAYER_OVERLAY_CHANNELS);
    advance(50);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, fill_list(&new_list, "New", 0)));
    CHECK(!strcmp(tile_name(drawer_row(app, 4)), "New 3"));
    nn_media_app_destroy(app);
}

/* The picture that covers the panel while a channel opens. */
static void test_opening_picture(void)
{
    static lv_image_dsc_t released;
    nn_media_app_t *app = media_app(false);
    released = pictures[1];
    picture_of[1] = &released;
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, fill_list(&old_list, "Old", 0)));
    lv_obj_update_layout(nn_media_app_root(app));
    CHECK(nn_media_app_open(app, 1));
    lv_obj_t *plate = lv_obj_get_child(nn_player_lvgl_root(nn_media_app_player(app)), 1);
    CHECK(lv_image_get_src(lv_obj_get_child(plate, 0)) == &released);
    picture_of[1] = pictures + 1;
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, fill_list(&new_list, "New", 0)));
    spoil(&released, sizeof(released));
    spoil(&old_list, sizeof(old_list));
    CHECK(lv_obj_get_child(nn_player_lvgl_root(nn_media_app_player(app)), 1) == plate); /* The zoom goes on. */
    CHECK(lv_image_get_src(lv_obj_get_child(plate, 0)) == pictures + 1);
    advance(100);

    /* One that arrives during the opening appears too. */
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &new_list.catalog));
    lv_obj_update_layout(nn_media_app_root(app));
    CHECK(nn_media_app_open(app, 0));
    picture_of[0] = pictures;
    nn_media_app_image_ready(app, "logo-a");
    plate = lv_obj_get_child(nn_player_lvgl_root(nn_media_app_player(app)), 1);
    lv_obj_t *photo = lv_obj_get_child(plate, 0);
    CHECK(lv_image_get_src(photo) == pictures);
    unsigned deleted = 0;
    lv_obj_add_event_cb(photo, count_delete, LV_EVENT_DELETE, &deleted);
    nn_media_app_image_ready(app, "logo-b"); /* Another channel, and a list without changes. */
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &new_list.catalog));
    CHECK(!deleted);
    nn_media_app_image_ready(app, "logo-a");
    CHECK(deleted == 1);
    nn_media_app_destroy(app);
}

/* A cache uses the same descriptor for another picture. The small copies in the drawer must follow. */
static void test_reused_picture(void)
{
    nn_media_app_t *app = watching(fill_list(&old_list, "Old", 0), 1);
    nn_player_lvgl_show(nn_media_app_player(app), NN_PLAYER_OVERLAY_CHANNELS);
    lv_obj_t *row = drawer_row(app, 2);
    CHECK(shown_colour(row) == 0x2222);
    colour(1, 0x0F0F);
    nn_media_app_image_ready(app, "logo-b");
    CHECK(shown_colour(row) == 0x0F0F);
    colour(1, 0x7070);
    nn_media_app_image_ready(app, "logo-c");
    CHECK(shown_colour(row) == 0x0F0F); /* Another picture: this row is not painted again. */

    fill_list(&new_list, "New", 50);
    picture_of[2] = pictures + 1;
    new_list.channels[1].logo = "logo-c";
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &new_list.catalog));
    CHECK(shown_colour(drawer_row(app, 2)) == 0x7070);
    nn_media_app_destroy(app);
}

/* Brightness is there only when the host can dim video, and the popover is as tall as its rows. */
static void test_more(void)
{
    int32_t heights[2];
    for (int dims = 0; dims < 2; dims++) {
        const nn_media_config_t config = { .reduced_motion = true, .send = keep_intent, .video_brightness = dims };
        nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
        CHECK(nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_TV, "ch-0", "Channel"));
        play(app, "ch-0", NN_MODEL_PLAYER_STATE_PLAYING);
        nn_media_app_set_device(app, &(nn_model_media_device_t){ .brightness = { .ready = true, .value = 40, .max = 100,
            .step = 5 } });
        nn_player_lvgl_show(nn_media_app_player(app), NN_PLAYER_OVERLAY_MORE);
        lv_obj_t *popover = lv_obj_get_child(controls_of(app), 2);
        CHECK(lv_obj_get_child_count(popover) == (dims ? 4u : 3u));
        lv_obj_update_layout(popover);
        lv_area_t last, frame;
        lv_obj_get_coords(lv_obj_get_child(popover, -1), &last);
        lv_obj_get_coords(popover, &frame);
        heights[dims] = lv_obj_get_height(popover);
        CHECK(frame.y2 - last.y2 == lv_obj_get_style_space_bottom(popover, 0));
        if (dims) CHECK(nn_slider_get_value(lv_obj_get_child(lv_obj_get_child(popover, 3), 1)) == 40);
        nn_media_app_destroy(app);
    }
    CHECK(heights[1] - heights[0] >= nn_ui_tokens()->control_height_sm);
    puts("ok   F21 more: a brightness row only on a panel that dims video");
}

/* A slider under the finger and a scrolled schedule live on while the picture stalls. */
static void test_kept_popover(void)
{
    nn_media_app_t *app = watching(fill_list(&old_list, "Old", 0), 0);
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    lv_indev_t *input = touch_device(lv_display_get_default());
    nn_media_app_set_device(app, &(nn_model_media_device_t){ .volume = { .ready = true, .value = 10, .max = 100, .step = 5 } });
    nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_VOLUME);
    lv_obj_t *controls = controls_of(app), *popover = lv_obj_get_child(controls, 2);
    lv_obj_t *slider = lv_obj_get_child(lv_obj_get_child(popover, 0), 1);
    unsigned deleted = 0;
    lv_obj_add_event_cb(slider, count_delete, LV_EVENT_DELETE, &deleted);
    lv_area_t area;
    lv_obj_update_layout(popover);
    lv_obj_get_coords(slider, &area);
    touch.at = (lv_point_t){ (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2 };
    touch.down = true;
    advance(80);
    play(app, "ch-0", NN_MODEL_PLAYER_STATE_BUFFERING);
    CHECK(!deleted);
    advance(80);
    play(app, "ch-0", NN_MODEL_PLAYER_STATE_PLAYING);
    CHECK(!deleted && lv_obj_has_state(slider, LV_STATE_PRESSED) && lv_obj_get_child(controls, 2) == popover);
    last_intent = (nn_player_intent_t){0};
    touch.at.x = area.x2 - 4;
    advance(80);
    touch.down = false;
    advance(80);
    CHECK(last_intent.kind == NN_MEDIA_VOLUME && last_intent.value >= 90);
    /* A new range reaches the open slider. */
    nn_media_app_set_device(app, &(nn_model_media_device_t){ .volume = { .ready = true, .value = 180, .max = 200, .step = 10 } });
    CHECK(!deleted && nn_slider_get_value(slider) == 180);

    nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_SCHEDULE);
    CHECK(deleted == 1);
    nn_model_tv_programme_t items[12];
    for (int i = 0; i < 12; i++) items[i] = (nn_model_tv_programme_t){ .title = "Film", .start_s = (uint64_t)i * 3600 };
    nn_media_app_schedule(app, "ch-0", NN_MEDIA_CATALOG_READY, &(nn_model_tv_schedule_t){ .id = "ch-0", .items = items,
        .items_count = 12 });
    lv_obj_t *list = lv_obj_get_child(lv_obj_get_child(controls, 2), 1);
    lv_obj_update_layout(list);
    lv_obj_scroll_to_y(list, 60, LV_ANIM_OFF);
    play(app, "ch-0", NN_MODEL_PLAYER_STATE_BUFFERING);
    advance(50);
    play(app, "ch-0", NN_MODEL_PLAYER_STATE_PLAYING);
    CHECK(lv_obj_get_child(lv_obj_get_child(controls, 2), 1) == list && lv_obj_get_scroll_y(list) == 60);

    /* Another channel from outside closes it. */
    play(app, "ch-7", NN_MODEL_PLAYER_STATE_SWITCHING);
    CHECK(!nn_player_lvgl_model(ui)->overlay && lv_obj_get_child_count(controls) == 2);
    lv_indev_delete(input);
    nn_media_app_destroy(app);
}

/* Texts that end in dots must not count as new on every report. */
static void test_long_texts(void)
{
    lv_display_t *main_display = lv_display_get_default();
    lv_display_t *display = lv_display_create(WIDTH, HEIGHT);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
    lv_display_set_buffers(display, plane_pixels, NULL, sizeof(plane_pixels), LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(display, flush_plane);
    lv_obj_t *plane = lv_display_get_screen_active(display);
    lv_obj_remove_style_all(plane);
    lv_display_set_default(main_display);

    fill_list(&old_list, "Old", 0);
    for (int i = 0; i < OWNED_ROWS; i++) {
        memset(old_list.names[i], 'n', 200);
        memset(old_list.now[i], 'p', 300);
        old_list.now[i][300] = old_list.names[i][200] = 0;
    }
    nn_media_app_t *app = watching(&old_list.catalog, 3);
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    nn_player_lvgl_set_plane(ui, plane);
    const char *const favorites[] = { "ch-3" };
    const nn_model_tv_state_t state = { .favorites = favorites, .favorites_count = 1 };
    nn_model_media_device_t device = { .has_now_s = true, .now_s = 6000 };
    for (int drawer = 0; drawer < 2; drawer++) {
        if (drawer) nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_CHANNELS);
        nn_media_app_set_tv(app, &state);
        nn_media_app_set_device(app, &device);
        advance(200);
        const unsigned before = plane_flushes;
        for (int i = 0; i < 5; i++) {
            device.now_s++;
            nn_media_app_set_device(app, &device);
            nn_media_app_set_tv(app, &state);
            CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &old_list.catalog));
            nn_media_app_image_ready(app, "elsewhere-b");
            play(app, "ch-3", NN_MODEL_PLAYER_STATE_PLAYING);
            advance(100);
        }
        CHECK(plane_flushes == before && nn_player_bars(nn_player_lvgl_model(ui)) == !drawer);
    }
    /* A change behind the dots still counts. */
    lv_obj_t *words = lv_obj_get_child(drawer_row(app, 4), 2);
    strcpy(old_list.names[3], "Short");
    strcpy(old_list.now[3], "Film");
    nn_media_app_set_tv(app, &state);
    CHECK(!strcmp(lv_label_get_text(lv_obj_get_child(words, 0)), "Short"));
    CHECK(!strcmp(lv_label_get_text(lv_obj_get_child(words, 1)), "Film"));
    nn_player_lvgl_set_plane(ui, NULL);
    nn_media_app_destroy(app);
    lv_display_delete(display);
}

/* A session from elsewhere knows only an id until the list arrives. */
static void test_late_title(void)
{
    nn_media_app_t *app = media_app(true);
    CHECK(nn_media_app_adopt(app, NN_MODEL_MEDIA_KIND_TV, "ch-3", NULL));
    play(app, "ch-3", NN_MODEL_PLAYER_STATE_PLAYING);
    nn_player_lvgl_show(nn_media_app_player(app), NN_PLAYER_OVERLAY_SCHEDULE);
    lv_obj_t *controls = controls_of(app);
    lv_obj_t *title = lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(controls, 0), 1), 0);
    lv_obj_t *schedule = lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(controls, 2), 0), 1);
    CHECK(!strcmp(lv_label_get_text(title), "ch-3") && !strcmp(lv_label_get_text(schedule), "ch-3 schedule"));
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, fill_list(&new_list, "New", 0)));
    CHECK(!strcmp(lv_label_get_text(title), "4. New 3") && !strcmp(lv_label_get_text(schedule), "New 3 schedule"));
    nn_media_app_destroy(app);
}

/* A capital and a small letter with and without marks. The mark of the last two is below, so the heights are comparable. */
static void check_letters(const lv_font_t *font)
{
    static const uint32_t pairs[][2] = { { 'a', 0x1EA1 }, { 'e', 0x1EB9 }, { 'D', 0x0110 }, { 'A', 0x1EA4 }, { 'o', 0x1EDD } };
    for (size_t i = 0; i < sizeof(pairs) / sizeof(*pairs); i++) {
        lv_font_glyph_dsc_t plain = {0}, marked = {0};
        CHECK(lv_font_get_glyph_dsc(font, &plain, pairs[i][0], 0) && !plain.is_placeholder);
        CHECK(lv_font_get_glyph_dsc(font, &marked, pairs[i][1], 0) && !marked.is_placeholder);
        CHECK(plain.resolved_font == marked.resolved_font); /* One size, weight and baseline. */
        CHECK(pairs[i][0] == 'o' || abs((int)plain.adv_w - (int)marked.adv_w) <= 1);
        if (i < 2) CHECK(plain.box_h + plain.ofs_y == marked.box_h + marked.ofs_y); /* The x-height. */
        if (pairs[i][0] == 'D') CHECK(plain.box_h == marked.box_h && plain.ofs_y == marked.ofs_y);
        CHECK(marked.box_h + marked.ofs_y <= font->line_height - font->base_line); /* The line holds the accents. */
    }
}

static void test_content_font(void)
{
    const nn_tokens_t *profiles[] = { &nn_tokens_dark_7in, &nn_tokens_dark_4in3 };
    for (size_t p = 0; p < 2; p++) {
        const nn_tokens_t *t = profiles[p];
        const struct { int32_t size; uint16_t weight; } styles[] = {
            { t->type_caption_size, t->font_weight_regular }, { t->type_caption_size, t->font_weight_medium },
            { t->type_body_size, t->font_weight_medium }, { t->type_title_size, t->font_weight_semibold },
            { t->badge_font_size, t->badge_font_weight }, { t->chips_font_size, t->chips_font_weight },
            { t->button_font_size, t->button_font_weight }, { t->segmented_font_size, t->segmented_font_weight },
            { t->media_action_font_size, t->media_action_font_weight }, { t->list_item_title_size, t->font_weight_regular },
            { t->empty_state_title_size, t->font_weight_semibold }, { t->empty_state_body_size, t->font_weight_regular },
            { t->input_font_size, t->font_weight_regular },
        };
        for (size_t i = 0; i < sizeof(styles) / sizeof(*styles); i++) {
            const lv_font_t *font = nn_content_font(styles[i].size, styles[i].weight);
            CHECK(font == nn_content_font(styles[i].size, styles[i].weight));
            check_letters(font);
            lv_font_glyph_dsc_t capital = {0}, symbol = {0};
            CHECK(lv_font_get_glyph_dsc(font, &symbol, 0xF00C, 0) && !symbol.is_placeholder); /* LV_SYMBOL_OK */
            lv_font_get_glyph_dsc(font, &capital, 'A', 0);
            const int32_t baseline = font->line_height - font->base_line + nn_content_font_center_shift(font);
            const int32_t above = baseline - capital.ofs_y - capital.box_h, below = font->line_height - baseline + capital.ofs_y;
            CHECK(abs(above - below) <= 2);
        }
    }
    puts("ok   F21 content font: plain and accented letters of every text style have one face, in both profiles");
}

/* The app may come and go for ever: only the first round allocates the shared tables. */
static void test_tables_kept(void)
{
    size_t used[3];
    for (int round = 0; round < 3; round++) {
        nn_ui_init(&nn_tokens_light_4in3);
        nn_ui_init(&nn_tokens_dark_4in3);
        nn_media_app_t *app = watching(fill_list(&old_list, "Old", 0), 0);
        nn_player_lvgl_show(nn_media_app_player(app), NN_PLAYER_OVERLAY_CHANNELS);
        advance(100);
        nn_player_lvgl_show(nn_media_app_player(app), NN_PLAYER_OVERLAY_VOLUME);
        advance(100);
        nn_media_app_destroy(app);
        advance(100);
        lv_mem_monitor_t memory;
        lv_mem_monitor(&memory);
        used[round] = memory.used_cnt; /* Allocations. Their padding differs by a few bytes. */
    }
    CHECK(used[1] == used[0] && used[2] == used[0]);
}

static lv_style_t *spare;
static unsigned spare_builds;
static void spare_styles(const nn_tokens_t *t)
{
    spare = nn_style_table(spare, 20 * sizeof(*spare), 20);
    spare_builds++;
    if (!nn_style_table_blank(spare)) lv_style_set_radius(spare + 19, t->radius_md);
}

/* Without memory for a table or a face a widget is plain, and the next one tries again. */
/* Its table has memory, but its font has not. */
static const lv_font_t *spare_font;
static unsigned font_builds;
static lv_style_t *font_table;
static void count_restyle(lv_event_t *event) { ++*(unsigned *)lv_event_get_user_data(event); }
static void font_styles(const nn_tokens_t *t)
{
    font_table = nn_style_table(font_table, sizeof(*font_table), 1);
    spare_font = nn_content_font(14, 600);
    font_builds++;
    if (nn_style_table_blank(font_table)) return;
    lv_style_set_radius(font_table, t->radius_md);
}

static void test_short_memory(void)
{
    enum { LARGEST = 4096, SMALLEST = 8, BLOCKS = 20000, SIZE = 14 /* No other part asks for it. */ };
    static void *blocks[BLOCKS];
    size_t count = 0;
    font_table = lv_malloc_zeroed(sizeof(*font_table)); /* Before memory runs out. */
    lv_style_init(font_table);
    for (size_t size = LARGEST; size >= SMALLEST; size /= 2)
        while (count < BLOCKS && (blocks[count] = lv_malloc(size)) != NULL) count++;
    CHECK(count < BLOCKS); /* Not a byte is left. */
    nn_ui_register_styles(spare_styles);
    CHECK(spare_builds == 1 && nn_style_table_blank(spare) && nn_content_font(SIZE, 600) == nn_content_font(SIZE, 600));
    const lv_font_t *letters = nn_content_font(SIZE, 600); /* Without the symbols of the host. */
    nn_ui_register_styles(font_styles);
    nn_ui_register_styles(font_styles);
    CHECK(font_builds == 2 && spare_font == letters);
    /* A table in use follows the theme, although its font is still missing. */
    nn_ui_set_tokens(&nn_tokens_light_4in3);
    CHECK(font_builds == 3 && spare_font == letters);
    while (count) lv_free(blocks[--count]);
    lv_obj_t *live = lv_obj_create(lv_screen_active());
    lv_obj_add_style(live, font_table, 0);
    unsigned restyled = 0;
    lv_obj_add_event_cb(live, count_restyle, LV_EVENT_STYLE_CHANGED, &restyled);

    lv_obj_t *obj = lv_obj_create(lv_screen_active());
    const int32_t radius = lv_obj_get_style_radius(obj, 0);
    lv_obj_add_style(obj, spare + 19, 0); /* Of a widget made without memory. */
    CHECK(lv_obj_get_style_radius(obj, 0) == radius);
    lv_obj_delete(obj);

    nn_ui_register_styles(spare_styles);
    nn_ui_register_styles(spare_styles); /* Built once now. */
    CHECK(spare_builds == 3 && !nn_style_table_blank(spare));
    restyled = 0;
    nn_ui_register_styles(font_styles);
    nn_ui_register_styles(font_styles);
    CHECK(font_builds == 4 && spare_font != letters && spare_font->fallback);
    CHECK(restyled > 0); /* The styles that it wears were built anew. */
    lv_obj_delete(live);
    lv_style_value_t value;
    CHECK(lv_style_get_prop(spare + 19, LV_STYLE_RADIUS, &value) == LV_STYLE_RES_FOUND);
    const lv_style_t *table = spare;
    nn_ui_set_tokens(&nn_tokens_light_4in3);
    CHECK(spare_builds == 4 && spare == table);
    puts("ok   F21 shared tables: allocated once, kept over themes and rounds, plain look without memory");
}

int main(void)
{
    times = nn_player_lvgl_timing(&nn_tokens_dark_4in3);
    test_model();
    test_tv_model();
    test_video_model();
    test_guide();
    test_lvgl();
    test_plane();
    test_assistant();
    test_quick_controls();
    test_drawer();
    test_more();
    test_list();
    test_refused_list();
    test_hidden_state();
    test_other_catalog();
    test_opening_picture();
    test_reused_picture();
    puts("ok   F21 lifetimes: refused and accepted lists, hidden state, another catalog, opening and reused pictures");
    test_media_lifetime();
    test_media_video();
    test_press();
    test_scroll();
    test_caro();
    test_game();
    test_kept_popover();
    test_long_texts();
    test_late_title();
    puts("ok   F21 reports in place: open popover, long texts and a late list");
    test_content_font();
    test_tables_kept();
    test_short_memory();
    return 0;
}
