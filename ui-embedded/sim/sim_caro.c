/* Reference pictures of the Caro screen. The positions are fixed: there is no game in the design system. */
#include "sim_caro.h"
#include "nn_caro_app.h"

typedef enum { NEW, AIM, THINKING, WON, LOST, LOADING, FAILED } scene_t;

/* The same game as design/contracts/caro-mock.js. */
static const char *const middle[NN_CARO_SIZE] = {
    "...............",
    "...............",
    "...............",
    "....o..........",
    ".....x.o.......",
    ".....oxx.......",
    "....oxxxo......",
    ".....oox.......",
    "......xoo......",
    ".....x.o.......",
    "....o...x......",
    "...............",
    "...............",
    "...............",
    "...............",
};
static const int16_t won[] = { NN_CARO_CELL(4, 5), NN_CARO_CELL(5, 6), NN_CARO_CELL(6, 7), NN_CARO_CELL(7, 8), NN_CARO_CELL(8, 9) };
static const int16_t lost[] = { NN_CARO_CELL(5, 5), NN_CARO_CELL(6, 6), NN_CARO_CELL(7, 7), NN_CARO_CELL(8, 8), NN_CARO_CELL(9, 9) };

static void game(nn_caro_state_t *state, scene_t scene)
{
    *state = (nn_caro_state_t){ .phase = NN_CARO_YOUR_TURN, .level = NN_CARO_MEDIUM, .last = NN_CARO_NONE, .wins = 3, .losses = 2 };
    if (scene == NEW) return;
    for (int i = 0; i < NN_CARO_CELLS; i++) {
        const char c = middle[i / NN_CARO_SIZE][i % NN_CARO_SIZE];
        state->cells[i] = c == 'x' ? NN_CARO_X : c == 'o' ? NN_CARO_O : NN_CARO_EMPTY;
    }
    state->can_undo = true;
    state->last = NN_CARO_CELL(10, 4);
    if (scene == THINKING) {
        state->phase = NN_CARO_THINKING;
        state->last = NN_CARO_CELL(10, 8);
        state->can_undo = false;
    }
    if (scene == FAILED) state->phase = NN_CARO_FAILED;
    if (scene != WON && scene != LOST) return;
    const int16_t *line = scene == WON ? won : lost;
    for (int i = 0; i < 5; i++) {
        state->cells[line[i]] = scene == WON ? NN_CARO_X : NN_CARO_O;
        state->line[i] = line[i];
    }
    state->line_count = 5;
    state->last = line[3];
    state->phase = scene == WON ? NN_CARO_WON : NN_CARO_LOST;
    if (scene == WON) state->wins++;
    else state->losses++;
}

static void controls(void *context) { (void)context; }

static void build(lv_obj_t *screen, scene_t scene, bool vi)
{
    lv_obj_remove_style_all(screen);
    const nn_caro_config_t config = { .vi = vi, .controls = controls };
    nn_caro_app_t *app = nn_caro_app_create(screen, &config);
    const nn_model_media_device_t device = { .has_now_s = true, .now_s = 1766500980u, .utc_offset_minutes = 420, .online = true };
    nn_caro_app_set_device(app, &device);
    nn_caro_app_show(app);
    if (scene == LOADING) return;
    nn_caro_state_t state;
    game(&state, scene);
    nn_caro_app_set_state(app, &state);
    if (scene == AIM) nn_caro_app_aim(app, NN_CARO_CELL(7, 8));
}

#define SCENE(name, scene, vi) \
    void sim_caro_##name(lv_obj_t *screen, const nn_specimen_config_t *config) { (void)config; build(screen, scene, vi); }

SCENE(new, NEW, true)
SCENE(aim, AIM, true)
SCENE(thinking, THINKING, true)
SCENE(won, WON, true)
SCENE(lost, LOST, true)
SCENE(loading, LOADING, true)
SCENE(failed, FAILED, true)
SCENE(aim_en, AIM, false)
SCENE(won_en, WON, false)
