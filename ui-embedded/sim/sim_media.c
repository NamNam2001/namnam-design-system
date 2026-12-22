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

/* 21:43 in Viet Nam. Times are UTC seconds. */
#define NOW_S 1766500980u
#define FROM(minutes) .has_now_start_s = true, .now_start_s = NOW_S - (minutes) * 60
#define UNTIL(minutes) .has_now_end_s = true, .now_end_s = NOW_S + (minutes) * 60
#define CHANNEL(n, slug, title, set) { .id = slug, .name = title, .number = n, .group = set, .logo = slug }
#define ON_AIR(n, slug, title, set, programme, past, left) { .id = slug, .name = title, .number = n, .group = set, \
    .logo = slug, .has_now = true, .now = programme, FROM(past), UNTIL(left) }
#define MOVIES "Phim"
#define KIDS u8"Thi\u1ebfu nhi"
#define LOCAL u8"\u0110\u1ecba ph\u01b0\u01a1ng"

static const nn_model_channel_t channels[] = {
    ON_AIR(1, "vtv1", "VTV1", "VTV", u8"Th\u1eddi s\u1ef1", 28, 17),
    ON_AIR(2, "vtv2", "VTV2", "VTV", u8"Khoa h\u1ecdc v\u00e0 \u0111\u1eddi s\u1ed1ng", 12, 33),
    ON_AIR(3, "vtv3", "VTV3", "VTV", u8"Ai l\u00e0 tri\u1ec7u ph\u00fa", 40, 10),
    CHANNEL(4, "vtv4", "VTV4", "VTV"),
    ON_AIR(5, "vtv5", "VTV5", "VTV", u8"Ti\u1ebfng d\u00e2n t\u1ed9c", 5, 55),
    ON_AIR(7, "vtv7", "VTV7", "VTV", u8"Tr\u01b0\u1eddng h\u1ecdc VTV7", 20, 10),
    ON_AIR(9, "vtv9", "VTV9", "VTV", u8"Chuy\u1ec3n \u0111\u1ed9ng 24h", 30, 30),
    ON_AIR(11, "htv7", "HTV7", "HTV", u8"Phim truy\u1ec7n", 15, 30),
    ON_AIR(12, "htv9", "HTV9", "HTV", u8"60 gi\u00e2y", 50, 10),
    CHANNEL(13, "htv3", "HTV3", "HTV"),
    ON_AIR(14, "htvc", u8"HTVC Thu\u1ea7n Vi\u1ec7t", "HTV", u8"C\u1ea3i l\u01b0\u01a1ng", 25, 65),
    ON_AIR(21, "cinemax", "Cinemax", MOVIES, u8"Chi\u1ebfn binh cu\u1ed1i c\u00f9ng", 70, 45),
    ON_AIR(22, "hbo", "HBO", MOVIES, u8"M\u1eadt v\u1ee5 b\u00ed m\u1eadt", 35, 80),
    ON_AIR(23, "axn", "AXN", MOVIES, "The Amazing Race", 10, 50),
    CHANNEL(24, "boxmovie", "Box Movie 1", MOVIES),
    ON_AIR(31, "bibi", "BiBi", KIDS, u8"Ho\u1ea1t h\u00ecnh", 3, 27),
    ON_AIR(32, "cartoonito", "Cartoonito", KIDS, "Tom and Jerry", 8, 22),
    CHANNEL(33, "sctv3", "SCTV3 SeeTV", KIDS),
    ON_AIR(41, "hanoi1", u8"H\u00e0 N\u1ed9i 1", LOCAL, u8"H\u00e0 N\u1ed9i 24h", 10, 20),
    ON_AIR(42, "hanoi2", u8"H\u00e0 N\u1ed9i 2", LOCAL, u8"V\u0103n h\u00f3a", 15, 15),
    ON_AIR(43, "vinhlong1", u8"V\u0129nh Long 1", LOCAL, u8"Phim Vi\u1ec7t Nam", 30, 30),
    CHANNEL(44, "vinhlong2", u8"V\u0129nh Long 2", LOCAL), CHANNEL(45, "danang1", u8"\u0110\u00e0 N\u1eb5ng 1", LOCAL),
    CHANNEL(46, "danang2", u8"\u0110\u00e0 N\u1eb5ng 2", LOCAL), CHANNEL(47, "dongthap", u8"\u0110\u1ed3ng Th\u00e1p 1", LOCAL),
    CHANNEL(48, "angiang", "An Giang", LOCAL), CHANNEL(49, "cantho", u8"C\u1ea7n Th\u01a1", LOCAL),
    CHANNEL(50, "dongnai1", u8"\u0110\u1ed3ng Nai 1", LOCAL), CHANNEL(51, "binhduong", u8"B\u00ecnh D\u01b0\u01a1ng 1", LOCAL),
    CHANNEL(52, "longan", "Long An", LOCAL), CHANNEL(53, "tiengiang", u8"Ti\u1ec1n Giang", LOCAL),
    CHANNEL(54, "bentre", u8"B\u1ebfn Tre", LOCAL), CHANNEL(55, "haiphong", u8"H\u1ea3i Ph\u00f2ng", LOCAL),
    CHANNEL(56, "quangninh1", u8"Qu\u1ea3ng Ninh 1", LOCAL), CHANNEL(57, "nghean", u8"Ngh\u1ec7 An", LOCAL),
    CHANNEL(58, "hue", u8"Th\u1eeba Thi\u00ean Hu\u1ebf", LOCAL),
};
enum { CHANNELS = sizeof(channels) / sizeof(*channels), LOGO = 72 };

