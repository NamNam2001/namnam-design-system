/* The YouTube screens with a small host behind them. */
#include "sim_media.h"
#include "nn_media_app.h"

#include <string.h>

#define VIDEO(slug, name, from, seconds) { .id = slug, .title = name, .channel = from, .has_duration_s = true, \
    .duration_s = seconds, .thumb = slug }
#define LIVE(slug, name, from) { .id = slug, .title = name, .channel = from, .live = true, .thumb = slug }

static const nn_model_video_item_t videos[] = {
    VIDEO("walkHanoi01", u8"A morning walk through H\u00e0 N\u1ed9i", "City Walks", 742),
    VIDEO("coffeeVN001", "Vietnamese coffee at home", "Kitchen Notes", 213),
    LIVE("coastal0001", "Live from the coast", "Coast Watch"),
    VIDEO("gardenVN001", "A small balcony garden", "Green Spaces", 426),
    VIDEO("riverVN0001", "Along the Mekong", "Field Notes", 3751),
    VIDEO("railway0001", u8"The train to \u0110\u00e0 N\u1eb5ng", "Field Notes", 1280),
};
static const nn_model_video_item_t videos_vi[] = {
    VIDEO("walkHanoi01", u8"\u0110i\u1ec3m h\u1eb9n b\u1ea3n s\u1eafc: bu\u1ed5i s\u00e1ng \u1edf ph\u1ed1 c\u1ed5 H\u00e0 N\u1ed9i", u8"Gala Nh\u1ea1c Vi\u1ec7t", 742),
    VIDEO("coffeeVN001", u8"C\u00e0 ph\u00ea s\u1eefa \u0111\u00e1 pha t\u1ea1i nh\u00e0", u8"B\u1ebfp Nh\u00e0 M\u00ecnh", 213),
    LIVE("coastal0001", u8"Tr\u1ef1c ti\u1ebfp t\u1eeb bi\u1ec3n Nha Trang", u8"Bi\u1ec3n Xanh"),
    VIDEO("gardenVN001", u8"Khu v\u01b0\u1eddn nh\u1ecf tr\u00ean ban c\u00f4ng", u8"S\u1ed1ng Xanh", 426),
    VIDEO("riverVN0001", u8"D\u1ecdc d\u00f2ng M\u00ea K\u00f4ng", u8"\u0110i v\u00e0 Ng\u1eabm", 3751),
    VIDEO("railway0001", u8"Chuy\u1ebfn t\u00e0u \u0111\u1ebfn \u0110\u00e0 N\u1eb5ng", u8"\u0110i v\u00e0 Ng\u1eabm", 1280),
};
enum { VIDEOS = sizeof(videos) / sizeof(*videos), THUMB_PIXELS = 480 * 270, KINDS = 3 };

static const nn_model_video_topic_t topics[] = {
    { "music", "Music" }, { "news", "News" }, { "cooking", "Cooking" }, { "travel", "Travel" }, { "kids", "Kids" },
};
static const nn_model_video_topic_t topics_vi[] = {
    { "music", u8"Nh\u1ea1c" }, { "news", u8"Tin t\u1ee9c" }, { "cooking", u8"N\u1ea5u \u0103n" }, { "travel", u8"Du l\u1ecbch" },
    { "kids", u8"Thi\u1ebfu nhi" },
};

typedef enum { LIST, TOPIC, RECENT_EMPTY, FAILED, PLAYER, PAUSED, NEXT, NEXT_LOADING, NEXT_ERROR, MORE, RESUMED, NEXT_NOTICE, STILL } scene_t;

typedef struct {
    nn_media_app_t *app;
    const nn_model_video_item_t *videos;
    nn_model_player_report_t report;
    nn_model_video_state_t video;
    nn_model_video_item_t results[VIDEOS];
    lv_timer_t *timer;
    scene_t scene;
    nn_model_media_device_t device;
    nn_model_tv_state_t tv;
} fixture_t;

