/* The Game tile and the game screen: the promises that the firmware builds on. */
#include "test_player.h"
#include "nn_dialog.h"
#include "nn_toast.h"
#include "../app/nn_chat_internal.h"
#include "../app/nn_chat_copy.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL game:%d %s\n", __LINE__, #expr); exit(1); } } while (0)

static struct {
    nn_chat_app_t *chat;
    unsigned opens;
    bool show_inside;
} host;
static uint16_t frame[TEST_WIDTH * TEST_HEIGHT];
static uint16_t pictures[128 * 1024]; /* 256 KB, all that the firmware has for them. */

static void open_game(void *ctx)
{
    CHECK(ctx == &host);
    host.opens++;
    if (host.show_inside) CHECK(nn_chat_app_game_show(host.chat));
}

static nn_hal_wall_time_t no_clock(void *context)
{
    LV_UNUSED(context);
    return (nn_hal_wall_time_t){0};
}

static void poll(void)
{
    test_advance(20);
    nn_chat_app_poll(host.chat, lv_tick_get());
}
static void event(nn_chat_event_kind_t kind)
{
    nn_chat_app_event(host.chat, &(nn_chat_event_t){ .kind = kind }, lv_tick_get());
    poll();
}

static lv_obj_t *find(lv_obj_t *root, const char *text)
{
    if (lv_obj_is_hidden(root)) return NULL;
    if (lv_obj_check_type(root, &lv_label_class) && !strcmp(lv_label_get_text(root), text)) return root;
    for (int32_t i = 0; i < (int32_t)lv_obj_get_child_count(root); i++) {
        lv_obj_t *found = find(lv_obj_get_child(root, i), text);
        if (found) return found;
    }
    return NULL;
}
static lv_obj_t *button(lv_obj_t *root, const char *text)
{
    lv_obj_t *label = find(root, text);
    CHECK(label);
    return lv_obj_get_parent(label);
}
static lv_obj_t *tile(void) { return find(host.chat->screen, "Game"); }

static bool says(const char *text) { return nn_toast_is_open() && find(lv_layer_top(), text); }
static void no_toast(void)
{
    nn_toast_dismiss();
    test_advance(1000);
    CHECK(!nn_toast_is_open());
}

static void test_registry(const nn_hal_t *hal, const nn_chat_game_config_t *game)
{
    static const nn_chat_app_id_t only[] = { NN_CHAT_APP_GAME };
    lv_obj_t *screen = lv_obj_create(NULL);
    nn_chat_config_t config = { .request_ms = 1000, .apps = only, .app_count = 1 };
    CHECK(!nn_chat_app_create(screen, hal, &config)); /* The tile needs its adapter, and the adapter its callback. */
    const nn_chat_game_config_t empty = { 0 };
    config.game = &empty;
    CHECK(!nn_chat_app_create(screen, hal, &config));

    /* Nine apps with a hidden one fit on one page. Without the game a second page closes under the user. */
    static const nn_chat_app_id_t nine[] = { NN_CHAT_APP_CHAT, NN_CHAT_APP_SETTINGS, NN_CHAT_APP_WIFI, NN_CHAT_APP_CALENDAR,
        NN_CHAT_APP_CLOCK, NN_CHAT_APP_CONTROLS, NN_CHAT_APP_VOLUME, NN_CHAT_APP_MUTE, NN_CHAT_APP_GAME };
    config = (nn_chat_config_t){ .request_ms = 1000, .apps = nine, .app_count = 9, .game = game };
    lv_screen_load(screen);
    host.chat = nn_chat_app_create(screen, hal, &config);
    CHECK(host.chat && nn_chat_app_count(host.chat) == 8);
    event(NN_CHAT_APPS);
    const nn_chat_event_t second = { .kind = NN_CHAT_APP_PAGE, .data.index = 1 };
    nn_chat_app_event(host.chat, &second, lv_tick_get());
    CHECK(host.chat->model.app_page == 0);
    nn_chat_app_set_game_available(host.chat, true);
    nn_chat_app_event(host.chat, &second, lv_tick_get());
    poll();
    CHECK(host.chat->model.app_page == 1 && tile());
    nn_chat_app_set_game_available(host.chat, false);
    poll();
    CHECK(host.chat->model.app_page == 0 && !tile() && find(screen, "Chat"));
    lv_screen_load(lv_obj_create(NULL));
    lv_obj_delete(screen);

    /* Without a game the calls do nothing. */
    screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    config = (nn_chat_config_t){ .request_ms = 1000 };
    host.chat = nn_chat_app_create(screen, hal, &config);
    nn_chat_app_set_game_available(host.chat, true);
    nn_chat_app_game_failed(host.chat, NN_CHAT_GAME_BUSY);
    size_t count = 1;
    CHECK(!nn_chat_app_game_show(host.chat) && !nn_chat_app_game_keys(host.chat, &count) && !count);
    nn_chat_app_game_hide(host.chat);
    event(NN_CHAT_APPS);
    CHECK(!tile() && !nn_toast_is_open());
    lv_screen_load(lv_obj_create(NULL));
    lv_obj_delete(screen);
}