static const nn_model_tv_programme_t programmes[] = {
    { .title = u8"Th\u1eddi s\u1ef1", .start_s = NOW_S - 28 * 60, .has_end_s = true, .end_s = NOW_S + 17 * 60 },
    { .title = u8"Th\u1eddi ti\u1ebft", .start_s = NOW_S + 17 * 60, .has_end_s = true, .end_s = NOW_S + 22 * 60 },
    { .title = u8"Phim truy\u1ec7n Vi\u1ec7t Nam", .start_s = NOW_S + 22 * 60, .has_end_s = true, .end_s = NOW_S + 67 * 60 },
    { .title = u8"Kh\u00e1m ph\u00e1 th\u1ebf gi\u1edbi \u0111\u1ed9ng v\u1eadt hoang d\u00e3", .start_s = NOW_S + 67 * 60, .has_end_s = true,
      .end_s = NOW_S + 97 * 60 },
    { .title = u8"B\u1ea3n tin \u0111\u00eam", .start_s = NOW_S + 97 * 60, .has_end_s = true, .end_s = NOW_S + 112 * 60 },
    { .title = u8"Nh\u1ea1c s\u1ed1ng", .start_s = NOW_S + 112 * 60 },
};

typedef enum { LIST, FAVORITES, PLAYER, DRAWER, DRAWER_PAGED, DRAWER_FAVORITES, BANNER, VOLUME, MORE, SCHEDULE,
               SCHEDULE_LOADING, SCHEDULE_EMPTY, SCHEDULE_ERROR } scene_t;

typedef struct {
    nn_media_app_t *app;
    nn_model_player_report_t report;
    nn_model_video_item_t results[sizeof(videos) / sizeof(*videos)];
    lv_timer_t *timer;
    scene_t scene;
    nn_model_media_device_t device;
    nn_model_tv_state_t tv;
    const char *favorites[CHANNELS];
} fixture_t;

/* A plain plate stands for the logo, so that light and dark pictures both show. Decoded to the size of the tiles. */
static const lv_image_dsc_t *logo(void *context, nn_model_image_handle_t handle)
{
    static uint16_t pixels[3][LOGO * LOGO];
    static lv_image_dsc_t images[3];
    static const uint32_t shades[3] = { 0xb3261e, 0x1f6fb5, 0xe9e6df };
    const fixture_t *mock = context;
    int32_t size, height;
    size_t at = 0;
    while (at < CHANNELS && strcmp(channels[at].logo, handle)) at++;
    if (at == CHANNELS || at % 5 == 3) return NULL; /* Not here yet. */
    if (!nn_media_app_image_size(mock->app, &size, &height) || size > LOGO) return NULL;
    const size_t kind = at % 3;
    if (images[kind].header.w == (uint32_t)size) return &images[kind];
    const lv_color_t face = lv_color_hex(shades[kind]), mark = lv_color_hex(kind == 2 ? 0x2f3b4a : 0xffffff);
    const int32_t outer = size * 3 / 8, inner = size / 4;
    for (int32_t y = 0; y < size; y++) for (int32_t x = 0; x < size; x++) {
        const int32_t dx = x - size / 2, dy = y - size / 2, r = dx * dx + dy * dy;
        pixels[kind][y * size + x] = lv_color_to_u16(r < outer * outer && r > inner * inner ? mark : face);
    }
    images[kind] = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
        .w = (uint16_t)size, .h = (uint16_t)size, .stride = (uint16_t)(size * 2) },
        .data_size = (uint32_t)(size * size * 2), .data = (const uint8_t *)pixels[kind] };
    return &images[kind];
}

