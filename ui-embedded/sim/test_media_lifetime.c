/* The host of this test keeps exactly what the table in nn_media_app.h asks for. Everything else goes to pages that
 * cannot be read, so any late use ends the test at once. After each step every input of the app is driven. */
#include "test_media_lifetime.h"

#include "nn_channel_drawer.h"
#include "nn_channel_tile.h"
#include "nn_media_app.h"
#include "nn_video_card.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static void *take(size_t size) { return VirtualAlloc(NULL, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
static void lose(void *data, size_t size) { VirtualFree(data, size, MEM_DECOMMIT); }
#else
#include <sys/mman.h>
static void *take(size_t size)
{
    void *data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return data == MAP_FAILED ? NULL : data;
}
static void lose(void *data, size_t size) { mprotect(data, size, PROT_NONE); }
#endif

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL lifetime:%d (step from %d) %s\n", __LINE__, step, #expr); \
    exit(1); } } while (0)
#define STEP step = __LINE__

enum { ROWS = 60, LETTERS = 5, SIDE = 64, SMALL_SIDE = 24, TEXT = 24, OLD_SERIALS = 4, PROGRAMMES = 9 };

typedef struct {
    unsigned serial;
    nn_model_channel_t channels[ROWS];
    nn_model_video_item_t videos[ROWS];
    char ids[ROWS][TEXT], names[ROWS][TEXT], now[ROWS][TEXT], logos[ROWS][TEXT], groups[2][TEXT];
    lv_image_dsc_t pictures[LETTERS]; /* The first one has not arrived. */
    uint16_t pixels[LETTERS][SIDE * SIDE];
    nn_model_channel_catalog_t catalog;
    nn_model_video_feed_t feed;
} list_t;

typedef struct {
    char ids[3][TEXT];
    const char *favorites[2];
    nn_model_tv_state_t state;
} tv_t;

typedef struct {
    char id[TEXT], titles[PROGRAMMES][TEXT];
    nn_model_tv_programme_t items[PROGRAMMES];
    nn_model_tv_schedule_t schedule;
} plan_t;

static struct {
    list_t *channels, *feed, *next, *offered;
    tv_t *tv;
    plan_t *plan;
    unsigned serial, loads, topic_loads, names; /* names: not 0 gives the lists the texts of this serial. */
    char topic[TEXT];
    char current[TEXT];
    nn_model_media_kind_t playing;
    nn_model_media_device_t device;
} host;
static int step;

static list_t *make_list(size_t count, unsigned first_id)
{
    list_t *list = take(sizeof(*list));
    CHECK(list);
    list->serial = ++host.serial;
    strcpy(list->groups[0], "VTV");
    strcpy(list->groups[1], "Phim");
    for (unsigned i = 0; i < count; i++) {
        lv_snprintf(list->ids[i], TEXT, "ch-%u", first_id + i);
        lv_snprintf(list->names[i], TEXT, "L%u-%u", host.names ? host.names : list->serial, i);
        lv_snprintf(list->now[i], TEXT, "N%u-%u", host.names ? host.names : list->serial, i);
        lv_snprintf(list->logos[i], TEXT, "%u-%c", list->serial, 'a' + (int)i % LETTERS);
        list->channels[i] = (nn_model_channel_t){ .id = list->ids[i], .name = list->names[i], .number = i + 1,
            .group = list->groups[i % 2], .logo = list->logos[i], .has_now = i % 3 > 0, .now = list->now[i],
            .has_now_start_s = true, .now_start_s = 0, .has_now_end_s = true, .now_end_s = 90000 };
        list->videos[i] = (nn_model_video_item_t){ .id = list->ids[i], .title = list->names[i], .channel = list->now[i],
            .thumb = list->logos[i] };
    }
    for (int i = 0; i < LETTERS; i++) {
        const uint32_t side = i % 2 ? SIDE : SMALL_SIDE; /* Larger and smaller than a row's picture. */
        /* One colour for each picture of each list, which survives the scaling for a row. */
        for (int at = 0; at < SIDE * SIDE; at++) list->pixels[i][at] = (uint16_t)(list->serial * LETTERS + (unsigned)i);
        list->pictures[i] = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
            .w = side, .h = side, .stride = side * 2 }, .data_size = side * side * 2, .data = (const uint8_t *)list->pixels[i] };
    }
    list->catalog = (nn_model_channel_catalog_t){ list->channels, count };
    list->feed = (nn_model_video_feed_t){ .items = list->videos, .items_count = count };
    return list;
}