static lv_obj_t *start(const nn_hal_t *hal, const nn_chat_game_config_t *game, const nn_media_config_t *media)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    const nn_chat_config_t config = { .request_ms = 1000, .idle_ms = 60000, .game = game, .media = media };
    host.chat = nn_chat_app_create(screen, hal, &config);
    CHECK(host.chat);
    const nn_chat_event_t online = { .kind = NN_CHAT_NETWORK, .data.network = { NN_CHAT_CONNECTED, true, "Lab", "Lab" } };
    nn_chat_app_event(host.chat, &online, lv_tick_get());
    event(NN_CHAT_APPS);
    CHECK(!tile());
    nn_chat_app_set_game_available(host.chat, true);
    poll();
    CHECK(tile());
    host.opens = 0;
    return screen;
}
static void stop(lv_obj_t *screen)
{
    lv_screen_load(lv_obj_create(NULL));
    lv_obj_delete(screen);
    test_advance(500);
}

static bool touching(lv_area_t a, lv_area_t b) { return a.x1 <= b.x2 && b.x1 <= a.x2 && a.y1 <= b.y2 && b.y1 <= a.y2; }
static bool within(lv_area_t a, lv_area_t b) { return a.x1 >= b.x1 && a.x2 <= b.x2 && a.y1 >= b.y1 && a.y2 <= b.y2; }
static bool vertical(nn_game_key_t key) { return key == NN_GAME_KEY_UP || key == NN_GAME_KEY_DOWN; }
static bool horizontal(nn_game_key_t key) { return key == NN_GAME_KEY_LEFT || key == NN_GAME_KEY_RIGHT; }

/* The rules that the touch task and the frame writer of the firmware rely on. */
static void test_areas(const nn_game_pad_key_t *keys)
{
    static const lv_area_t sides[] = { { 0, 0, 219, 479 }, { 580, 0, 799, 479 } };
    for (int i = 0; i < NN_GAME_KEY_COUNT; i++) {
        const nn_game_pad_key_t *a = &keys[i];
        const int side = i == NN_GAME_KEY_FIRE || i == NN_GAME_KEY_SOFT_RIGHT || i == NN_GAME_KEY_EXIT;
        CHECK((int)a->key == i && within(a->draw, a->touch) && within(a->touch, sides[side]));
        CHECK(a->draw.x1 % 2 == 0 && a->draw.x2 % 2 && a->touch.x1 % 2 == 0 && a->touch.x2 % 2);
        const int32_t smallest = nn_ui_tokens()->hit_area_min;
        CHECK(lv_area_get_width(&a->touch) >= smallest && lv_area_get_height(&a->touch) >= smallest);
        for (int j = 0; j < i; j++) {
            const nn_game_pad_key_t *b = &keys[j];
            CHECK(!touching(a->draw, b->draw));
            const bool corner = (vertical(a->key) && horizontal(b->key)) || (horizontal(a->key) && vertical(b->key));
            CHECK(touching(a->touch, b->touch) == corner);
        }
    }
    lv_area_t alone = keys[NN_GAME_KEY_EXIT].touch;
    lv_area_increase(&alone, 12, 12);
    for (int i = 0; i < NN_GAME_KEY_EXIT; i++) CHECK(!touching(alone, keys[i].touch));
}

static size_t picture_pixels(const nn_game_pad_key_t *key)
{
    return (size_t)lv_area_get_width(&key->draw) * (size_t)lv_area_get_height(&key->draw);
}

