/* A tap survives whatever the host reports between press and release, and the report shows afterwards. */
#include "test_player.h"
#include "nn_empty_state.h"
#include "../app/nn_chat_internal.h"
#include "../modules/player/nn_player_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL press:%d %s\n", __LINE__, #expr); exit(1); } } while (0)

enum { ITEMS = 6, EXIT_MS = 1000 };

static struct {
    nn_player_intent_kind_t kind;
    char id[24], topic[24];
    unsigned count;
} sent;
static lv_point_t down_at;

static void keep(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    sent.kind = intent->kind;
    lv_strlcpy(sent.id, intent->id ? intent->id : "", sizeof(sent.id));
    sent.count++;
}

static void keep_topic(void *ctx, nn_media_app_t *app, const char *topic)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    lv_strlcpy(sent.topic, topic, sizeof(sent.topic));
}

static void count_delete(lv_event_t *event) { ++*(unsigned *)lv_event_get_user_data(event); }

static void press(lv_obj_t *obj)
{
    lv_area_t area;
    lv_obj_update_layout(obj);
    lv_obj_get_coords(obj, &area);
    down_at = (lv_point_t){ (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2 };
    memset(&sent, 0, sizeof(sent));
    test_finger(down_at.x, down_at.y, true);
    CHECK(lv_obj_has_state(obj, LV_STATE_PRESSED));
}

static void lift(void) { test_finger(down_at.x, down_at.y, false); }

static lv_indev_t *finger(void)
{
    lv_display_t *display;
    lv_indev_t *input;
    display = test_plane_open(&input);
    lv_indev_set_display(input, lv_display_get_default());
    lv_display_delete(display);
    return input;
}

/* ---- Assistant ---- */

static nn_hal_wall_time_t no_clock(void *context)
{
    LV_UNUSED(context);
    return (nn_hal_wall_time_t){0};
}

static void weather(nn_chat_app_t *chat, int temperature)
{
    nn_chat_event_t event = { .kind = NN_CHAT_WEATHER };
    event.data.weather.state = NN_CHAT_FRESH;
    event.data.weather.current = temperature;
    nn_chat_app_event(chat, &event, lv_tick_get());
    nn_chat_app_poll(chat, lv_tick_get());
}

static void check_home(void)
{
    const nn_hal_t hal = { .wall_clock = no_clock };
    const nn_chat_config_t config = { .request_ms = 1000 };
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    nn_chat_app_t *chat = nn_chat_app_create(screen, &hal, &config);
    nn_chat_app_poll(chat, lv_tick_get());

    /* The Apps button opens the apps, although the weather came in between. */
    lv_obj_t *apps = lv_obj_get_child(chat->footer, -1);
    if (!lv_obj_check_type(apps, &lv_button_class)) apps = lv_obj_get_child(chat->footer, -2); /* The marks. */
    unsigned deleted = 0;
    lv_obj_add_event_cb(apps, count_delete, LV_EVENT_DELETE, &deleted);
    press(apps);
    weather(chat, 210);
    CHECK(!deleted && chat->dirty);
    lift();
    CHECK(chat->model.launcher && !deleted);
    nn_chat_app_poll(chat, lv_tick_get());
    CHECK(deleted == 1 && !chat->dirty);
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_BACK }, lv_tick_get());
    nn_chat_app_poll(chat, lv_tick_get());

    /* A press that does nothing: the update shows right after it. */
    deleted = 0;
    lv_obj_add_event_cb(chat->footer, count_delete, LV_EVENT_DELETE, &deleted);
    down_at = (lv_point_t){ 400, 200 };
    test_finger(down_at.x, down_at.y, true);
    weather(chat, 230);
    CHECK(!deleted);
    lift();
    nn_chat_app_poll(chat, lv_tick_get());
    CHECK(deleted == 1);

    /* A finger that never lifts holds only for a while, and later updates not at all. */
    deleted = 0;
    lv_obj_add_event_cb(chat->footer, count_delete, LV_EVENT_DELETE, &deleted);
    test_finger(down_at.x, down_at.y, true);
    weather(chat, 250);
    test_advance(NN_PRESS_HOLD_MS - 200);
    nn_chat_app_poll(chat, lv_tick_get());
    CHECK(!deleted);
    test_advance(400);
    nn_chat_app_poll(chat, lv_tick_get());
    CHECK(deleted == 1);
    lv_obj_add_event_cb(chat->footer, count_delete, LV_EVENT_DELETE, &deleted);
    weather(chat, 270);
    CHECK(deleted == 2);
    lift();
    nn_chat_app_poll(chat, lv_tick_get());
    lv_screen_load(lv_obj_create(NULL));
    lv_obj_delete(screen);
}