#define RELEASE(slot) do { if (slot) lose(slot, sizeof(*(slot))); (slot) = NULL; } while (0)

static const lv_image_dsc_t *find(void *ctx, nn_model_image_handle_t handle)
{
    LV_UNUSED(ctx);
    const unsigned serial = (unsigned)strtoul(handle, NULL, 10);
    const int letter = strchr(handle, '-')[1] - 'a';
    list_t *const lists[] = { host.channels, host.feed, host.next, host.offered };
    for (size_t i = 0; i < 4; i++) if (letter && lists[i] && lists[i]->serial == serial) return lists[i]->pictures + letter;
    return NULL;
}

static void count_load(void *ctx, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    LV_UNUSED(kind);
    LV_UNUSED(query);
    host.loads++;
}

static void count_topic(void *ctx, nn_media_app_t *app, const char *topic)
{
    LV_UNUSED(ctx);
    LV_UNUSED(app);
    host.topic_loads++;
    strcpy(host.topic, topic);
}

/* Reads the id, which must be of a list that is still here. */
static int watched(void *ctx, const char *id)
{
    LV_UNUSED(ctx);
    return atoi(id + 3) * 7 % 101;
}

static nn_player_lvgl_t *ui_of(nn_media_app_t *app) { return nn_media_app_player(app); }
static bool active(nn_media_app_t *app) { return nn_player_lvgl_model(ui_of(app))->phase == NN_PLAYER_ACTIVE; }

static void report(nn_media_app_t *app, nn_model_player_state_t state)
{
    char *error = take(TEXT), *id = take(TEXT);
    strcpy(error, "stream_failed");
    strcpy(id, host.current);
    nn_media_app_report(app, &(nn_model_player_report_t){ .kind = host.playing, .id = id, .state = state,
        .has_error_code = true, .error_code = error, .has_duration_ms = host.playing == NN_MODEL_MEDIA_KIND_YT,
        .duration_ms = 90000 });
    lose(error, TEXT);
    lose(id, TEXT);
}

static void send_tv(nn_media_app_t *app)
{
    tv_t *next = take(sizeof(*next));
    for (int i = 0; i < 3; i++) lv_snprintf(next->ids[i], TEXT, "ch-%d", i + 1);
    next->favorites[0] = next->ids[0];
    next->favorites[1] = next->ids[1];
    next->state = (nn_model_tv_state_t){ .favorites = next->favorites, .favorites_count = 2, .has_last_id = true,
        .last_id = next->ids[2] };
    nn_media_app_set_tv(app, &next->state);
    RELEASE(host.tv);
    host.tv = next;
}

static void send_schedule(nn_media_app_t *app)
{
    plan_t *next = take(sizeof(*next));
    strcpy(next->id, host.current);
    for (int i = 0; i < PROGRAMMES; i++) {
        lv_snprintf(next->titles[i], TEXT, "Programme %d", i);
        next->items[i] = (nn_model_tv_programme_t){ .title = next->titles[i], .start_s = (uint64_t)i * 3600 };
    }
    next->schedule = (nn_model_tv_schedule_t){ .id = next->id, .items = next->items, .items_count = PROGRAMMES };
    nn_media_app_schedule(app, next->id, NN_MEDIA_CATALOG_READY, &next->schedule);
    RELEASE(host.plan);
    host.plan = next;
}

/* A picture of a list the host still has, or a row's own smaller copy of one. */
static bool current_picture(const lv_image_dsc_t *shown, bool row)
{
    list_t *const lists[] = { host.channels, host.feed, host.next };
    int32_t width, height;
    nn_video_card_row_image_size(&width, &height);
    for (size_t i = 0; i < 3; i++) for (int letter = 1; lists[i] && letter < LETTERS; letter++) {
        if (shown == lists[i]->pictures + letter) return true;
        if (row && (shown->header.w == (uint32_t)nn_channel_tile_image_size(NN_CHANNEL_TILE_LAYOUT_ROW) ||
                    (shown->header.w == (uint32_t)width && shown->header.h == (uint32_t)height)) &&
            *(const uint16_t *)(const void *)shown->data == lists[i]->pixels[letter][0]) return true;
    }
    return false;
}

