#include "nn_media_app.h"
#include "nn_media_card.h"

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

static uint32_t tick_ms;

static uint32_t tick(void) { return tick_ms; }

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    LV_UNUSED(area);
    LV_UNUSED(pixels);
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
    lv_obj_t *clear = lv_obj_get_child(header, -1);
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
    CHECK(lv_obj_get_child_count(controls) == 3); /* Top, Pause and Seek. */
    lv_obj_t *parts[3];
    unsigned deleted = 0;
    for (unsigned i = 0; i < 3; i++) {
        parts[i] = lv_obj_get_child(controls, (int32_t)i);
        lv_obj_add_event_cb(parts[i], count_delete, LV_EVENT_DELETE, &deleted);
    }
    lv_obj_update_layout(root);
    CHECK(lv_obj_get_height(parts[0]) <= nn_tokens_dark_4in3.control_height_sm);
    CHECK(lv_obj_get_height(parts[2]) <= nn_tokens_dark_4in3.control_height_sm);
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

int main(void)
{
    times = nn_player_lvgl_timing(&nn_tokens_dark_4in3);
    test_model();
    test_lvgl();
    return 0;
}
