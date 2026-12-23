/* A drag scrolls a list from wherever it starts: between rows, between columns and beside the last card. */
#include "test_player.h"
#include "../app/nn_chat_internal.h"
#include "../modules/player/nn_player_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL scroll:%d %s\n", line, #expr); exit(1); } } while (0)

enum { ITEMS = 37, PROGRAMMES = 12, TOPICS = 6, TRAVEL = 80, STEPS = 4 }; /* 37 leaves one card in the last row. */

static unsigned sent, failures;
static void count_intent(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    if (intent->kind == NN_MEDIA_OPEN || intent->kind == NN_MEDIA_TUNE || intent->kind == NN_MEDIA_PLAY) sent++;
}
static void load_topic(void *ctx, nn_media_app_t *app, const char *topic)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    LV_UNUSED(topic);
}

static lv_area_t area_of(const lv_obj_t *obj)
{
    lv_area_t area;
    lv_obj_update_layout(obj);
    lv_obj_get_coords(obj, &area);
    return area;
}

/* Drags from a place inside of the list where no child is, and checks that the list came along and chose nothing. */
static void drag(lv_obj_t *list, int32_t x, int32_t y, int32_t dx, int32_t dy, bool on_child, int line)
{
    const lv_area_t view = area_of(list);
    CHECK(x >= view.x1 && x <= view.x2 && y >= view.y1 && y <= view.y2);
    for (uint32_t i = 0; !on_child && i < lv_obj_get_child_count(list); i++) {
        const lv_area_t child = area_of(lv_obj_get_child(list, (int32_t)i));
        CHECK(lv_area_get_width(&child) < 2 || x < child.x1 || x > child.x2 || y < child.y1 || y > child.y2);
    }
    const int32_t left = lv_obj_get_scroll_x(list), top = lv_obj_get_scroll_y(list);
    sent = 0;
    for (int i = 0; i <= STEPS; i++) test_finger(x + dx * i / STEPS, y + dy * i / STEPS, true);
    test_finger(x + dx, y + dy, false);
    const int32_t moved = dx ? left - lv_obj_get_scroll_x(list) : top - lv_obj_get_scroll_y(list);
    if ((dx + dy > 0) != (moved > 0) || LV_ABS(moved) < TRAVEL / 2) {
        fprintf(stderr, "FAIL scroll:%d a drag of %d moved the list by %d\n", line, (int)(dx + dy), (int)moved);
        failures++;
    }
    CHECK(!sent);
}
#define DRAG(list, x, y, dx, dy) drag(list, x, y, dx, dy, false, __LINE__)
#define DRAG_CHILD(list, x, y, dx, dy) drag(list, x, y, dx, dy, true, __LINE__)
#undef CHECK
#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL scroll:%d %s\n", __LINE__, #expr); exit(1); } } while (0)

static char ids[ITEMS][8];
static nn_model_video_item_t videos[ITEMS];
static nn_model_channel_t channels[ITEMS];

static void fill(void)
{
    for (int i = 0; i < ITEMS; i++) {
        lv_snprintf(ids[i], sizeof(ids[i]), "id-%d", i);
        videos[i] = (nn_model_video_item_t){ .id = ids[i], .title = "Video", .channel = "Channel", .live = true };
        channels[i] = (nn_model_channel_t){ .id = ids[i], .name = "Channel", .number = (uint64_t)i + 1, .group = "news" };
    }
}

static void check_grid(lv_obj_t *list)
{
    const lv_area_t first = area_of(lv_obj_get_child(list, 0)), second = area_of(lv_obj_get_child(list, 1));
    uint32_t next = 1;
    while (area_of(lv_obj_get_child(list, (int32_t)next)).y1 <= first.y2) next++;
    CHECK(next > 1 && second.x1 > first.x2 + 1);
    const int32_t between = (first.y2 + area_of(lv_obj_get_child(list, (int32_t)next)).y1) / 2;
    const int32_t column = (first.x2 + second.x1) / 2;
    DRAG(list, (first.x1 + first.x2) / 2, between, 0, -TRAVEL);
    lv_obj_scroll_to_y(list, 0, LV_ANIM_OFF);
    DRAG(list, column, between, 0, -TRAVEL);
    lv_obj_scroll_to_y(list, 0, LV_ANIM_OFF);
    DRAG(list, column, (first.y1 + first.y2) / 2, 0, -TRAVEL);
    lv_obj_scroll_to_view(lv_obj_get_child(list, ITEMS - 1), LV_ANIM_OFF);
    const lv_area_t last = area_of(lv_obj_get_child(list, ITEMS - 1));
    CHECK(last.x1 == first.x1);
    DRAG(list, last.x2 + (second.x1 - first.x2) + 40, (last.y1 + last.y2) / 2, 0, TRAVEL);
}

static void check_chips(lv_obj_t *chips)
{
    lv_obj_scroll_to_x(chips, 0, LV_ANIM_OFF);
    const lv_area_t first = area_of(lv_obj_get_child(chips, 0)), second = area_of(lv_obj_get_child(chips, 1));
    CHECK(second.x1 > first.x2 + 1);
    DRAG(chips, (first.x2 + second.x1) / 2, (first.y1 + first.y2) / 2, -TRAVEL, 0);
}