/* ---- Media lists ---- */

static nn_model_video_item_t videos[2][ITEMS];
static nn_model_channel_t channels[2][ITEMS];
static char names[ITEMS][8];

/* The second list has the first one in reverse, without its first item. */
static void fill_lists(void)
{
    for (int i = 0; i < ITEMS; i++) lv_snprintf(names[i], sizeof(names[i]), "item-%d", i);
    for (int list = 0; list < 2; list++) for (int i = 0; i < ITEMS; i++) {
        const char *name = names[list ? ITEMS - 1 - i : i];
        videos[list][i] = (nn_model_video_item_t){ .id = name, .title = name, .channel = "Channel", .live = list == 1 };
        channels[list][i] = (nn_model_channel_t){ .id = name, .name = name, .number = (uint64_t)i + 1,
            .group = list ? "sport" : "news" };
    }
}

static bool offer(nn_media_app_t *app, nn_model_media_kind_t kind, int list)
{
    const size_t count = list ? ITEMS - 1 : ITEMS;
    return nn_media_app_catalog(app, kind, NN_MEDIA_CATALOG_READY, &(nn_model_video_feed_t){ videos[list], count },
                                &(nn_model_channel_catalog_t){ .channels = channels[list], .channels_count = count });
}

static void check_card(nn_media_app_t *app, nn_model_media_kind_t kind)
{
    nn_media_app_show(app, kind);
    CHECK(offer(app, kind, 0));
    lv_obj_t *card = lv_obj_get_child(nn_media_app_results(app), 1);
    unsigned deleted = 0;
    lv_obj_add_event_cb(card, count_delete, LV_EVENT_DELETE, &deleted);
    press(card);
    CHECK(offer(app, kind, 1));
    CHECK(!deleted && lv_obj_get_index(card) == ITEMS - 2);
    CHECK(lv_obj_get_child_count(nn_media_app_results(app)) == ITEMS - 1);
    test_advance(100);
    lift();
    CHECK(sent.kind == NN_MEDIA_OPEN && !strcmp(sent.id, names[1]));
    nn_player_lvgl_abort(nn_media_app_player(app));

    /* A video that is gone takes its card along. */
    CHECK(offer(app, kind, 0));
    press(lv_obj_get_child(nn_media_app_results(app), 0));
    CHECK(offer(app, kind, 1));
    test_advance(100);
    lift();
    CHECK(!sent.count);
}

static void check_topics(nn_media_app_t *app)
{
    static const nn_model_video_topic_t topics[] = { { "sport", "Sport" }, { "news", "News" } };
    nn_media_app_set_topics(app, &(nn_model_video_topics_t){ topics + 1, 1 });
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    CHECK(offer(app, NN_MODEL_MEDIA_KIND_YT, 0));
    lv_obj_t *chips = lv_obj_get_parent(nn_media_app_results(app));
    chips = lv_obj_get_child(chips, lv_obj_get_index(nn_media_app_results(app)) - 1);
    lv_obj_t *news = lv_obj_get_child(chips, 2);
    press(news);
    nn_media_app_set_topics(app, &(nn_model_video_topics_t){ topics, 2 });
    CHECK(lv_obj_get_child(chips, 3) == news && lv_obj_get_child_count(chips) == 4);
    lift();
    CHECK(!strcmp(sent.topic, "news") && lv_obj_has_state(news, LV_STATE_CHECKED));
    nn_media_app_set_topics(app, NULL);
    CHECK(lv_obj_get_child_count(chips) == 2);
}