/* A sky, a sun and hills stand for the picture, so that light and dark parts both show. */
static const lv_image_dsc_t *thumb(void *context, nn_model_image_handle_t handle)
{
    static uint16_t pixels[KINDS][THUMB_PIXELS];
    static lv_image_dsc_t images[KINDS];
    static const uint32_t shades[KINDS][3] = {
        { 0x9cc9e8, 0xfff3c4, 0x2f6b4f }, { 0xf0b27a, 0xfff1d6, 0x5b3a29 }, { 0x22304a, 0xdfe6f2, 0x101826 },
    };
    const fixture_t *mock = context;
    int32_t w, h;
    size_t at = 0;
    while (at < VIDEOS && strcmp(videos[at].thumb, handle)) at++;
    if (at == VIDEOS || at == 4) return NULL; /* Not here yet. */
    if (!nn_media_app_image_size(mock->app, &w, &h) || w * h > THUMB_PIXELS) return NULL;
    const size_t kind = at % KINDS;
    if (images[kind].header.w == (uint32_t)w) return &images[kind];
    const int32_t radius = h / 7;
    for (int32_t y = 0; y < h; y++) for (int32_t x = 0; x < w; x++) {
        const int32_t dx = x - w * 3 / 4, dy = y - h / 3;
        const int32_t hill = h * 2 / 3 + LV_ABS(x - w / 3) / 3;
        const size_t part = y > hill ? 2 : dx * dx + dy * dy < radius * radius ? 1 : 0;
        pixels[kind][y * w + x] = lv_color_to_u16(lv_color_hex(shades[kind][part]));
    }
    images[kind] = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
        .w = (uint16_t)w, .h = (uint16_t)h, .stride = (uint16_t)(w * 2) },
        .data_size = (uint32_t)(w * h * 2), .data = (const uint8_t *)pixels[kind] };
    return &images[kind];
}

static void answer(fixture_t *mock, nn_media_catalog_state_t state, size_t from, size_t count)
{
    const nn_model_video_feed_t feed = { .items = mock->videos + from, .items_count = count };
    nn_media_app_catalog(mock->app, NN_MODEL_MEDIA_KIND_YT, state, &feed, NULL);
}

static void load_topic(void *context, nn_media_app_t *app, const char *topic)
{
    (void)app;
    fixture_t *mock = context;
    if (mock->scene == FAILED) answer(mock, NN_MEDIA_CATALOG_ERROR, 0, 0);
    else if (!strcmp(topic, NN_MEDIA_TOPIC_RECENT)) answer(mock, NN_MEDIA_CATALOG_EMPTY, 0, 0);
    else if (!strcmp(topic, NN_MEDIA_TOPIC_SUGGESTED)) answer(mock, NN_MEDIA_CATALOG_READY, 0, VIDEOS);
    else answer(mock, NN_MEDIA_CATALOG_READY, 3, VIDEOS - 3);
}

static void load(void *context, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query)
{
    fixture_t *mock = context;
    nn_model_video_feed_t feed = { .items = mock->results };
    for (size_t i = 0; i < VIDEOS; i++)
        if (strstr(mock->videos[i].title, query) || strstr(mock->videos[i].channel, query))
            mock->results[feed.items_count++] = mock->videos[i];
    nn_media_app_catalog(app, kind, feed.items_count ? NN_MEDIA_CATALOG_READY : NN_MEDIA_CATALOG_EMPTY, &feed, NULL);
}

static int watched(void *context, const char *id)
{
    (void)context;
    return !strcmp(id, "walkHanoi01") ? 34 : !strcmp(id, "gardenVN001") ? 78 : !strcmp(id, "riverVN0001") ? 100 : 0;
}

static size_t at(const fixture_t *mock, const char *id)
{
    size_t i = 0;
    while (i < VIDEOS && strcmp(mock->videos[i].id, id)) i++;
    return i;
}

static void show_frame(fixture_t *mock)
{
    mock->report.state = NN_MODEL_PLAYER_STATE_PLAYING;
    mock->report.buffering = false;
    nn_media_app_report(mock->app, &mock->report);
}