static void load(void *context, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query)
{
    fixture_t *mock = context;
    nn_model_video_feed_t feed = { .items = mock->results };
    for (size_t i = 0; i < sizeof(videos) / sizeof(*videos); i++) {
        if (strstr(videos[i].title, query) || strstr(videos[i].channel, query)) {
            mock->results[feed.items_count++] = videos[i];
        }
    }
    const nn_model_channel_catalog_t tv = { .channels = channels, .channels_count = CHANNELS };
    nn_media_catalog_state_t state = kind == NN_MODEL_MEDIA_KIND_TV || feed.items_count ?
        NN_MEDIA_CATALOG_READY : NN_MEDIA_CATALOG_EMPTY;
    nn_media_app_catalog(app, kind, state, &feed, &tv);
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

static void change_channel(fixture_t *mock, const char *id)
{
    mock->tv.has_last_id = true;
    mock->tv.last_id = mock->report.id;
    mock->report.id = id;
    nn_media_app_set_tv(mock->app, &mock->tv);
    stream(mock, NN_MODEL_PLAYER_STATE_SWITCHING);
}

static void set_favorite(fixture_t *mock, const char *id, bool favorite)
{
    size_t at = 0;
    while (at < mock->tv.favorites_count && strcmp(mock->favorites[at], id)) at++;
    if (favorite && at == mock->tv.favorites_count) mock->favorites[mock->tv.favorites_count++] = id;
    if (!favorite && at < mock->tv.favorites_count) mock->favorites[at] = mock->favorites[--mock->tv.favorites_count];
    nn_media_app_set_tv(mock->app, &mock->tv);
}

static void answer_schedule(fixture_t *mock, const char *id)
{
    const nn_model_tv_schedule_t full = { .id = id, .items = programmes,
        .items_count = sizeof(programmes) / sizeof(*programmes) }, none = { .id = id };
    if (mock->scene == SCHEDULE_LOADING) return;
    if (mock->scene == SCHEDULE_ERROR) nn_media_app_schedule(mock->app, id, NN_MEDIA_CATALOG_ERROR, NULL);
    else if (mock->scene == SCHEDULE_EMPTY) nn_media_app_schedule(mock->app, id, NN_MEDIA_CATALOG_EMPTY, &none);
    else nn_media_app_schedule(mock->app, id, NN_MEDIA_CATALOG_READY, &full);
}

static void playback(void *context, nn_media_app_t *app, const nn_player_intent_t *intent)
{
    fixture_t *mock = context;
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
        for (int i = 0; i < CHANNELS; i++) {
            if (strcmp(mock->report.id, channels[i].id)) continue;
            change_channel(mock, channels[(i + intent->delta + CHANNELS) % CHANNELS].id);
            break;
        }
        break;
    case NN_MEDIA_TUNE:
    case NN_MEDIA_LAST_CHANNEL: change_channel(mock, intent->id); break;
    case NN_MEDIA_FAVORITE: set_favorite(mock, intent->id, intent->value != 0); break;
    case NN_MEDIA_VOLUME:
        mock->device.volume.value = (uint64_t)intent->value;
        nn_media_app_set_device(app, &mock->device);
        break;
    case NN_MEDIA_BRIGHTNESS:
        mock->device.brightness.value = (uint64_t)intent->value;
        nn_media_app_set_device(app, &mock->device);
        break;
    case NN_MEDIA_MUTE:
        mock->device.muted = intent->value != 0;
        nn_media_app_set_device(app, &mock->device);
        break;
    case NN_MEDIA_SLEEP:
        mock->tv.sleep_minutes = (uint64_t)intent->value;
        mock->tv.has_sleep_end_s = intent->value > 0;
        mock->tv.sleep_end_s = NOW_S + (uint64_t)intent->value * 60;
        nn_media_app_set_tv(app, &mock->tv);
        break;
    case NN_MEDIA_SCHEDULE: answer_schedule(mock, intent->id); break;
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

static void enter(fixture_t *mock)
{
    nn_player_lvgl_t *player = nn_media_app_player(mock->app);
    static const nn_player_overlay_t overlays[] = {
        [DRAWER] = NN_PLAYER_OVERLAY_CHANNELS, [DRAWER_PAGED] = NN_PLAYER_OVERLAY_CHANNELS,
        [DRAWER_FAVORITES] = NN_PLAYER_OVERLAY_CHANNELS, [VOLUME] = NN_PLAYER_OVERLAY_VOLUME,
        [MORE] = NN_PLAYER_OVERLAY_MORE, [SCHEDULE] = NN_PLAYER_OVERLAY_SCHEDULE,
        [SCHEDULE_LOADING] = NN_PLAYER_OVERLAY_SCHEDULE, [SCHEDULE_EMPTY] = NN_PLAYER_OVERLAY_SCHEDULE,
        [SCHEDULE_ERROR] = NN_PLAYER_OVERLAY_SCHEDULE,
    };
    lv_timer_delete(mock->timer);
    mock->timer = NULL;
    show_frame(mock);
    if (mock->scene == BANNER) nn_player_lvgl_action(player, NN_PLAYER_SWIPE, 1);
    else if (mock->scene > PLAYER) nn_player_lvgl_show(player, overlays[mock->scene]);
    if (mock->scene == DRAWER_FAVORITES)
        lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(nn_player_lvgl_drawer(player), 1), 1), LV_EVENT_CLICKED, NULL);
}