/* Every image object, also in hidden rows, filtered tiles and cards out of view, which painting does not reach. */
static const lv_image_dsc_t *check_images(lv_obj_t *obj, bool row, unsigned *count)
{
    const lv_image_dsc_t *shown = NULL;
    if (lv_obj_check_type(obj, &lv_image_class) && (shown = lv_image_get_src(obj)) != NULL) {
        CHECK(current_picture(shown, row));
        ++*count;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(obj); i++) {
        const lv_image_dsc_t *inside = check_images(lv_obj_get_child(obj, (int32_t)i), row, count);
        if (inside) shown = inside;
    }
    return shown;
}

static void check_item(lv_obj_t *item, const list_t *list, size_t index, int32_t body, const char *title, bool row)
{
    unsigned count = 0;
    CHECK(!strcmp(lv_label_get_text(lv_obj_get_child(lv_obj_get_child(item, body), 0)), title));
    const lv_image_dsc_t *shown = check_images(item, row, &count);
    const size_t letter = index % LETTERS;
    CHECK(count == (letter ? 1u : 0u));
    if (letter) CHECK(*(const uint16_t *)(const void *)shown->data == list->pixels[letter][0]);
}

/* Names and pictures must come from the list that is current, on screen or not. */
static void check_content(nn_media_app_t *app)
{
    const nn_media_app_info_t info = nn_media_app_info(app);
    lv_obj_t *drawer = nn_player_lvgl_drawer(ui_of(app)), *rows = drawer ? nn_channel_drawer_list(drawer) : NULL;
    unsigned count = 0;
    if (rows) check_images(rows, true, &count);
    for (uint32_t i = 1; rows && i < lv_obj_get_child_count(rows); i++) {
        lv_obj_t *row = lv_obj_get_child(rows, (int32_t)i);
        if (!lv_obj_check_type(row, &lv_button_class) || lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) continue;
        if (host.playing == NN_MODEL_MEDIA_KIND_YT) {
            const char *title = lv_label_get_text(lv_obj_get_child(lv_obj_get_child(row, 1), 0));
            const size_t at = (size_t)atoi(strchr(title, '-') + 1);
            CHECK(host.next && at < host.next->feed.items_count);
            check_item(row, host.next, at, 1, host.next->names[at], true);
            continue;
        }
        const size_t index = (size_t)atoi(lv_label_get_text(lv_obj_get_child(row, 0))) - 1;
        CHECK(host.channels && index < host.channels->catalog.channels_count);
        check_item(row, host.channels, index, 2, host.channels->names[index], true);
    }
    if (!rows) check_images(nn_media_app_root(app), false, &count);

    lv_obj_t *results = nn_media_app_results(app);
    if (!results || info.catalog != NN_MEDIA_CATALOG_READY) return;
    check_images(results, false, &count);
    const bool tv = info.kind == NN_MODEL_MEDIA_KIND_TV;
    const list_t *list = tv ? host.channels : host.feed;
    size_t items = 0;
    for (uint32_t i = 0; i < lv_obj_get_child_count(results); i++) {
        lv_obj_t *item = lv_obj_get_child(results, (int32_t)i);
        if (!lv_obj_check_type(item, &lv_button_class)) continue;
        char title[TEXT * 2];
        CHECK(list && items < list->catalog.channels_count);
        lv_snprintf(title, sizeof(title), "%u. %s", (unsigned)items + 1, list->names[items]);
        check_item(item, list, items, 1, tv ? title : list->names[items], false);
        items++;
    }
    CHECK(items == info.count);
}

static void repaint(nn_media_app_t *app)
{
    if (active(app)) {
        report(app, NN_MODEL_PLAYER_STATE_BUFFERING);
        nn_player_lvgl_action(ui_of(app), NN_PLAYER_INTERACT, 0);
        test_advance(20);
        report(app, NN_MODEL_PLAYER_STATE_PLAYING);
        nn_player_lvgl_set_plane(ui_of(app), NULL); /* Builds everything again. */
    }
    lv_obj_invalidate(lv_layer_top());
    test_advance(40);
    check_content(app);
}