static void test_pictures(const nn_game_pad_key_t *keys)
{
    test_frame(frame);
    lv_obj_invalidate(lv_screen_active());
    lv_obj_invalidate(lv_layer_top());
    lv_refr_now(NULL);
    test_frame(NULL);
    const unsigned draws = test_flushes();
    size_t used = 0;
    for (int i = 0; i < NN_GAME_KEY_COUNT; i++) {
        const size_t pixels = picture_pixels(&keys[i]), bytes = pixels * 2;
        const uint16_t *looks[NN_GAME_LOOK_COUNT] = { 0 };
        for (int look = 0; look < NN_GAME_LOOK_COUNT; look++) {
            uint16_t *out = pictures + used;
            if (look == NN_GAME_LOOK_HOLD && i != NN_GAME_KEY_EXIT) {
                CHECK(!nn_chat_app_game_picture(host.chat, (nn_game_key_t)i, NN_GAME_LOOK_HOLD, out, bytes));
                continue;
            }
            CHECK(used + pixels <= sizeof(pictures) / sizeof(*pictures));
            CHECK(!nn_chat_app_game_picture(host.chat, (nn_game_key_t)i, (nn_game_look_t)look, out, bytes - 1));
            CHECK(nn_chat_app_game_picture(host.chat, (nn_game_key_t)i, (nn_game_look_t)look, out, bytes));
            looks[look] = out;
            used += pixels;
        }
        const lv_area_t *draw = &keys[i].draw;
        const size_t row = (size_t)lv_area_get_width(draw);
        for (int32_t y = draw->y1; y <= draw->y2; y++)
            CHECK(!memcmp(frame + y * TEST_WIDTH + draw->x1, looks[0] + (size_t)(y - draw->y1) * row, row * 2));
        /* The corners keep the side, and the looks differ. */
        const uint16_t side = frame[draw->y1 * TEST_WIDTH + draw->x1 - 2];
        CHECK(looks[0][0] == side && looks[1][0] == side && looks[1][pixels - 1] == side);
        CHECK(memcmp(looks[0], looks[1], bytes));
        if (looks[2]) CHECK(looks[2][0] == side && memcmp(looks[1], looks[2], bytes));
    }
    printf("ok   Game keys: %u bytes for all pictures\n", (unsigned)(used * 2));
    lv_refr_now(NULL);
    CHECK(test_flushes() == draws); /* Taking pictures draws nothing on the display. */
    CHECK(!nn_chat_app_game_picture(host.chat, NN_GAME_KEY_COUNT, NN_GAME_LOOK_PRESSED, pictures, sizeof(pictures)));
    CHECK(!nn_chat_app_game_picture(host.chat, NN_GAME_KEY_UP, NN_GAME_LOOK_COUNT, pictures, sizeof(pictures)));
    CHECK(!nn_chat_app_game_picture(host.chat, NN_GAME_KEY_UP, NN_GAME_LOOK_PRESSED, NULL, sizeof(pictures)));
}

/* The hint must fit, because its label would be cut in the picture without a word. */
static void test_words(bool vi)
{
    nn_game_pad_t *pad = nn_game_pad_create(lv_layer_top(), vi);
    CHECK(pad);
    lv_obj_t *label = find(nn_game_pad_root(pad), vi ? u8"THO\u00c1T" : "EXIT");
    CHECK(label && find(nn_game_pad_root(pad), vi ? u8"\u0110ang m\u1edf..." : "Opening..."));
    const char *hint = vi ? u8"GI\u1eee \u0110\u1ec2 THO\u00c1T" : "HOLD TO EXIT";
    lv_label_set_text(label, hint);
    lv_obj_update_layout(label);
    CHECK(lv_obj_get_width(label) + 2 * nn_ui_tokens()->space_sm <= lv_obj_get_width(lv_obj_get_parent(label)));
    lv_obj_delete(nn_game_pad_root(pad));
}

