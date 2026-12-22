#include "nn_media_app.h"
#include "nn_chat_app.h"
#include "nn_content_font.h"
#include "nn_dialog.h"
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

/* Firmware setup: the opening uses the panel, playback a transparent plane that the host blends over the video. */

enum { WIDTH = 800, HEIGHT = 480, BLOCKS = 8 };
static uint32_t plane_pixels[WIDTH * HEIGHT];
static unsigned plane_flushes, left_calls, sent_opens, sent_closes;

static void flush_plane(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    LV_UNUSED(area);
    LV_UNUSED(pixels);
    plane_flushes++;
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
    CHECK(lv_obj_check_type(lv_obj_get_child(nn_media_card_image(tile), 0), &lv_label_class));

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
    lv_obj_t *photo = lv_obj_get_child(nn_media_card_image(tile), 0);
    CHECK(lv_obj_check_type(photo, &lv_image_class));
    lv_obj_update_layout(photo);
    CHECK(lv_obj_get_width(photo) == width && lv_obj_get_height(photo) == height);

    lv_obj_update_layout(results);
    lv_obj_scroll_to_y(results, 120, LV_ANIM_OFF);
    CHECK(nn_media_app_info(app).scroll_y == 120 && nn_media_app_info(app).count == 16);
    CHECK(nn_media_app_info(app).first_visible == 0);
    lv_obj_scroll_to_y(results, lv_obj_get_height(tile) + nn_ui_tokens()->space_md * 2, LV_ANIM_OFF);
    CHECK(nn_media_app_info(app).first_visible == 4);
    lv_obj_scroll_to_y(results, 120, LV_ANIM_OFF);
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
    CHECK(lv_obj_get_child_count(nn_media_card_image(lv_obj_get_child(results, 5))) == 2); /* Last watched. */
    CHECK(lv_obj_get_child_count(nn_media_card_image(tile)) == 1);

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
    CHECK(!nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, &catalog));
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

static void test_content_font(void)
{
    const uint32_t stacked = 0x1EA4; /* A with circumflex and acute. */
    const int32_t sizes[] = { 18, 20, 22, 28 };
    for (size_t i = 0; i < sizeof(sizes) / sizeof(*sizes); i++) {
        const lv_font_t *font = nn_content_font(sizes[i], 600);
        CHECK(font == nn_content_font(sizes[i], 600));
        lv_font_glyph_dsc_t accented = {0}, plain = {0}, symbol = {0};
        CHECK(lv_font_get_glyph_dsc(font, &accented, stacked, 0) && !accented.is_placeholder);
        CHECK(lv_font_get_glyph_dsc(font, &plain, 'A', 0) && !plain.is_placeholder);
        CHECK(lv_font_get_glyph_dsc(font, &symbol, 0xF00C, 0) && !symbol.is_placeholder); /* LV_SYMBOL_OK */
        /* Same size: the letter below the accents matches the plain one, and the line box holds them all. */
        CHECK(accented.adv_w + 1 >= plain.adv_w && accented.adv_w <= plain.adv_w + 1);
        CHECK(accented.box_h + accented.ofs_y <= font->line_height - font->base_line);
        const int32_t baseline = font->line_height - font->base_line + nn_content_font_center_shift(font);
        const int32_t above = baseline - plain.ofs_y - plain.box_h, below = font->line_height - baseline + plain.ofs_y;
        CHECK(abs(above - below) <= 2);
    }
    puts("ok   F21 content font: Vietnamese letters keep the size of 18, 20, 22 and 28 px text");
}

int main(void)
{
    times = nn_player_lvgl_timing(&nn_tokens_dark_4in3);
    test_model();
    test_lvgl();
    test_plane();
    test_assistant();
    test_quick_controls();
    test_content_font();
    return 0;
}
