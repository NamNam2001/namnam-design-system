/* The controls, notices and next videos of a YouTube video, over a plane and driven by touch. */
#include "test_player.h"
#include "../modules/player/nn_player_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL F21 video:%d %s\n", __LINE__, #expr); exit(1); } } while (0)

enum { VIDEOS = 40, MIDDLE_X = 400, MIDDLE_Y = 204, BACK_X = 280, FORWARD_X = 520, PICTURE_X = 60, PICTURE_Y = 200 };

static struct {
    nn_player_intent_t intent;
    char id[24]; /* Intents are borrowed for the callback only. */
    unsigned count;
} sent;

static void keep(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    sent.intent = *intent;
    lv_strlcpy(sent.id, intent->id ? intent->id : "", sizeof(sent.id));
    sent.count++;
}

static void check_sent(nn_player_intent_kind_t kind, unsigned count)
{
    CHECK(sent.count == count && (!count || sent.intent.kind == kind));
    sent.count = 0;
}

static const char *words(lv_obj_t *label) { return lv_label_get_text(label); }

static void tap_middle(int32_t x) { test_tap_at(x, MIDDLE_Y); }

static void check_steps(nn_player_lvgl_t *ui)
{
    tap_middle(MIDDLE_X);
    check_sent(NN_MEDIA_TOGGLE_PAUSE, 1);
    tap_middle(FORWARD_X);
    check_sent(NN_MEDIA_SEEK_REL, 1);
    CHECK(sent.intent.delta == 10000 && nn_player_lvgl_model(ui)->label == 10);
    tap_middle(FORWARD_X);
    check_sent(NN_MEDIA_SEEK_REL, 1);
    CHECK(sent.intent.delta == 10000 && nn_player_lvgl_model(ui)->label == 20);
    tap_middle(BACK_X);
    check_sent(NN_MEDIA_SEEK_REL, 1);
    CHECK(sent.intent.delta == -10000 && nn_player_lvgl_model(ui)->label == -10);
    test_advance(1500);
}

/* Reports about the queue change the buttons where they are. */
static void check_queue(nn_media_app_t *app, nn_player_lvgl_t *ui)
{
    lv_obj_t *const previous = ui->previous, *const autoplay = ui->autoplay;
    CHECK(previous && lv_obj_has_state(previous, LV_STATE_DISABLED) && lv_obj_has_state(ui->next, LV_STATE_DISABLED));
    test_tap(previous);
    CHECK(sent.count == 0);
    test_tap(autoplay);
    check_sent(NN_MEDIA_AUTOPLAY, 1);
    CHECK(sent.intent.value == 1 && !lv_obj_has_state(autoplay, LV_STATE_CHECKED)); /* Only a report switches it. */
    nn_media_app_set_video(app, &(nn_model_video_state_t){ .autoplay = true, .previous = true, .next = true });
    CHECK(ui->previous == previous && !lv_obj_has_state(previous, LV_STATE_DISABLED));
    CHECK(ui->autoplay == autoplay && lv_obj_has_state(autoplay, LV_STATE_CHECKED));
    test_tap(autoplay);
    check_sent(NN_MEDIA_AUTOPLAY, 1);
    CHECK(sent.intent.value == 0);
    test_tap(previous);
    check_sent(NN_MEDIA_VIDEO_STEP, 1);
    CHECK(sent.intent.delta == -1);
    test_tap(ui->next);
    check_sent(NN_MEDIA_VIDEO_STEP, 1);
    CHECK(sent.intent.delta == 1);
}

static lv_obj_t *notice_button(const nn_player_lvgl_t *ui)
{
    return lv_obj_get_child(lv_obj_get_parent(lv_obj_get_parent(ui->notice_line)), 1);
}

static void check_notices(nn_media_app_t *app, nn_player_lvgl_t *ui)
{
    nn_media_app_notice(app, &(nn_model_media_notice_t){ .kind = NN_MODEL_MEDIA_NOTICE_KIND_RESUMED, .position_ms = 252000 });
    test_advance(100);
    CHECK(!strcmp(words(ui->notice_line), "Continues from 4:12") && test_check_blocks(ui) > 0);
    nn_media_app_notice(app, NULL);
    test_advance(100);
    CHECK(!ui->notice_line);

    /* The countdown writes into the same label, and a second costs one redraw. */
    nn_model_media_notice_t next = { .kind = NN_MODEL_MEDIA_NOTICE_KIND_NEXT, .has_title = true, .title = "The next one", .seconds = 9 };
    nn_media_app_notice(app, &next);
    test_advance(100);
    lv_obj_t *const line = ui->notice_line;
    CHECK(line && !strcmp(words(line), "Plays in 9 s") && test_check_blocks(ui) > 0);
    const unsigned before = test_plane_redraws();
    nn_media_app_notice(app, &next);
    test_advance(200);
    CHECK(test_plane_redraws() == before);
    next.seconds = 8;
    nn_media_app_notice(app, &next);
    test_advance(200);
    CHECK(ui->notice_line == line && !strcmp(words(line), "Plays in 8 s") && test_plane_redraws() == before + 1);
    test_tap_at(MIDDLE_X, MIDDLE_Y); /* The buttons in the middle have given way: this is the picture. */
    CHECK(sent.count == 0);
    if (!nn_player_lvgl_model(ui)->controls_visible) test_tap_at(PICTURE_X, PICTURE_Y);
    test_advance(400);
    test_tap(notice_button(ui));
    check_sent(NN_MEDIA_CANCEL_NEXT, 1);
    test_advance(100);
    CHECK(!ui->notice_line);

    nn_media_app_notice(app, &(nn_model_media_notice_t){ .kind = NN_MODEL_MEDIA_NOTICE_KIND_STILL_WATCHING });
    test_advance(100);
    CHECK(lv_obj_is_visible(notice_button(ui)) && lv_obj_has_flag(ui->notice_line, LV_OBJ_FLAG_HIDDEN));
    test_tap(notice_button(ui));
    check_sent(NN_MEDIA_STILL_WATCHING, 1);
    test_advance(100);
    CHECK(!ui->notice_line && test_check_blocks(ui) > 0);
}