static void test_screen(const nn_hal_t *hal, const nn_chat_game_config_t *game)
{
    lv_obj_t *screen = start(hal, game, NULL);
    /* A tap only asks the host. The display stays, and so does the next tap. */
    host.show_inside = false;
    test_tap(button(screen, "Game"));
    CHECK(host.opens == 1 && !nn_dialog_is_open() && !nn_toast_is_open() && tile() && !lv_obj_get_child_count(lv_layer_top()));

    host.show_inside = true;
    test_tap(button(screen, "Game"));
    size_t count = 0;
    const nn_game_pad_key_t *keys = nn_chat_app_game_keys(host.chat, &count);
    CHECK(host.opens == 2 && keys && count == NN_GAME_KEY_COUNT && nn_chat_app_game_show(host.chat));
    test_areas(keys);
    test_pictures(keys);

    /* Polls and reports while it runs: an hour later it is still there, and nothing was drawn or lit on the way. */
    test_advance(500); /* The tile below ends its press. */
    const unsigned draws = test_flushes();
    for (int i = 0; i < 60; i++) {
        test_advance(60000);
        nn_chat_app_event(host.chat, &(nn_chat_event_t){ .kind = NN_CHAT_REPORT, .data.preference = { NN_CHAT_VOLUME, i } }, lv_tick_get());
        nn_chat_app_poll(host.chat, lv_tick_get());
    }
    CHECK(nn_chat_app_game_keys(host.chat, NULL) == keys && host.chat->model.launcher);
    CHECK(test_flushes() == draws);

    /* Back to Home, every pixel of it. */
    lv_memset(frame, 0xA5, sizeof(frame));
    nn_chat_app_game_hide(host.chat);
    nn_chat_app_game_hide(host.chat);
    test_frame(frame);
    poll();
    lv_refr_now(NULL);
    test_frame(NULL);
    CHECK(!nn_chat_app_game_keys(host.chat, &count) && !count && !host.chat->model.launcher && host.chat->model.route == NN_CHAT_HOME);
    CHECK(!nn_chat_app_game_picture(host.chat, NN_GAME_KEY_UP, NN_GAME_LOOK_PRESSED, pictures, sizeof(pictures)));
    for (size_t i = 0; i < TEST_WIDTH * TEST_HEIGHT; i++) CHECK(frame[i] != 0xA5A5);
    poll();
    CHECK(host.chat->bar || host.chat->footer); /* Built again, not only repainted. */

    /* The screen goes away with the game. */
    CHECK(nn_chat_app_game_show(host.chat));
    lv_obj_t *other = lv_obj_create(NULL);
    lv_screen_load(other);
    CHECK(!nn_chat_app_game_keys(host.chat, NULL) && !lv_obj_get_child_count(lv_layer_top()) && !nn_chat_app_game_show(host.chat));
    lv_screen_load(screen);
    CHECK(nn_chat_app_game_show(host.chat));
    lv_obj_delete(other);
    stop(screen);
    CHECK(!lv_obj_get_child_count(lv_layer_top()));
}

static void test_refusals(const nn_hal_t *hal, const nn_chat_game_config_t *game)
{
    const nn_media_config_t media = { .reduced_motion = true };
    lv_obj_t *screen = start(hal, game, &media);
    /* Media and the quick controls close under the game. */
    nn_media_app_show(host.chat->media, NN_MODEL_MEDIA_KIND_TV);
    event(NN_CHAT_CONTROLS);
    CHECK(host.chat->shade && nn_chat_app_game_show(host.chat) && !host.chat->shade);
    CHECK(!nn_media_app_info(host.chat->media).visible);
    nn_chat_app_game_hide(host.chat);
    poll();
    CHECK(!host.chat->shade && !host.chat->model.panel);

    /* A conversation keeps the display. */
    nn_chat_event_t turn = { .kind = NN_CHAT_PHASE, .data.phase = { 1, 1, NN_CHAT_LISTENING } };
    nn_chat_app_event(host.chat, &turn, lv_tick_get());
    poll();
    CHECK(!nn_chat_app_game_show(host.chat) && !nn_chat_app_game_keys(host.chat, NULL) && host.chat->model.route == NN_CHAT_CHAT);
    turn.data.phase.voice = NN_CHAT_IDLE;
    nn_chat_app_event(host.chat, &turn, lv_tick_get());
    stop(screen);
}

