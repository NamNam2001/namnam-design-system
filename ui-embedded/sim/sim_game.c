/* Reference pictures of the game: the tile, the screen, its keys as the firmware copies them, and the failures. */
#include "sim_game.h"
#include "../app/nn_chat_internal.h"

enum { NOW = 100, PIXELS = 128 * 1024 };
#define KEY(name) (1u << NN_GAME_KEY_##name)
#define ALL_KEYS ((1u << NN_GAME_KEY_COUNT) - 1)

static nn_hal_wall_time_t no_clock(void *context) { (void)context; return (nn_hal_wall_time_t){0}; }
static void open_game(void *context) { (void)context; }
static void send(void *context, nn_caro_app_t *app, const nn_caro_intent_t *intent) { (void)context; (void)app; (void)intent; }

static nn_chat_app_t *launcher(lv_obj_t *screen, bool vi)
{
    static const nn_hal_t hal = { .wall_clock = no_clock };
    const nn_chat_game_config_t game = { .vi = vi, .open = open_game };
    const nn_caro_config_t caro = { .vi = vi, .send = send };
    const nn_chat_config_t config = { .vi = vi, .request_ms = 5000, .game = &game, .caro = &caro };
    nn_chat_app_t *app = nn_chat_app_create(screen, &hal, &config);
    nn_chat_app_event(app, &(nn_chat_event_t){ .kind = NN_CHAT_NETWORK, .data.network = { NN_CHAT_CONNECTED, true, "Lab", "Lab" } }, NOW);
    nn_chat_app_event(app, &(nn_chat_event_t){ .kind = NN_CHAT_APPS }, NOW);
    nn_chat_app_set_game_available(app, true);
    nn_chat_app_poll(app, NOW);
    return app;
}

/* Puts the pictures of the keys over the screen, as the frame writer of the firmware does. */
static void play(lv_obj_t *screen, bool vi, unsigned pressed, nn_game_look_t exit)
{
    static uint16_t pixels[PIXELS];
    static lv_image_dsc_t images[NN_GAME_KEY_COUNT];
    nn_chat_app_t *app = launcher(screen, vi);
    if (!nn_chat_app_game_show(app)) return;
    size_t count, used = 0;
    const nn_game_pad_key_t *keys = nn_chat_app_game_keys(app, &count);
    for (size_t i = 0; i < count; i++) {
        if (!(pressed & (1u << i))) continue;
        const lv_area_t *draw = &keys[i].draw;
        const uint32_t width = (uint32_t)lv_area_get_width(draw), height = (uint32_t)lv_area_get_height(draw);
        const nn_game_look_t look = i == NN_GAME_KEY_EXIT ? exit : NN_GAME_LOOK_PRESSED;
        if (!nn_chat_app_game_picture(app, keys[i].key, look, pixels + used, (PIXELS - used) * 2)) return;
        images[i] = (lv_image_dsc_t){
            .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = width, .h = height, .stride = width * 2 },
            .data_size = width * height * 2, .data = (const uint8_t *)(pixels + used) };
        used += (size_t)width * height;
        lv_obj_t *image = lv_image_create(nn_game_pad_root(app->game.pad));
        lv_obj_remove_style_all(image);
        lv_image_set_src(image, &images[i]);
        lv_obj_set_pos(image, draw->x1, draw->y1);
    }
}

static void fail(lv_obj_t *screen, bool vi, nn_chat_game_failure_t reason)
{
    nn_chat_app_t *app = launcher(screen, vi);
    nn_chat_app_game_failed(app, reason);
    nn_chat_app_poll(app, NOW);
}

#define SCENE(name, call) \
    void sim_game_##name(lv_obj_t *screen, const nn_specimen_config_t *config) { (void)config; call; }

SCENE(tile, launcher(screen, true))
SCENE(opening, play(screen, true, 0, NN_GAME_LOOK_PRESSED))
SCENE(pressed, play(screen, true, ALL_KEYS, NN_GAME_LOOK_PRESSED))
SCENE(pressed_en, play(screen, false, ALL_KEYS, NN_GAME_LOOK_PRESSED))
SCENE(diagonal, play(screen, true, KEY(UP) | KEY(RIGHT) | KEY(FIRE), NN_GAME_LOOK_PRESSED))
SCENE(hold, play(screen, true, KEY(EXIT), NN_GAME_LOOK_HOLD))
SCENE(hold_en, play(screen, false, KEY(EXIT), NN_GAME_LOOK_HOLD))
SCENE(no_memory, fail(screen, true, NN_CHAT_GAME_NO_MEMORY))
SCENE(busy, fail(screen, true, NN_CHAT_GAME_BUSY))
SCENE(no_file, fail(screen, true, NN_CHAT_GAME_NO_FILE))
SCENE(stopped, fail(screen, true, NN_CHAT_GAME_STOPPED))
SCENE(stopped_en, fail(screen, false, NN_CHAT_GAME_STOPPED))