/* The list arrives later, scrolls without a row for each video, and a choice closes it. */
static void check_drawer(nn_media_app_t *app, nn_player_lvgl_t *ui, nn_model_player_report_t *report,
                         const nn_model_video_feed_t *feed)
{
    if (!ui->bottom) test_tap_at(PICTURE_X, PICTURE_Y);
    test_advance(400);
    test_tap(lv_obj_get_child(lv_obj_get_parent(ui->autoplay), 2));
    check_sent(NN_MEDIA_NEXT_LIST, 1);
    CHECK(!strcmp(sent.id, "video-0") && nn_player_lvgl_drawer(ui));
    lv_obj_t *const drawer = nn_player_lvgl_drawer(ui);
    CHECK(!nn_media_app_next(app, "video-9", NN_MEDIA_CATALOG_READY, feed)); /* Not the open one. */
    CHECK(nn_media_app_next(app, "video-0", NN_MEDIA_CATALOG_ERROR, NULL));
    test_advance(100);
    CHECK(test_check_blocks(ui) > 0);
    CHECK(nn_media_app_next(app, "video-0", NN_MEDIA_CATALOG_READY, feed));
    test_advance(100);
    CHECK(nn_player_lvgl_drawer(ui) == drawer && test_check_blocks(ui) > 0);
    CHECK(lv_obj_get_child_count(nn_channel_drawer_list(drawer)) <= 9);
    test_advance(12000); /* The bars would be gone by now. */
    const unsigned still = test_plane_redraws();
    for (int i = 0; i < 8; i++) {
        report->position_ms += 250;
        nn_media_app_report(app, report);
        test_advance(250);
    }
    CHECK(nn_player_lvgl_drawer(ui) == drawer && test_plane_redraws() == still);

    test_tap_at(700, 120);
    check_sent(NN_MEDIA_PLAY, 1);
    CHECK(!strcmp(sent.id, "video-1") && !nn_player_lvgl_drawer(ui));
    const unsigned chosen = (unsigned)atoi(sent.id + strlen("video-"));
    CHECK(nn_media_app_switch(app, &feed->items[chosen - 1]));
    report->id = feed->items[chosen - 1].id;
    report->position_ms = 0;
    report->state = NN_MODEL_PLAYER_STATE_PLAYING;
    nn_media_app_report(app, report);
    test_advance(400);
    CHECK(!strcmp(nn_player_lvgl_model(ui)->report.id, "video-1") && test_check_blocks(ui) > 0);
}

static void check_more(nn_player_lvgl_t *ui)
{
    if (!ui->bottom) test_tap_at(PICTURE_X, PICTURE_Y);
    test_advance(400);
    nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_MORE);
    test_advance(100);
    CHECK(ui->popover && !ui->level[1] && test_check_blocks(ui) > 0); /* No brightness: this host cannot dim video. */
    test_tap(lv_obj_get_child(ui->popover, -1));
    check_sent(NN_MEDIA_SEEK, 1);
    CHECK(sent.intent.position_ms == 0 && nn_player_lvgl_model(ui)->overlay == NN_PLAYER_OVERLAY_NONE);
}

void test_media_video(void)
{
    static char ids[VIDEOS][16];
    static nn_model_video_item_t videos[VIDEOS];
    for (int i = 0; i < VIDEOS; i++) {
        lv_snprintf(ids[i], sizeof(ids[i]), "video-%d", i);
        videos[i] = (nn_model_video_item_t){ .id = ids[i], .title = "A title that needs two lines in the drawer", .channel = "Channel",
            .has_duration_s = true, .duration_s = 600, .thumb = ids[i] };
    }
    const nn_model_video_feed_t feed = { videos, VIDEOS }, following = { videos + 1, VIDEOS - 1 };
    lv_indev_t *input;
    lv_display_t *display = test_plane_open(&input);
    const nn_media_config_t config = { .reduced_motion = true, .send = keep };
    nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
    nn_media_app_show(app, NN_MODEL_MEDIA_KIND_YT);
    CHECK(nn_media_app_catalog(app, NN_MODEL_MEDIA_KIND_YT, NN_MEDIA_CATALOG_READY, &feed, NULL));
    CHECK(nn_media_app_open(app, 0));
    sent.count = 0;
    nn_player_lvgl_t *ui = nn_media_app_player(app);
    nn_player_lvgl_set_plane(ui, lv_display_get_screen_active(display));
    nn_model_player_report_t report = { .kind = NN_MODEL_MEDIA_KIND_YT, .id = "video-0", .has_duration_ms = true,
        .duration_ms = 600000, .state = NN_MODEL_PLAYER_STATE_PLAYING };
    nn_media_app_report(app, &report);
    test_advance(200);
    CHECK(test_check_blocks(ui) > 0);
    check_steps(ui);
    check_queue(app, ui);
    check_notices(app, ui);
    check_drawer(app, ui, &report, &following);
    check_more(ui);
    nn_player_lvgl_set_plane(ui, NULL);
    nn_media_app_destroy(app);
    lv_indev_delete(input);
    lv_display_delete(display);
    puts("ok   F21 video controls: steps, queue, notices, next videos and restart over a plane");
}