static void exercise(nn_media_app_t *app)
{
    static const int32_t places[] = { 200, 4000, 0 };
    const unsigned first = host.serial > OLD_SERIALS ? host.serial - OLD_SERIALS : 1;
    check_content(app); /* Before a picture is announced again. */
    for (unsigned serial = first; serial <= host.serial; serial++) for (int i = 0; i < LETTERS; i++) {
        char *handle = take(TEXT);
        lv_snprintf(handle, TEXT, "%u-%c", serial, 'a' + i);
        nn_media_app_image_ready(app, handle);
        lose(handle, TEXT);
    }
    for (size_t i = 0; i < sizeof(places) / sizeof(*places); i++) {
        lv_obj_t *drawer = nn_player_lvgl_drawer(ui_of(app));
        if (drawer) {
            lv_obj_scroll_to_y(nn_channel_drawer_list(drawer), places[i], LV_ANIM_OFF);
            check_content(app);
        }
        if (nn_media_app_results(app)) lv_obj_scroll_to_y(nn_media_app_results(app), places[i], LV_ANIM_OFF);
        nn_media_app_info(app);
    }
    host.device.now_s += 60;
    host.device.volume.value = (host.device.volume.value + 5) % 100;
    nn_media_app_set_device(app, &host.device);
    repaint(app); /* With the TV state from before, which hide has released. */
    if (!nn_media_app_info(app).visible) return;
    send_tv(app);
    repaint(app);
}

static bool offer(nn_media_app_t *app, nn_model_media_kind_t kind, nn_media_catalog_state_t state, size_t count,
                  unsigned first_id)
{
    const bool tv = kind == NN_MODEL_MEDIA_KIND_TV, ready = state == NN_MEDIA_CATALOG_READY;
    list_t *next = host.offered = make_list(count, first_id), **slot = tv ? &host.channels : &host.feed;
    const bool accepted = nn_media_app_catalog(app, kind, state, ready && !tv ? &next->feed : NULL,
                                               ready && tv ? &next->catalog : NULL);
    host.offered = NULL;
    if (accepted) {
        RELEASE(*slot);
        *slot = next;
    } else {
        RELEASE(next);
    }
    exercise(app);
    return accepted;
}

static bool channels(nn_media_app_t *app, size_t count, unsigned first_id)
{
    return offer(app, NN_MODEL_MEDIA_KIND_TV, NN_MEDIA_CATALOG_READY, count, first_id);
}

static void show(nn_media_app_t *app, nn_model_media_kind_t kind)
{
    nn_media_app_show(app, kind);
    RELEASE(host.channels);
    RELEASE(host.feed);
    RELEASE(host.next);
    RELEASE(host.plan);
    exercise(app);
}

static void hide(nn_media_app_t *app)
{
    nn_media_app_hide(app);
    RELEASE(host.channels);
    RELEASE(host.feed);
    RELEASE(host.next);
    RELEASE(host.plan);
    RELEASE(host.tv);
    exercise(app);
}

static void started(nn_media_app_t *app, nn_model_media_kind_t kind)
{
    CHECK(active(app));
    strcpy(host.current, nn_player_lvgl_model(ui_of(app))->report.id);
    host.playing = kind;
}

static void close_player(nn_media_app_t *app)
{
    nn_player_lvgl_action(ui_of(app), NN_PLAYER_CLOSE, 0);
    RELEASE(host.plan);
    RELEASE(host.next);
    test_advance(1000);
    CHECK(nn_player_lvgl_model(ui_of(app))->phase == NN_PLAYER_CLOSED);
    exercise(app);
}

static void adopt(nn_media_app_t *app, nn_model_media_kind_t kind, const char *id)
{
    char *own = take(TEXT);
    strcpy(own, id);
    CHECK(nn_media_app_adopt(app, kind, own, own));
    lose(own, TEXT);
    started(app, kind);
    exercise(app);
}

static void drawer_filter(nn_media_app_t *app, int32_t index)
{
    lv_obj_t *chips = lv_obj_get_child(nn_player_lvgl_drawer(ui_of(app)), 1);
    lv_obj_send_event(lv_obj_get_child(chips, index), LV_EVENT_CLICKED, NULL);
    exercise(app);
}

/* 40 to 3, 3 to 40, to nothing and back, whichever part shows the list. */
static void sizes(nn_media_app_t *app)
{
    STEP; CHECK(channels(app, 40, 0) && channels(app, 3, 0) && channels(app, 40, 0));
    STEP; CHECK(channels(app, 40, 0)); /* The same channels in place. */
    STEP; CHECK(channels(app, 3, 100) && channels(app, 0, 0) && channels(app, 40, 0));
    STEP; CHECK(channels(app, 60, 20) && channels(app, 40, 0));
}

