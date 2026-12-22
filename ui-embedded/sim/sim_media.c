#include "sim_media.h"
#include "nn_media_app.h"

#include <string.h>

static const nn_model_video_item_t videos[] = {
    { .id = "walkHanoi01", .title = u8"A morning walk through H\u00e0 N\u1ed9i", .channel = "City Walks",
      .has_duration_s = true, .duration_s = 742, .thumb = "video-0" },
    { .id = "coffeeVN001", .title = "Vietnamese coffee at home", .channel = "Kitchen Notes",
      .has_duration_s = true, .duration_s = 213, .thumb = "video-1" },
    { .id = "coastal0001", .title = "Live from the coast", .channel = "Coast Watch", .live = true, .thumb = "video-2" },
    { .id = "gardenVN001", .title = "A small balcony garden", .channel = "Green Spaces",
      .has_duration_s = true, .duration_s = 426, .thumb = "video-3" },
    { .id = "riverVN0001", .title = "Along the Mekong", .channel = "Field Notes",
      .has_duration_s = true, .duration_s = 3751, .thumb = "video-4" },
    { .id = "railway0001", .title = u8"The train to \u0110\u00e0 N\u1eb5ng", .channel = "Field Notes",
      .has_duration_s = true, .duration_s = 1280, .thumb = "video-5" },
};

static const nn_model_channel_t channels[] = {
    { .id = "vtv1", .name = "VTV1", .number = 1, .has_now = true, .now = "Morning news", .logo = "channel-0" },
    { .id = "vtv2", .name = "VTV2", .number = 2, .has_now = true, .now = "Science and life", .logo = "channel-1" },
    { .id = "vtv3", .name = "VTV3", .number = 3, .has_now = true, .now = "Weekend stories", .logo = "channel-2" },
    { .id = "vtv4", .name = "VTV4", .number = 4, .logo = "channel-3" },
    { .id = "htv7", .name = "HTV7", .number = 5, .has_now = true, .now = "Music hour", .logo = "channel-4" },
    { .id = "htv9", .name = "HTV9", .number = 6, .logo = "channel-5" },
    { .id = "vtv5", .name = "VTV5", .number = 7, .logo = "channel-6" },
    { .id = "vtv9", .name = "VTV9", .number = 8, .has_now = true, .now = "Southern life", .logo = "channel-7" },
};

typedef struct {
    nn_media_app_t *app;
    nn_model_player_report_t report;
    nn_model_video_item_t results[sizeof(videos) / sizeof(*videos)];
    lv_timer_t *timer;
} fixture_t;

static void load(void *context, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query)
{
    fixture_t *mock = context;
    nn_model_video_feed_t feed = { .items = mock->results };
    for (size_t i = 0; i < sizeof(videos) / sizeof(*videos); i++) {
        if (strstr(videos[i].title, query) || strstr(videos[i].channel, query)) {
            mock->results[feed.items_count++] = videos[i];
        }
    }
    const nn_model_channel_catalog_t tv = { .channels = channels, .channels_count = sizeof(channels) / sizeof(*channels) };
    nn_media_catalog_state_t state = kind == NN_MODEL_MEDIA_KIND_TV || feed.items_count ?
        NN_MEDIA_CATALOG_READY : NN_MEDIA_CATALOG_EMPTY;
    nn_media_app_catalog(app, kind, state, &feed, &tv);
}

static void first_frame(lv_timer_t *timer)
{
    fixture_t *mock = lv_timer_get_user_data(timer);
    mock->timer = NULL;
    mock->report.state = NN_MODEL_PLAYER_STATE_PLAYING;
    mock->report.buffering = false;
    nn_media_app_report(mock->app, &mock->report);
}

static void stream(fixture_t *mock, nn_model_player_state_t state)
{
    mock->report.state = state;
    mock->report.buffering = state == NN_MODEL_PLAYER_STATE_BUFFERING;
    nn_media_app_report(mock->app, &mock->report);
    if (mock->timer) lv_timer_delete(mock->timer);
    mock->timer = lv_timer_create(first_frame, 650, mock);
    lv_timer_set_repeat_count(mock->timer, 1);
}