static void check_retry(nn_media_app_t *app)
{
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    for (int i = 0; i < 2; i++) {
        nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_YT, NN_MEDIA_CATALOG_ERROR, NULL, NULL);
        lv_obj_t *status = lv_obj_get_child(nn_media_app_results(app), 0);
        if (!i) press(nn_empty_state_action(status));
    }
    strcpy(sent.topic, "none");
    lift();
    CHECK(!*sent.topic && nn_media_app_info(app).catalog == NN_MEDIA_CATALOG_LOADING);
}

/* ---- Player ---- */

static void check_player(nn_media_app_t *app)
{
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    CHECK(offer(app, NN_MODEL_MEDIA_KIND_YT, 0) && nn_media_app_open(app, 0));
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    nn_model_player_report_t report = { .kind = NN_MODEL_MEDIA_KIND_YT, .id = names[0], .has_duration_ms = true,
        .duration_ms = 600000, .state = NN_MODEL_PLAYER_STATE_PLAYING };
    nn_media_app_report(app, &report);
    nn_media_app_set_video(app, &(nn_model_video_state_t){ .previous = true, .next = true });
    test_advance(EXIT_MS);

    /* The state changes under the finger. */
    press(ui->next);
    report.state = NN_MODEL_PLAYER_STATE_PAUSED;
    nn_media_app_report(app, &report);
    nn_media_app_notice(app, &(nn_model_media_notice_t){ .kind = NN_MODEL_MEDIA_NOTICE_KIND_RESUMED });
    test_advance(100);
    CHECK(ui->late && !ui->notice_line);
    lift();
    CHECK(sent.count == 1 && sent.kind == NN_MEDIA_VIDEO_STEP);
    CHECK(!ui->late && ui->notice_line);

    /* The bars would hide during a long press. */
    report.state = NN_MODEL_PLAYER_STATE_PLAYING;
    nn_media_app_report(app, &report);
    nn_player_lvgl_action(ui, NN_PLAYER_INTERACT, 0);
    press(ui->next);
    test_advance(nn_player_lvgl_timing(nn_ui_tokens()).controls + 200);
    CHECK(ui->late && ui->next && !ui->model.controls_visible);
    lift();
    CHECK(sent.count == 1 && sent.kind == NN_MEDIA_VIDEO_STEP && ui->model.controls_visible && ui->next);

    /* Another title under the finger, then a notice of another kind, which must not write into the old one. */
    nn_media_app_notice(app, &(nn_model_media_notice_t){ .kind = NN_MODEL_MEDIA_NOTICE_KIND_NEXT, .has_title = true,
        .title = "One", .seconds = 5 });
    press(lv_obj_get_child(lv_obj_get_parent(lv_obj_get_parent(ui->notice_line)), 1));
    nn_media_app_notice(app, &(nn_model_media_notice_t){ .kind = NN_MODEL_MEDIA_NOTICE_KIND_NEXT, .has_title = true,
        .title = "Two", .seconds = 4 });
    CHECK(ui->late && strstr(lv_label_get_text(ui->notice_line), "4"));
    lift();
    CHECK(sent.count == 1 && sent.kind == NN_MEDIA_CANCEL_NEXT);
    test_advance(100);

    /* A long drag on the position keeps its seek, although a notice comes in between. */
    lv_obj_t *slider = ui->slider;
    unsigned deleted = 0;
    lv_obj_add_event_cb(slider, count_delete, LV_EVENT_DELETE, &deleted);
    press(slider);
    nn_media_app_notice(app, &(nn_model_media_notice_t){ .kind = NN_MODEL_MEDIA_NOTICE_KIND_STILL_WATCHING, .seconds = 9 });
    test_advance(NN_PRESS_HOLD_MS + 500);
    nn_media_app_notice(app, NULL);
    CHECK(!deleted);
    lift();
    CHECK(sent.count == 1 && sent.kind == NN_MEDIA_SEEK && deleted == 1);
    report.state = NN_MODEL_PLAYER_STATE_PLAYING;
    nn_media_app_report(app, &report);
    test_advance(100);

    /* But it does not move the next video. */
    slider = ui->slider;
    deleted = 0;
    lv_obj_add_event_cb(slider, count_delete, LV_EVENT_DELETE, &deleted);
    press(slider);
    CHECK(nn_media_app_switch(app, videos[0] + 1));
    CHECK(deleted == 1);
    lift();
    CHECK(!sent.count);
    nn_player_lvgl_abort(ui);
}