static void check_media(nn_media_app_t *app, nn_model_media_kind_t kind)
{
    const bool tv = kind == NN_MODEL_MEDIA_KIND_TV;
    const nn_model_video_feed_t feed = { videos, ITEMS };
    nn_media_app_show(app, kind);
    CHECK(nn_media_app_catalog(app, kind, NN_MEDIA_CATALOG_READY, &feed,
                               &(nn_model_channel_catalog_t){ .channels = channels, .channels_count = ITEMS }));
    lv_obj_t *results = nn_media_app_results(app);
    check_grid(results);
    if (!tv) check_chips(lv_obj_get_child(lv_obj_get_parent(results), lv_obj_get_index(results) - 1));

    CHECK(nn_media_app_open(app, 0));
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    nn_media_app_report(app, &(nn_model_player_report_t){ .kind = kind, .id = ids[0],
        .state = NN_MODEL_PLAYER_STATE_PLAYING });
    if (!tv) CHECK(nn_media_app_next(app, ids[0], NN_MEDIA_CATALOG_READY, &feed));
    test_advance(1000);
    nn_player_lvgl_show(ui, tv ? NN_PLAYER_OVERLAY_CHANNELS : NN_PLAYER_OVERLAY_NEXT);
    test_advance(1000);
    lv_obj_t *rows = nn_channel_drawer_list(ui->drawer);
    const lv_area_t view = area_of(rows);
    DRAG(rows, view.x1 + 1, (view.y1 + view.y2) / 2, 0, -TRAVEL); /* Beside the rows, which touch each other. */
    if (!tv) {
        nn_player_lvgl_abort(ui);
        return;
    }
    nn_model_tv_programme_t programmes[PROGRAMMES];
    for (int i = 0; i < PROGRAMMES; i++) programmes[i] = (nn_model_tv_programme_t){ .title = "Film", .start_s = 3600u * i };
    nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_SCHEDULE);
    nn_media_app_schedule(app, ids[0], NN_MEDIA_CATALOG_READY,
                          &(nn_model_tv_schedule_t){ .id = ids[0], .items = programmes, .items_count = PROGRAMMES });
    test_advance(100);
    lv_obj_t *list = lv_obj_get_child(ui->popover, 1);
    const lv_area_t programme = area_of(lv_obj_get_child(list, 1));
    DRAG_CHILD(list, (programme.x1 + programme.x2) / 2, (programme.y1 + programme.y2) / 2, 0, -TRAVEL);
    lv_obj_scroll_to_y(list, 0, LV_ANIM_OFF);
    const lv_area_t before = area_of(lv_obj_get_child(list, 0)), after = area_of(lv_obj_get_child(list, 1));
    DRAG(list, before.x1 + 20, (before.y2 + after.y1) / 2, 0, -TRAVEL);
    nn_media_app_hide(app);
}

static nn_hal_wall_time_t no_clock(void *context)
{
    LV_UNUSED(context);
    return (nn_hal_wall_time_t){0};
}

static void check_chat(void)
{
    const nn_hal_t hal = { .wall_clock = no_clock };
    const nn_chat_config_t config = { .request_ms = 1000 };
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    nn_chat_app_t *chat = nn_chat_app_create(screen, &hal, &config);
    nn_chat_event_t event = { .kind = NN_CHAT_NETWORK, .data.network = { NN_CHAT_CONNECTED, true, "Lab", "Lab" } };
    nn_chat_app_event(chat, &event, lv_tick_get());
    event = (nn_chat_event_t){ .kind = NN_CHAT_NAV, .data.route = NN_CHAT_CHAT };
    nn_chat_app_event(chat, &event, lv_tick_get());
    event = (nn_chat_event_t){ .kind = NN_CHAT_PHASE, .data.phase = { 1, 1, NN_CHAT_LISTENING } };
    nn_chat_app_event(chat, &event, lv_tick_get());
    for (uint32_t i = 1; i <= NN_CHAT_LINES; i++) {
        event = (nn_chat_event_t){ .kind = NN_CHAT_MESSAGE, .data.message = { 1, 1, i, 1, i % 2 == 0, true,
            "A long sentence that takes more than one line of the bubble, so that the history is longer than the page." } };
        nn_chat_app_event(chat, &event, lv_tick_get());
    }
    nn_chat_app_poll(chat, lv_tick_get());
    lv_obj_t *log = chat->log;
    CHECK(lv_obj_get_child_count(log) == NN_CHAT_LINES);
    lv_obj_scroll_to_y(log, 0, LV_ANIM_OFF);
    const lv_area_t first = area_of(lv_obj_get_child(log, 0)), second = area_of(lv_obj_get_child(log, 1));
    DRAG(log, LV_MAX(first.x1, second.x1) + 10, (first.y2 + second.y1) / 2, 0, -TRAVEL);
    lv_obj_scroll_to_y(log, 0, LV_ANIM_OFF);
    DRAG_CHILD(log, (first.x1 + first.x2) / 2, (first.y1 + first.y2) / 2, 0, -TRAVEL); /* On a bubble. */
    lv_screen_load(lv_obj_create(NULL));
    lv_obj_delete(screen);
}

void test_scroll(void)
{
    lv_display_t *display;
    lv_indev_t *input;
    display = test_plane_open(&input);
    lv_indev_set_display(input, lv_display_get_default());
    lv_display_delete(display);
    fill();
    check_chat();
    static const nn_model_video_topic_t topics[TOPICS] = {
        { "a", "A long topic one" }, { "b", "A long topic two" }, { "c", "A long topic three" },
        { "d", "A long topic four" }, { "e", "A long topic five" }, { "f", "A long topic six" } };
    const nn_media_config_t config = { .reduced_motion = true, .send = count_intent, .load_topic = load_topic };
    nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
    nn_media_app_set_topics(app, &(nn_model_video_topics_t){ topics, TOPICS });
    check_media(app, NN_MODEL_MEDIA_KIND_YT);
    check_media(app, NN_MODEL_MEDIA_KIND_TV);
    nn_media_app_destroy(app);
    lv_indev_delete(input);
    if (failures) exit(1);
    puts("ok   lists scroll from any gap: media grids, chips, drawers, schedule and chat history");
}