static void build(lv_obj_t *screen, bool tv, scene_t scene, bool vi)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, nn_color(t->bg_canvas), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    fixture_t *mock = lv_malloc_zeroed(sizeof(*mock));
    lv_obj_add_event_cb(screen, delete_fixture, LV_EVENT_DELETE, mock);
    mock->scene = scene;
    mock->device = (nn_model_media_device_t){ .has_now_s = true, .now_s = NOW_S, .utc_offset_minutes = 420, .online = true,
        .volume = { .ready = true, .value = 60, .max = 100, .step = 5 },
        .brightness = { .ready = true, .value = 80, .min = 10, .max = 100, .step = 1 } };
    mock->tv.favorites = mock->favorites;
    if (scene != FAVORITES && scene != DRAWER_FAVORITES) {
        mock->tv.favorites_count = 3;
        mock->favorites[0] = "vtv1";
        mock->favorites[1] = "htv7";
        mock->favorites[2] = "hanoi1";
    }
    mock->tv.has_last_id = true;
    mock->tv.last_id = "vtv3";
    if (scene == MORE) {
        mock->tv.sleep_minutes = 30;
        mock->tv.has_sleep_end_s = true;
        mock->tv.sleep_end_s = NOW_S + 24 * 60;
    }
    const nn_media_config_t config = { .ctx = mock, .vi = vi, .still_frame = true, .load = load, .send = playback,
        .image = logo, .video_brightness = scene != SCHEDULE_ERROR,
        .list = scene == DRAWER_PAGED ? NN_PLAYER_LIST_PAGED : NN_PLAYER_LIST_SCROLL };
    mock->app = nn_media_app_create(screen, &config);
    nn_media_app_set_device(mock->app, &mock->device);
    nn_media_app_set_tv(mock->app, &mock->tv);
    nn_media_app_show(mock->app, tv ? NN_MODEL_MEDIA_KIND_TV : NN_MODEL_MEDIA_KIND_YT);
    if (scene == FAVORITES) nn_media_app_filter(mock->app, 1);
    if (scene < PLAYER) return;
    lv_obj_update_layout(screen);
    const bool first = scene == PLAYER || scene >= VOLUME;
    nn_media_app_open(mock->app, !tv || first ? 0 : 7);
    enter(mock);
}

#define SCENE(name, tv, scene, vi) \
    void sim_media_##name(lv_obj_t *screen, const nn_specimen_config_t *config) { (void)config; build(screen, tv, scene, vi); }

SCENE(youtube, false, LIST, false)
SCENE(player, false, PLAYER, false)
SCENE(tv, true, LIST, false)
SCENE(tv_vi, true, LIST, true)
SCENE(favorites, true, FAVORITES, false)
SCENE(live, true, PLAYER, false)
SCENE(live_vi, true, PLAYER, true)
SCENE(banner, true, BANNER, true)
SCENE(drawer, true, DRAWER, false)
SCENE(drawer_vi, true, DRAWER, true)
SCENE(drawer_paged, true, DRAWER_PAGED, true)
SCENE(drawer_favorites, true, DRAWER_FAVORITES, true)
SCENE(volume, true, VOLUME, true)
SCENE(more, true, MORE, false)
SCENE(more_vi, true, MORE, true)
SCENE(schedule, true, SCHEDULE, true)
SCENE(schedule_loading, true, SCHEDULE_LOADING, false)
SCENE(schedule_empty, true, SCHEDULE_EMPTY, true)
SCENE(schedule_error, true, SCHEDULE_ERROR, true)