/* EXIT is held to leave, so a finger is often still down when the screen goes. It must not press what is behind. */
static void test_held_finger(const nn_hal_t *hal, const nn_chat_game_config_t *game)
{
    enum { HIDE, FAILED, LEFT, WAYS };
    static const lv_point_t behind[] = { { 760, 32 }, { 690, 240 }, { 110, 172 } }; /* Clock, calendar and a tile. */
    for (unsigned i = 0; i < 3 * WAYS * 2; i++) {
        const lv_point_t at = behind[i % 3];
        const unsigned way = i / 3 % WAYS;
        const bool seen = i >= 3 * WAYS; /* LVGL may have read the finger before it stopped. */
        lv_obj_t *screen = start(hal, game, NULL);
        if (i % 2) event(NN_CHAT_NAV);
        CHECK(nn_chat_app_game_show(host.chat));
        if (seen) test_finger(at.x, at.y, true);
        lv_obj_t *other = NULL;
        if (way == HIDE) nn_chat_app_game_hide(host.chat);
        else if (way == FAILED) nn_chat_app_game_failed(host.chat, NN_CHAT_GAME_STOPPED);
        else {
            other = lv_obj_create(NULL);
            lv_screen_load(other);
            lv_screen_load(screen);
        }
        const bool launcher = host.chat->model.launcher;
        test_finger(at.x, at.y, true); /* LVGL reads the touch before the next poll. */
        poll();
        test_finger(at.x, at.y, true);
        test_finger(at.x, at.y, false);
        poll();
        const nn_chatbot_t *s = nn_chat_app_state(host.chat);
        CHECK(s->route == NN_CHAT_HOME && s->launcher == launcher && !s->panel && !s->calendar && !host.opens);
        /* The next contact counts. */
        no_toast();
        event(NN_CHAT_APPS);
        host.show_inside = false;
        test_tap(button(screen, "Game"));
        CHECK(host.opens == 1);
        if (other) lv_obj_delete(other);
        stop(screen);
    }
}

/* What starts while the game runs. The host watches for it, and hide decides who gets the display. */
static void test_started_meanwhile(const nn_hal_t *hal, const nn_chat_game_config_t *game)
{
    const nn_media_config_t media = { .reduced_motion = true };
    lv_obj_t *screen = start(hal, game, &media);
    event(NN_CHAT_NAV);
    CHECK(!host.chat->model.launcher && nn_chat_app_game_show(host.chat));
    nn_media_app_show(host.chat->media, NN_MODEL_MEDIA_KIND_TV);
    poll();
    CHECK(nn_media_app_info(host.chat->media).visible);
    nn_chat_app_game_hide(host.chat);
    CHECK(!nn_media_app_info(host.chat->media).visible);
    poll();

    CHECK(nn_chat_app_game_show(host.chat));
    nn_chat_event_t turn = { .kind = NN_CHAT_PHASE, .data.phase = { 1, 1, NN_CHAT_LISTENING } };
    nn_chat_app_event(host.chat, &turn, lv_tick_get());
    poll();
    CHECK(nn_chat_app_game_keys(host.chat, NULL) && nn_chat_active(nn_chat_app_state(host.chat)));
    nn_chat_app_game_hide(host.chat);
    poll();
    CHECK(host.chat->model.route == NN_CHAT_CHAT && nn_chat_active(nn_chat_app_state(host.chat)));
    turn.data.phase.voice = NN_CHAT_IDLE;
    nn_chat_app_event(host.chat, &turn, lv_tick_get());

    event(NN_CHAT_NAV);
    event(NN_CHAT_APPS);
    CHECK(nn_chat_app_game_show(host.chat));
    const nn_chat_event_t update = { .kind = NN_CHAT_OPERATION, .data.operation = NN_CHAT_UPGRADING };
    nn_chat_app_event(host.chat, &update, lv_tick_get());
    poll();
    CHECK(nn_chat_app_game_keys(host.chat, NULL) && nn_chat_app_state(host.chat)->operation);
    nn_chat_app_game_hide(host.chat);
    poll();
    CHECK(host.chat->model.operation && find(screen, bot_copy[BOT_UPGRADE][0]) && !tile());
    stop(screen);
}

static size_t allocations(void)
{
    lv_mem_monitor_t memory;
    lv_mem_monitor(&memory);
    return memory.used_cnt;
}