static const nn_media_catalog_state_t failures[] = { NN_MEDIA_CATALOG_LOADING, NN_MEDIA_CATALOG_EMPTY,
    NN_MEDIA_CATALOG_OFFLINE, NN_MEDIA_CATALOG_ERROR };
enum { FAILURES = sizeof(failures) / sizeof(*failures) };

static void list_screen(nn_media_app_t *app)
{
    show(app, NN_MODEL_MEDIA_KIND_TV);
    sizes(app);
    for (size_t filter = 0; filter < 4; filter++) {
        STEP; CHECK(nn_media_app_filter(app, filter));
        exercise(app);
        STEP; CHECK(channels(app, 40, 0)); /* In place, with the other tiles hidden. */
        STEP; CHECK(channels(app, 3, 0) && channels(app, 40, 0));
    }
    for (int i = 0; i < FAILURES; i++) {
        STEP; CHECK(offer(app, NN_MODEL_MEDIA_KIND_TV, failures[i], 0, 0) && channels(app, 40, 0));
    }
}

static void player_screen(nn_media_app_t *app)
{
    lv_obj_update_layout(nn_media_app_root(app));
    CHECK(nn_media_app_open(app, 1));
    started(app, NN_MODEL_MEDIA_KIND_TV);
    STEP; CHECK(channels(app, 40, 0)); /* While the picture still zooms. */
    sizes(app);
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_CHANNELS);
    exercise(app);
    sizes(app);
    for (int32_t filter = 0; filter < 4; filter++) {
        STEP; drawer_filter(app, filter);
        CHECK(channels(app, 40, 0));
        CHECK(channels(app, 3, 0) && channels(app, 40, 0));
    }
    drawer_filter(app, 0);
    for (int i = 0; i < FAILURES; i++) { STEP; CHECK(!offer(app, NN_MODEL_MEDIA_KIND_TV, failures[i], 0, 0)); }
    STEP; CHECK(channels(app, 0, 0));
    for (int i = 0; i < FAILURES; i++) { STEP; CHECK(offer(app, NN_MODEL_MEDIA_KIND_TV, failures[i], 0, 0)); }
    STEP; CHECK(channels(app, 40, 0));
    strcpy(host.current, "ch-7");
    report(app, NN_MODEL_PLAYER_STATE_SWITCHING);
    exercise(app);

    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_SCHEDULE);
    send_schedule(app);
    exercise(app);
    send_schedule(app);
    sizes(app);
    strcpy(host.current, "ch-8"); /* From outside, so the schedule closes. */
    report(app, NN_MODEL_PLAYER_STATE_SWITCHING);
    RELEASE(host.plan);
    exercise(app);
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_SCHEDULE);
    send_schedule(app);
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_MORE);
    RELEASE(host.plan);
    exercise(app);
    sizes(app);
}

/* The feed on screen and the channels of a TV session over it are released on their own. */
static void both_kinds(nn_media_app_t *app)
{
    const nn_model_media_kind_t tv = NN_MODEL_MEDIA_KIND_TV, yt = NN_MODEL_MEDIA_KIND_YT;
    show(app, yt);
    STEP; CHECK(offer(app, yt, NN_MEDIA_CATALOG_READY, 12, 0) && !channels(app, 3, 0));
    adopt(app, tv, "ch-1");
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_CHANNELS);
    sizes(app);
    STEP; CHECK(!offer(app, yt, NN_MEDIA_CATALOG_READY, 6, 0));
    close_player(app);
    STEP; CHECK(nn_media_app_info(app).count == 12); /* Twelve cards of the first feed. */
    lv_obj_update_layout(nn_media_app_root(app));
    CHECK(nn_media_app_open(app, 2));
    started(app, yt);
    CHECK(!strcmp(host.current, "ch-2"));
    exercise(app);
    STEP; CHECK(!channels(app, 3, 0));
    close_player(app);

    /* New feeds leave the channels alone. */
    STEP; CHECK(offer(app, yt, NN_MEDIA_CATALOG_READY, 3, 0) && offer(app, yt, NN_MEDIA_CATALOG_LOADING, 0, 0));
    STEP; CHECK(offer(app, yt, NN_MEDIA_CATALOG_READY, 6, 50));
    host.loads = 0;
    adopt(app, tv, "ch-5");
    CHECK(!host.loads && host.channels);
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_CHANNELS);
    exercise(app);
    STEP; CHECK(channels(app, 3, 0));
    show(app, tv); /* From one kind to the other while TV plays. */
    STEP; CHECK(!offer(app, yt, NN_MEDIA_CATALOG_READY, 6, 0) && channels(app, 3, 0));
    show(app, yt);
    host.loads = 0;
    adopt(app, tv, "ch-5");
    CHECK(host.loads == 1);
}