/* The host changes the video, and gives the list up, while it handles the choice from that list. */
static nn_model_video_item_t borrowed[2];
static char borrowed_ids[2][8];
static void switch_at_once(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    keep(ctx, app, intent);
    if (intent->kind != NN_MEDIA_PLAY) return;
    CHECK(nn_media_app_switch(app, borrowed));
    memset(borrowed_ids, 'x', sizeof(borrowed_ids));
    memset(borrowed, 0, sizeof(borrowed));
    CHECK(!strcmp(intent->id, "next-0"));
}

static void check_choice(void)
{
    const nn_media_config_t config = { .reduced_motion = true, .send = switch_at_once };
    nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    CHECK(offer(app, NN_MODEL_MEDIA_KIND_YT, 0) && nn_media_app_open(app, 0));
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    nn_media_app_report(app, &(nn_model_player_report_t){ .kind = NN_MODEL_MEDIA_KIND_YT, .id = names[0],
        .state = NN_MODEL_PLAYER_STATE_PLAYING });
    for (int i = 0; i < 2; i++) {
        lv_snprintf(borrowed_ids[i], sizeof(borrowed_ids[i]), "next-%d", i);
        borrowed[i] = (nn_model_video_item_t){ .id = borrowed_ids[i], .title = "Next" };
    }
    nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_NEXT);

    /* The same video again gives the list up, and the open drawer asks for another. */
    CHECK(nn_media_app_next(app, names[0], NN_MEDIA_CATALOG_READY, &(nn_model_video_feed_t){ borrowed, 2 }));
    sent.count = 0;
    CHECK(nn_media_app_switch(app, videos[0]));
    CHECK(!ui->next_videos.items && sent.count == 1 && sent.kind == NN_MEDIA_NEXT_LIST && !strcmp(sent.id, names[0]));

    CHECK(nn_media_app_next(app, names[0], NN_MEDIA_CATALOG_READY, &(nn_model_video_feed_t){ borrowed, 2 }));
    test_advance(100);
    press(lv_obj_get_child(nn_channel_drawer_list(ui->drawer), 1));
    lift();
    CHECK(sent.kind == NN_MEDIA_PLAY && !strcmp(ui->model.report.id, "next-0") && !ui->next_videos.items);
    nn_media_app_destroy(app);
}