static void playback(void *context, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    fixture_t *mock = context;
    const int count = sizeof(channels) / sizeof(*channels);
    switch (intent->kind) {
    case NN_MEDIA_OPEN:
        mock->report = (nn_model_player_report_t){ .kind = intent->media_kind, .id = intent->id };
        if (intent->media_kind == NN_MODEL_MEDIA_KIND_YT) {
            for (size_t i = 0; i < sizeof(videos) / sizeof(*videos); i++) {
                if (!strcmp(videos[i].id, intent->id)) {
                    mock->report.has_duration_ms = videos[i].has_duration_s;
                    mock->report.duration_ms = videos[i].duration_s * 1000;
                }
            }
        }
        stream(mock, NN_MODEL_PLAYER_STATE_OPENING);
        break;
    case NN_MEDIA_TOGGLE_PAUSE:
        mock->report.state = mock->report.state == NN_MODEL_PLAYER_STATE_PLAYING ?
            NN_MODEL_PLAYER_STATE_PAUSED : NN_MODEL_PLAYER_STATE_PLAYING;
        nn_media_app_report(app, &mock->report);
        break;
    case NN_MEDIA_SEEK:
    case NN_MEDIA_SEEK_REL: {
        int64_t desired = intent->kind == NN_MEDIA_SEEK ? (int64_t)intent->position_ms :
            (int64_t)mock->report.position_ms + intent->delta;
        if (desired < 0) desired = 0;
        if ((uint64_t)desired > mock->report.duration_ms) desired = (int64_t)mock->report.duration_ms;
        mock->report.position_ms = (uint64_t)desired;
        stream(mock, NN_MODEL_PLAYER_STATE_BUFFERING);
        break;
    }
    case NN_MEDIA_CHANNEL_STEP:
        for (int i = 0; i < count; i++) {
            if (!strcmp(mock->report.id, channels[i].id)) {
                mock->report.id = channels[(i + intent->delta + count) % count].id;
                stream(mock, NN_MODEL_PLAYER_STATE_SWITCHING);
                break;
            }
        }
        break;
    case NN_MEDIA_CLOSE:
        if (mock->timer) lv_timer_delete(mock->timer);
        mock->timer = NULL;
        break;
    case NN_MEDIA_RETRY: stream(mock, NN_MODEL_PLAYER_STATE_OPENING); break;
    default: break;
    }
}

static void delete_fixture(lv_event_t *event)
{
    fixture_t *mock = lv_event_get_user_data(event);
    if (mock->timer) lv_timer_delete(mock->timer);
    lv_free(mock);
}

static void build(lv_obj_t *screen, bool tv, bool player)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, nn_color(t->bg_canvas), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    fixture_t *mock = lv_malloc_zeroed(sizeof(*mock));
    lv_obj_add_event_cb(screen, delete_fixture, LV_EVENT_DELETE, mock);
    const nn_media_config_t config = { .ctx = mock, .still_frame = true, .load = load, .send = playback };
    mock->app = nn_media_app_create(screen, &config);
    nn_media_app_show(mock->app, tv ? NN_MODEL_MEDIA_KIND_TV : NN_MODEL_MEDIA_KIND_YT);
    if (player) {
        lv_obj_t *results = nn_media_app_results(mock->app);
        lv_obj_t *card = lv_obj_get_child(results, 0);
        lv_obj_update_layout(screen);
        lv_obj_send_event(card, LV_EVENT_CLICKED, NULL);
    }
}

void sim_media_youtube(lv_obj_t *screen, const nn_specimen_config_t *config)
{
    (void)config;
    build(screen, false, false);
}

void sim_media_tv(lv_obj_t *screen, const nn_specimen_config_t *config)
{
    (void)config;
    build(screen, true, false);
}

void sim_media_player(lv_obj_t *screen, const nn_specimen_config_t *config)
{
    (void)config;
    build(screen, false, true);
}

void sim_media_live(lv_obj_t *screen, const nn_specimen_config_t *config)
{
    (void)config;
    build(screen, true, true);
}