static void send_topics(nn_media_app_t *app, unsigned count)
{
    typedef struct { char ids[8][TEXT], titles[8][TEXT]; nn_model_video_topic_t topics[8]; nn_model_video_topics_t all; } own_t;
    own_t *own = take(sizeof(*own));
    for (unsigned i = 0; i < count; i++) {
        lv_snprintf(own->ids[i], TEXT, "topic-%u", i);
        lv_snprintf(own->titles[i], TEXT, "Topic %u", i);
        own->topics[i] = (nn_model_video_topic_t){ .id = own->ids[i], .title = own->titles[i] };
    }
    own->all = (nn_model_video_topics_t){ .topics = own->topics, .topics_count = count };
    nn_media_app_set_topics(app, &own->all);
    lose(own, sizeof(*own));
    exercise(app);
}

static bool next_videos(nn_media_app_t *app, const char *id, nn_media_catalog_state_t state, size_t count)
{
    list_t *next = host.offered = make_list(count, 20);
    char *own = take(TEXT);
    strcpy(own, id);
    const bool accepted = nn_media_app_next(app, own, state, state == NN_MEDIA_CATALOG_READY ? &next->feed : NULL);
    lose(own, TEXT);
    host.offered = NULL;
    if (accepted) {
        RELEASE(host.next);
        host.next = next;
    } else {
        RELEASE(next);
    }
    exercise(app);
    return accepted;
}

static void switch_video(nn_media_app_t *app, unsigned id)
{
    list_t *one = make_list(1, id);
    CHECK(nn_media_app_switch(app, one->videos));
    RELEASE(host.next);
    strcpy(host.current, one->ids[0]);
    RELEASE(one);
    CHECK(!strcmp(host.current, nn_player_lvgl_model(ui_of(app))->report.id));
    exercise(app);
}

static void send_notice(nn_media_app_t *app, nn_model_media_notice_kind_t kind, uint64_t seconds)
{
    char *title = take(TEXT);
    strcpy(title, "Another one");
    nn_model_media_notice_t *notice = take(sizeof(*notice));
    *notice = (nn_model_media_notice_t){ .kind = kind, .has_title = true, .title = title, .seconds = seconds };
    nn_media_app_notice(app, notice);
    lose(title, TEXT);
    lose(notice, sizeof(*notice));
}