/* From no memory at all to enough: no screen and nothing left behind, or a whole screen. */
static void test_little_memory(void)
{
    enum { HOLE = 64 * 1024, STEP = 256, LARGEST = 4096, SMALLEST = 8, BLOCKS = 20000 };
    static void *blocks[BLOCKS];
    lv_obj_t *root = lv_obj_create(lv_layer_top());
    nn_game_pad_t *pad = nn_game_pad_create(root, false);
    CHECK(pad);
    const uint32_t whole = lv_obj_get_child_count(nn_game_pad_root(pad));
    lv_mem_monitor_t before, after;
    lv_mem_monitor(&before);
    lv_obj_delete(nn_game_pad_root(pad)); /* The root keeps its list of children. */
    lv_mem_monitor(&after);
    const unsigned taken = (unsigned)(after.free_size - before.free_size);

    void *hole = lv_malloc(HOLE);
    size_t count = 0;
    CHECK(hole);
    for (size_t size = LARGEST; size >= SMALLEST; size /= 2)
        while (count < BLOCKS && (blocks[count] = lv_malloc(size)) != NULL) count++;
    CHECK(count < BLOCKS);
    lv_free(hole);
    size_t enough = 0;
    for (size_t room = 0; room < HOLE; room += STEP) {
        void *plug = lv_malloc(HOLE - room);
        CHECK(plug);
        const size_t used = allocations();
        pad = nn_game_pad_create(root, false);
        if (pad) {
            CHECK(lv_obj_get_child_count(nn_game_pad_root(pad)) == whole && find(nn_game_pad_root(pad), "EXIT"));
            lv_obj_delete(nn_game_pad_root(pad));
            if (!enough) enough = room;
        }
        CHECK(allocations() == used && !lv_obj_get_child_count(root));
        lv_free(plug);
    }
    while (count) lv_free(blocks[--count]);
    lv_obj_delete(root);
    CHECK(pad && taken * 3 / 2 < enough); /* It is refused long before LVGL itself would fail. */
    printf("ok   Game screen: takes %u bytes, refused below %u\n", taken, (unsigned)enough);
}

static void test_reasons(const nn_hal_t *hal, nn_chat_game_config_t game)
{
    static const char *const texts[NN_CHAT_GAME_FAILURE_COUNT][2] = {
        { "Not enough memory for the game. Try again later.",
          u8"Kh\u00f4ng \u0111\u1ee7 b\u1ed9 nh\u1edb \u0111\u1ec3 m\u1edf game. Th\u1eed l\u1ea1i sau." },
        { "The device is busy. Try again later.", u8"M\u00e1y \u0111ang b\u1eadn. Th\u1eed l\u1ea1i sau." },
        { "The game file is missing or damaged.", u8"T\u1ec7p game b\u1ecb thi\u1ebfu ho\u1eb7c b\u1ecb h\u1ecfng." },
        { "The game stopped unexpectedly.", u8"Game \u0111\u00e3 d\u1eebng \u0111\u1ed9t ng\u1ed9t." },
    };
    for (int vi = 0; vi < 2; vi++) {
        game.vi = vi;
        lv_obj_t *screen = start(hal, &game, NULL);
        for (int reason = 0; reason < NN_CHAT_GAME_FAILURE_COUNT; reason++) {
            nn_chat_app_game_failed(host.chat, (nn_chat_game_failure_t)reason);
            poll();
            CHECK(says(texts[reason][vi]) && tile());
            no_toast();
        }
        nn_chat_app_game_failed(host.chat, NN_CHAT_GAME_FAILURE_COUNT);
        CHECK(!nn_toast_is_open());
        /* After play it is told on Home, and after another screen on the way back. */
        CHECK(nn_chat_app_game_show(host.chat));
        nn_chat_app_game_failed(host.chat, NN_CHAT_GAME_STOPPED);
        poll();
        CHECK(says(texts[NN_CHAT_GAME_STOPPED][vi]) && !nn_chat_app_game_keys(host.chat, NULL) && !host.chat->model.launcher);
        no_toast();
        lv_obj_t *other = lv_obj_create(NULL);
        lv_screen_load(other);
        nn_chat_app_game_failed(host.chat, NN_CHAT_GAME_NO_FILE);
        CHECK(!nn_toast_is_open());
        lv_screen_load(screen);
        poll();
        CHECK(says(texts[NN_CHAT_GAME_NO_FILE][vi]));
        lv_obj_delete(other);
        stop(screen);
    }
}

void test_game(void)
{
    const nn_hal_t hal = { .wall_clock = no_clock };
    const nn_chat_game_config_t game = { .ctx = &host, .vi = true, .open = open_game };
    lv_indev_t *input;
    lv_display_t *display = test_plane_open(&input);
    lv_indev_set_display(input, lv_display_get_default());
    lv_display_delete(display);
    test_registry(&hal, &game);
    test_screen(&hal, &game);
    nn_ui_set_tokens(&nn_tokens_light_4in3);
    test_words(false);
    test_words(true);
    test_screen(&hal, &game);
    nn_ui_set_tokens(&nn_tokens_dark_4in3);
    test_refusals(&hal, &game);
    test_held_finger(&hal, &game);
    test_started_meanwhile(&hal, &game);
    test_little_memory();
    test_game_memory();
    test_reasons(&hal, game);
    lv_indev_delete(input);
    puts("ok   Game: tile, areas, pictures equal to the screen, polls while it runs, back to Home, every reason");
}