/* A refresh that gives the pressed row another item makes the tap choose nothing. */
static void check_row(nn_media_app_t *app, nn_model_media_kind_t kind)
{
    nn_media_app_show(app, kind);
    CHECK(offer(app, kind, 0) && nn_media_app_open(app, 0));
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    nn_media_app_report(app, &(nn_model_player_report_t){ .kind = kind, .id = names[0],
        .state = NN_MODEL_PLAYER_STATE_PLAYING });
    test_advance(EXIT_MS);
    const bool tv = kind == NN_MODEL_MEDIA_KIND_TV;
    for (int list = 0; list < 2; list++) { /* The same list again, then another. */
        const nn_model_video_feed_t feed[2] = { { videos[0], ITEMS }, { videos[1], ITEMS } };
        if (tv) CHECK(offer(app, kind, 0));
        else CHECK(nn_media_app_next(app, names[0], NN_MEDIA_CATALOG_READY, feed));
        nn_player_lvgl_show(ui, tv ? NN_PLAYER_OVERLAY_CHANNELS : NN_PLAYER_OVERLAY_NEXT);
        test_advance(EXIT_MS);
        press(lv_obj_get_child(nn_channel_drawer_list(ui->drawer), 2)); /* After the spacer: the second row. */
        if (tv) CHECK(offer(app, kind, list));
        else CHECK(nn_media_app_next(app, names[0], NN_MEDIA_CATALOG_READY, feed + list));
        lift();
        if (list) CHECK(!sent.count);
        else CHECK(sent.count && sent.kind == (tv ? NN_MEDIA_TUNE : NN_MEDIA_PLAY) && !strcmp(sent.id, names[1]));
        nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_NONE);
        test_advance(100);
    }
    nn_player_lvgl_abort(ui);
    nn_media_app_hide(app);
}

/* A ready answer without a list takes the old one away, whatever was there. */
static void check_no_list(nn_media_app_t *app)
{
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    CHECK(offer(app, NN_MODEL_MEDIA_KIND_TV, 0));
    lv_obj_t *tile = lv_obj_get_child(nn_media_app_results(app), 1);
    unsigned deleted = 0;
    lv_obj_add_event_cb(tile, count_delete, LV_EVENT_DELETE, &deleted);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, NULL, NULL));
    CHECK(deleted == 1);
    nn_media_app_hide(app);
}

static void check_schedule(nn_media_app_t *app)
{
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_TV);
    CHECK(offer(app, NN_MODEL_MEDIA_KIND_TV, 0) && nn_media_app_open(app, 0));
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    nn_media_app_report(app, &(nn_model_player_report_t){ .kind = NN_MODEL_MEDIA_KIND_TV, .id = names[0],
        .state = NN_MODEL_PLAYER_STATE_PLAYING });
    test_advance(EXIT_MS);
    const nn_model_tv_programme_t film = { .title = "Film", .start_s = 3600 };
    const nn_model_tv_schedule_t schedule = { .id = names[0], .items = &film, .items_count = 1 };
    for (int back = 0; back < 2; back++) {
        nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_SCHEDULE);
        lv_obj_t *popover = ui->popover;
        press(back ? lv_obj_get_child(lv_obj_get_child(popover, 0), 0) : popover);
        nn_media_app_schedule(app, names[0], NN_MEDIA_CATALOG_READY, &schedule);
        CHECK(ui->schedule_late && ui->popover == popover);
        lift();
        CHECK(!ui->schedule_late && ui->model.overlay == (back ? NN_PLAYER_OVERLAY_MORE : NN_PLAYER_OVERLAY_SCHEDULE));
        if (!back) CHECK(lv_obj_has_flag(lv_obj_get_child(ui->popover, 1), LV_OBJ_FLAG_SCROLLABLE)); /* The list. */
        nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_NONE);
    }
    nn_media_app_hide(app);
}

void test_press(void)
{
    lv_indev_t *input = finger();
    fill_lists();
    check_home();
    const nn_media_config_t config = { .reduced_motion = true, .send = keep, .load_topic = keep_topic };
    nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
    check_card(app, NN_MODEL_MEDIA_KIND_YT);
    check_card(app, NN_MODEL_MEDIA_KIND_TV);
    check_topics(app);
    check_retry(app);
    check_player(app);
    check_schedule(app);
    check_choice();
    check_row(app, NN_MODEL_MEDIA_KIND_YT);
    check_row(app, NN_MODEL_MEDIA_KIND_TV);
    check_no_list(app);
    nn_media_app_destroy(app);
    lv_indev_delete(input);
    puts("ok   taps outlive reports: Home, lists, topics, Retry, player, notice and schedule, with a bounded hold");
}