/* The feed, the next videos and everything that is copied for a video. */
static void video_screen(nn_media_app_t *app)
{
    const nn_model_media_kind_t yt = NN_MODEL_MEDIA_KIND_YT;
    const nn_media_catalog_state_t ready = NN_MEDIA_CATALOG_READY;
    send_topics(app, 8);
    show(app, yt);
    STEP; CHECK(offer(app, yt, ready, 12, 0) && offer(app, yt, ready, 60, 0) && offer(app, yt, ready, 12, 0));
    host.names = host.serial;
    STEP; CHECK(offer(app, yt, ready, 12, 0));
    lv_obj_t *card = lv_obj_get_child(nn_media_app_results(app), 5);
    STEP; CHECK(offer(app, yt, ready, 12, 0)); /* The same videos with other pictures, in place. */
    CHECK(card == lv_obj_get_child(nn_media_app_results(app), 5));
    STEP; CHECK(offer(app, yt, ready, 11, 0) && offer(app, yt, ready, 12, 0));
    host.names = 0;
    for (int i = 0; i < FAILURES; i++) { STEP; CHECK(offer(app, yt, failures[i], 0, 0) && offer(app, yt, ready, 12, 0)); }
    STEP; CHECK(nn_media_app_filter(app, 9) && !strcmp(host.topic, "topic-7"));
    exercise(app);
    STEP; CHECK(offer(app, yt, ready, 12, 0));
    send_topics(app, 3); /* The topic on screen is gone. */
    CHECK(!*host.topic);
    STEP; CHECK(offer(app, yt, ready, 12, 0));

    lv_obj_update_layout(nn_media_app_root(app));
    CHECK(nn_media_app_open(app, 1));
    started(app, yt);
    STEP; CHECK(next_videos(app, "ch-1", ready, 40) && !next_videos(app, "ch-2", ready, 3)); /* While it zooms. */
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_NEXT);
    exercise(app);
    STEP; CHECK(next_videos(app, "ch-1", ready, 40) && next_videos(app, "ch-1", ready, 3) && next_videos(app, "ch-1", ready, 60));
    for (int i = 0; i < FAILURES; i++) {
        STEP; CHECK(next_videos(app, "ch-1", failures[i], 0) && next_videos(app, "ch-1", ready, 12));
    }
    STEP; switch_video(app, 7); /* Under the open drawer. */
    STEP; CHECK(!next_videos(app, "ch-1", ready, 3) && next_videos(app, "ch-7", ready, 9));
    STEP; CHECK(!offer(app, yt, ready, 3, 0));
    for (int kind = NN_MODEL_MEDIA_NOTICE_KIND_NONE; kind <= NN_MODEL_MEDIA_NOTICE_KIND_STILL_WATCHING; kind++) {
        STEP; send_notice(app, (nn_model_media_notice_kind_t)kind, 5);
        exercise(app);
        send_notice(app, (nn_model_media_notice_kind_t)kind, 4);
        exercise(app);
    }
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_NEXT);
    exercise(app);
    STEP; switch_video(app, 8);
    STEP; CHECK(next_videos(app, "ch-8", ready, 9));
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_NEXT);
    nn_media_app_filter(app, 0);
    exercise(app);
    STEP; close_player(app);
    CHECK(nn_media_app_info(app).count == 12);
    CHECK(nn_media_app_filter(app, 1)); /* The recent videos are asked for again after a video. */
    STEP; CHECK(offer(app, yt, ready, 12, 0));
    CHECK(nn_media_app_open(app, 0));
    started(app, yt);
    host.topic_loads = 0;
    STEP; CHECK(next_videos(app, "ch-0", ready, 9));
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_NEXT);
    STEP; close_player(app);
    CHECK(host.topic_loads == 1 && nn_media_app_info(app).count == 12);
    STEP; CHECK(offer(app, yt, ready, 12, 0) && nn_media_app_open(app, 0));
    started(app, yt);
    STEP; CHECK(next_videos(app, "ch-0", ready, 9));
    nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_NEXT);
    send_notice(app, NN_MODEL_MEDIA_NOTICE_KIND_NEXT, 5);
    STEP; hide(app); /* In the middle of everything. */
}

void test_media_lifetime(void)
{
    for (int variant = 0; variant < 2; variant++) {
        memset(&host, 0, sizeof(host));
        host.device = (nn_model_media_device_t){ .has_now_s = true, .now_s = 600, .online = true,
            .volume = { .ready = true, .max = 100, .step = 5 } };
        const nn_media_config_t config = { .image = find, .load = count_load, .load_topic = count_topic, .watched = watched, .reduced_motion = variant };
        nn_media_app_t *app = nn_media_app_create(lv_layer_top(), &config);
        STEP; exercise(app); /* Hidden. */
        list_screen(app);
        player_screen(app);
        STEP; close_player(app);
        STEP; hide(app);
        adopt(app, NN_MODEL_MEDIA_KIND_TV, "ch-1");
        nn_player_lvgl_show(ui_of(app), NN_PLAYER_OVERLAY_CHANNELS);
        sizes(app);
        STEP; hide(app); /* In the middle of the drawer. */
        send_tv(app);
        nn_media_app_hide(app); /* Hidden already, so the TV state stays borrowed and is used below. */
        both_kinds(app);
        STEP; hide(app);
        video_screen(app);
        STEP; show(app, NN_MODEL_MEDIA_KIND_TV);
        nn_media_app_destroy(app);
        RELEASE(host.tv);
        test_advance(1000);
    }
    puts("ok   F21 lifetime: every release of the ownership table, with released data out of reach");
}