static void first_frame(lv_timer_t *timer)
{
    fixture_t *mock = lv_timer_get_user_data(timer);
    mock->timer = NULL;
    show_frame(mock);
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

static void start(fixture_t *mock, size_t index)
{
    const nn_model_video_item_t *item = mock->videos + index;
    mock->report = (nn_model_player_report_t){ .kind = NN_MODEL_MEDIA_KIND_YT, .id = item->id,
        .has_duration_ms = item->has_duration_s, .duration_ms = item->duration_s * 1000 };
    mock->video.previous = index > 0;
    mock->video.next = index + 1 < VIDEOS;
    nn_media_app_set_video(mock->app, &mock->video);
}

static void change(fixture_t *mock, size_t index)
{
    if (index >= VIDEOS || !nn_media_app_switch(mock->app, mock->videos + index)) return;
    start(mock, index);
    stream(mock, NN_MODEL_PLAYER_STATE_SWITCHING);
}

static void answer_next(fixture_t *mock)
{
    if (mock->scene == NEXT_LOADING) return;
    const size_t first = at(mock, mock->report.id) + 1;
    const nn_model_video_feed_t feed = { .items = mock->videos + first, .items_count = VIDEOS - first };
    nn_media_app_next(mock->app, mock->report.id, mock->scene == NEXT_ERROR ? NN_MEDIA_CATALOG_ERROR : NN_MEDIA_CATALOG_READY, &feed);
}

static void playback(void *context, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    fixture_t *mock = context;
    switch (intent->kind) {
    case NN_MEDIA_OPEN:
        start(mock, at(mock, intent->id));
        stream(mock, NN_MODEL_PLAYER_STATE_OPENING);
        break;
    case NN_MEDIA_TOGGLE_PAUSE:
        mock->report.state = mock->report.state == NN_MODEL_PLAYER_STATE_PLAYING ?
            NN_MODEL_PLAYER_STATE_PAUSED : NN_MODEL_PLAYER_STATE_PLAYING;
        nn_media_app_report(app, &mock->report);
        break;
    case NN_MEDIA_SEEK:
    case NN_MEDIA_SEEK_REL: {
        const int64_t desired = intent->kind == NN_MEDIA_SEEK ? (int64_t)intent->position_ms :
            (int64_t)mock->report.position_ms + intent->delta;
        mock->report.position_ms = (uint64_t)LV_CLAMP(0, desired, (int64_t)mock->report.duration_ms);
        stream(mock, NN_MODEL_PLAYER_STATE_BUFFERING);
        break;
    }
    case NN_MEDIA_VIDEO_STEP: change(mock, at(mock, mock->report.id) + (size_t)intent->delta); break;
    case NN_MEDIA_PLAY: change(mock, at(mock, intent->id)); break;
    case NN_MEDIA_NEXT_LIST: answer_next(mock); break;
    case NN_MEDIA_AUTOPLAY:
        mock->video.autoplay = intent->value != 0;
        nn_media_app_set_video(app, &mock->video);
        break;
    case NN_MEDIA_VOLUME:
        mock->device.volume.value = (uint64_t)intent->value;
        nn_media_app_set_device(app, &mock->device);
        break;
    case NN_MEDIA_MUTE:
        mock->device.muted = intent->value != 0;
        nn_media_app_set_device(app, &mock->device);
        break;
    case NN_MEDIA_SLEEP:
        mock->tv.sleep_minutes = (uint64_t)intent->value;
        mock->tv.has_sleep_end_s = intent->value > 0;
        mock->tv.sleep_end_s = mock->device.now_s + (uint64_t)intent->value * 60;
        nn_media_app_set_tv(app, &mock->tv);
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

static void notice(fixture_t *mock)
{
    const nn_model_media_notice_t notices[] = {
        { .kind = NN_MODEL_MEDIA_NOTICE_KIND_RESUMED, .position_ms = 252000 },
        { .kind = NN_MODEL_MEDIA_NOTICE_KIND_NEXT, .has_title = true, .title = mock->videos[1].title, .seconds = 5 },
        { .kind = NN_MODEL_MEDIA_NOTICE_KIND_STILL_WATCHING, .seconds = 45 },
    };
    nn_media_app_notice(mock->app, &notices[mock->scene - RESUMED]);
}

static void enter(fixture_t *mock)
{
    nn_player_lvgl_t *player = nn_media_app_player(mock->app);
    lv_timer_delete(mock->timer);
    mock->timer = NULL;
    mock->report.position_ms = 252000;
    show_frame(mock);
    if (mock->scene == PAUSED || mock->scene == NEXT_NOTICE) {
        mock->report.state = NN_MODEL_PLAYER_STATE_PAUSED;
        if (mock->scene == NEXT_NOTICE) mock->report.position_ms = mock->report.duration_ms;
        nn_media_app_report(mock->app, &mock->report);
    }
    if (mock->scene >= NEXT && mock->scene <= NEXT_ERROR) nn_player_lvgl_show(player, NN_PLAYER_OVERLAY_NEXT);
    if (mock->scene == MORE) nn_player_lvgl_show(player, NN_PLAYER_OVERLAY_MORE);
    if (mock->scene >= RESUMED) notice(mock);
}

static void build(lv_obj_t *screen, scene_t scene, bool vi)
{
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, nn_color(nn_ui_tokens()->bg_canvas), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    fixture_t *mock = lv_malloc_zeroed(sizeof(*mock));
    lv_obj_add_event_cb(screen, delete_fixture, LV_EVENT_DELETE, mock);
    mock->scene = scene;
    mock->videos = vi ? videos_vi : videos;
    mock->video.autoplay = true;
    mock->device = (nn_model_media_device_t){ .has_now_s = true, .now_s = 1766500980, .utc_offset_minutes = 420, .online = true,
        .volume = { .ready = true, .value = 60, .max = 100, .step = 5 } };
    const nn_media_config_t config = { .ctx = mock, .vi = vi, .still_frame = true, .load = load, .load_topic = load_topic,
        .watched = watched, .send = playback, .image = thumb };
    mock->app = nn_media_app_create(screen, &config);
    nn_media_app_set_topics(mock->app, &(nn_model_video_topics_t){ .topics = vi ? topics_vi : topics,
        .topics_count = sizeof(topics) / sizeof(*topics) });
    nn_media_app_set_device(mock->app, &mock->device);
    nn_media_app_set_tv(mock->app, &mock->tv);
    nn_media_app_show(mock->app, NN_MODEL_MEDIA_KIND_YT);
    if (scene == TOPIC) nn_media_app_filter(mock->app, 2);
    if (scene == RECENT_EMPTY) nn_media_app_filter(mock->app, 1);
    if (scene < PLAYER) return;
    lv_obj_update_layout(screen);
    nn_media_app_open(mock->app, 0);
    enter(mock);
}

#define SCENE(name, scene, vi) \
    void sim_media_##name(lv_obj_t *screen, const nn_specimen_config_t *config) { (void)config; build(screen, scene, vi); }

SCENE(youtube, LIST, false)
SCENE(youtube_vi, LIST, true)
SCENE(youtube_topic, TOPIC, true)
SCENE(youtube_recent, RECENT_EMPTY, true)
SCENE(youtube_error, FAILED, true)
SCENE(player, PLAYER, false)
SCENE(player_vi, PLAYER, true)
SCENE(player_paused, PAUSED, true)
SCENE(next, NEXT, false)
SCENE(next_vi, NEXT, true)
SCENE(next_loading, NEXT_LOADING, true)
SCENE(next_error, NEXT_ERROR, true)
SCENE(player_more, MORE, true)
SCENE(notice_resumed, RESUMED, true)
SCENE(notice_next, NEXT_NOTICE, true)
SCENE(notice_still, STILL, true)
