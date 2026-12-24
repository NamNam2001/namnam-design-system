/* The Caro screen: two taps make one move, reports repaint only what they change, and the assistant can take the display. */
#include "test_player.h"
#include "nn_button.h"
#include "nn_caro_aim.h"
#include "nn_caro_app.h"
#include "nn_caro_board.h"
#include "nn_dialog.h"
#include "../app/nn_chat_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL caro:%d %s\n", __LINE__, #expr); exit(1); } } while (0)

enum { LOG = 16 };
static struct {
    nn_caro_intent_t log[LOG];
    unsigned count, controls;
    const nn_caro_state_t *answer; /* Sent from inside the callback. */
} sent;
static size_t painted;
static unsigned areas;

static void keep(void *ctx, nn_caro_app_t *app, const nn_caro_intent_t *intent)
{
    CHECK(ctx == &sent && sent.count < LOG);
    sent.log[sent.count++] = *intent;
    if (sent.answer) CHECK(nn_caro_app_set_state(app, sent.answer));
}
static void open_controls(void *ctx) { CHECK(ctx == &painted); sent.controls++; }

/* True if exactly this intent came since the last look. */
static bool got(nn_caro_intent_kind_t kind, int cell)
{
    const bool one = sent.count == 1 && sent.log[0].kind == kind && sent.log[0].cell == cell;
    sent.count = 0;
    return one;
}

static void add_area(lv_event_t *event)
{
    const lv_area_t *area = lv_event_get_param(event);
    painted += lv_area_get_size(area);
    areas++;
}

static nn_caro_state_t new_game(void)
{
    return (nn_caro_state_t){ .phase = NN_CARO_YOUR_TURN, .level = NN_CARO_MEDIUM, .last = NN_CARO_NONE };
}

static void test_pick(void)
{
    uint8_t cells[NN_CARO_CELLS] = { 0 };
    enum { P = 27 };
    CHECK(nn_caro_pick(cells, P, 0, 0) == 0 && nn_caro_pick(cells, P, P - 1, P) == NN_CARO_CELL(1, 0));
    CHECK(nn_caro_pick(cells, P, 15 * P - 1, 15 * P - 1) == 224);
    CHECK(nn_caro_pick(cells, P, 15 * P, 3) == NN_CARO_NONE && nn_caro_pick(cells, P, 3, -1) == NN_CARO_NONE);
    CHECK(nn_caro_pick(cells, 0, 3, 3) == NN_CARO_NONE);
    /* A taken cell gives way to the neighbour on the side of the finger. */
    cells[NN_CARO_CELL(5, 5)] = NN_CARO_O;
    CHECK(nn_caro_pick(cells, P, 5 * P + 24, 5 * P + 13) == NN_CARO_CELL(5, 6));
    CHECK(nn_caro_pick(cells, P, 5 * P + 2, 5 * P + 13) == NN_CARO_CELL(5, 4));
    CHECK(nn_caro_pick(cells, P, 5 * P + 13, 5 * P + 2) == NN_CARO_CELL(4, 5));
    CHECK(nn_caro_pick(cells, P, 5 * P + 26, 5 * P + 26) == NN_CARO_CELL(5, 6) ||
          nn_caro_pick(cells, P, 5 * P + 26, 5 * P + 26) == NN_CARO_CELL(6, 5) ||
          nn_caro_pick(cells, P, 5 * P + 26, 5 * P + 26) == NN_CARO_CELL(6, 6));
    cells[0] = NN_CARO_X; /* A corner has no cells outside the board. */
    CHECK(nn_caro_pick(cells, P, 13, 24) == NN_CARO_CELL(1, 0) && nn_caro_pick(cells, P, 1, 13) == NN_CARO_NONE);
    memset(cells, NN_CARO_X, sizeof(cells));
    CHECK(nn_caro_pick(cells, P, 100, 100) == NN_CARO_NONE);
}

static void test_aim(void)
{
    nn_caro_aim_t a;
    nn_caro_aim_clear(&a);
    CHECK(!nn_caro_aim_release(&a));
    nn_caro_aim_press(&a, 7);
    CHECK(a.cell == 7 && !nn_caro_aim_release(&a) && a.cell == 7);
    nn_caro_aim_press(&a, 7);
    CHECK(nn_caro_aim_release(&a) && !nn_caro_aim_release(&a));
    /* A finger that left the cell and came back was still searching. */
    nn_caro_aim_press(&a, 7);
    nn_caro_aim_move(&a, 8);
    nn_caro_aim_move(&a, 7);
    CHECK(a.cell == 7 && !nn_caro_aim_release(&a));
    nn_caro_aim_press(&a, 9);
    nn_caro_aim_move(&a, NN_CARO_NONE); /* Off the board: the last cell stays. */
    CHECK(a.cell == 9);
    nn_caro_aim_cancel(&a);
    CHECK(a.cell == 7 && !nn_caro_aim_release(&a));
    nn_caro_aim_press(&a, NN_CARO_NONE);
    CHECK(a.cell == 7 && !nn_caro_aim_release(&a));
}

/* A touch on a piece is redirected to the free cell beside it. It may aim there, but it never plays. */
static void test_redirect(void)
{
    enum { P = 27, PIECE = NN_CARO_CELL(5, 5), X = 5 * P + 24, Y = 5 * P + 13 };
    uint8_t cells[NN_CARO_CELLS] = { [PIECE] = NN_CARO_O };
    CHECK(nn_caro_cell_at(P, X, Y) == PIECE && nn_caro_cell_at(P, -1, 0) == NN_CARO_NONE);
    const int16_t beside = nn_caro_pick(cells, P, X, Y);
    nn_caro_aim_t a;
    nn_caro_aim_clear(&a);
    for (int tap = 0; tap < 3; tap++) {
        nn_caro_aim_press(&a, beside);
        nn_caro_aim_under(&a, PIECE);
        CHECK(!nn_caro_aim_release(&a) && a.cell == beside);
    }
    /* Neither does a finger that begins inside the aimed cell and slides over the piece or off the board. */
    const int16_t strays[] = { PIECE, NN_CARO_NONE };
    for (int i = 0; i < 2; i++) {
        nn_caro_aim_press(&a, beside);
        nn_caro_aim_under(&a, beside);
        nn_caro_aim_move(&a, i ? NN_CARO_NONE : beside);
        nn_caro_aim_under(&a, strays[i]);
        CHECK(!nn_caro_aim_release(&a));
    }
    nn_caro_aim_press(&a, beside);
    nn_caro_aim_under(&a, beside);
    CHECK(nn_caro_aim_release(&a));
}

static void test_state(void)
{
    nn_caro_state_t s = new_game();
    CHECK(nn_caro_valid(&s) && !nn_caro_running(&s) && !nn_caro_over(&s));
    s.cells[3] = NN_CARO_O;
    CHECK(!nn_caro_running(&s)); /* The machine opened: nothing of the player is lost. */
    s.cells[4] = NN_CARO_X;
    CHECK(nn_caro_running(&s));
    s.phase = NN_CARO_WON;
    CHECK(!nn_caro_running(&s) && nn_caro_over(&s));
#define BAD(change) do { nn_caro_state_t bad = s; bad.change; CHECK(!nn_caro_valid(&bad)); } while (0)
    BAD(cells[224] = 3);
    BAD(last = 225);
    BAD(last = -2);
    BAD(line_count = 10);
    BAD(level = NN_CARO_LEVEL_COUNT);
    BAD(phase = (nn_caro_phase_t)(NN_CARO_FAILED + 1));
    BAD(line_count = 1; bad.line[0] = -1);
}

static lv_obj_t *find(lv_obj_t *root, const char *text)
{
    if (lv_obj_has_flag(root, LV_OBJ_FLAG_HIDDEN)) return NULL;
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

static lv_obj_t *board_of(nn_caro_app_t *app) { return lv_obj_get_child(lv_obj_get_child(nn_caro_app_root(app), 1), 0); }
static lv_point_t at(nn_caro_app_t *app, int cell)
{
    lv_area_t a;
    lv_obj_update_layout(nn_caro_app_root(app));
    lv_obj_get_coords(board_of(app), &a);
    const int32_t pitch = nn_ui_tokens()->caro_board_cell;
    return (lv_point_t){ a.x1 + cell % NN_CARO_SIZE * pitch + pitch / 2, a.y1 + cell / NN_CARO_SIZE * pitch + pitch / 2 };
}
static void touch(nn_caro_app_t *app, int cell, bool down)
{
    const lv_point_t p = at(app, cell);
    test_finger(p.x, p.y, down);
}
static void tap(nn_caro_app_t *app, int cell) { touch(app, cell, true); touch(app, cell, false); }

static void test_screen(void)
{
    const nn_caro_config_t config = { .ctx = &sent, .send = keep, .control_ctx = &painted, .controls = open_controls };
    nn_caro_app_t *app = nn_caro_app_create(lv_layer_top(), &config);
    lv_obj_t *root = nn_caro_app_root(app);
    CHECK(app && !nn_caro_app_visible(app) && !lv_obj_get_child_count(root) && !sent.count);
    nn_caro_app_hide(app);
    CHECK(!sent.count);
    nn_caro_app_show(app);
    CHECK(nn_caro_app_visible(app) && got(NN_CARO_OPENED, NN_CARO_NONE) && find(root, "Opening the game"));
    tap(app, 7); /* Nothing works before the first state. */
    test_tap(button(root, "New game"));
    test_tap(button(root, "Hard"));
    CHECK(!sent.count && !nn_caro_app_aim(app, 7));

    nn_caro_state_t s = new_game();
    CHECK(nn_caro_app_set_state(app, &s) && find(root, "Your turn"));
    lv_obj_t *play = button(root, "Play");
    CHECK(lv_obj_has_state(play, LV_STATE_DISABLED));
    enum { A = NN_CARO_SIZE * 7 + 7, B = A + 1 };
    tap(app, A);
    CHECK(!sent.count && !lv_obj_has_state(play, LV_STATE_DISABLED) && find(root, "Tap it again or press Play"));
    tap(app, B); /* Another cell only moves the aim. */
    CHECK(!sent.count);
    tap(app, B);
    CHECK(got(NN_CARO_PLACE, B));
    tap(app, B); /* No second move before the answer. */
    test_tap(play);
    CHECK(!sent.count && lv_obj_has_state(play, LV_STATE_DISABLED));
    CHECK(nn_caro_app_set_state(app, &s)); /* Refused: the same state again. */
    tap(app, B);
    CHECK(got(NN_CARO_PLACE, B));

    s.cells[B] = NN_CARO_X;
    s.last = B;
    s.phase = NN_CARO_THINKING;
    CHECK(nn_caro_app_set_state(app, &s) && find(root, "Machine is thinking"));
    tap(app, A);
    CHECK(!sent.count && lv_obj_has_state(play, LV_STATE_DISABLED) && !nn_caro_app_aim(app, A));

    /* Slide, and press the button. */
    s.cells[A] = NN_CARO_O;
    s.last = A;
    s.phase = NN_CARO_YOUR_TURN;
    s.can_undo = true;
    CHECK(nn_caro_app_set_state(app, &s));
    touch(app, 20, true);
    touch(app, 21, true);
    touch(app, 36, true);
    touch(app, 36, false);
    CHECK(!sent.count);
    test_tap(play);
    CHECK(got(NN_CARO_PLACE, 36));
    CHECK(nn_caro_app_set_state(app, &s) && !nn_caro_app_aim(app, A) && !nn_caro_app_aim(app, 225));

    /* A report while the finger is down keeps the aim, unless the cell was taken. */
    CHECK(nn_caro_app_aim(app, 40));
    touch(app, 40, true);
    s.level = NN_CARO_HARD;
    s.wins = 2;
    CHECK(nn_caro_app_set_state(app, &s) && find(root, "You won 2"));
    touch(app, 40, false);
    CHECK(got(NN_CARO_PLACE, 40));
    CHECK(nn_caro_app_set_state(app, &s));
    touch(app, 40, true);
    s.cells[40] = NN_CARO_O;
    CHECK(nn_caro_app_set_state(app, &s) && lv_obj_has_state(play, LV_STATE_DISABLED));
    touch(app, 40, false);
    CHECK(!sent.count);

    test_tap(button(root, "Undo"));
    CHECK(got(NN_CARO_UNDO, NN_CARO_NONE));
    test_tap(button(root, "Hard")); /* The one in use. */
    CHECK(!sent.count);
    test_tap(button(root, "Easy"));
    CHECK(sent.count == 1 && sent.log[0].level == NN_CARO_EASY && got(NN_CARO_SET_LEVEL, NN_CARO_NONE));
    CHECK(lv_obj_has_state(button(root, "Hard"), LV_STATE_CHECKED)); /* Until a state says so. */

    /* New game asks only while a game runs. */
    test_tap(button(root, "New game"));
    CHECK(nn_dialog_is_open() && !sent.count);
    test_advance(500);
    test_tap(button(nn_dialog_active(), "Keep playing"));
    CHECK(!nn_dialog_is_open() && !sent.count);
    test_tap(button(root, "New game"));
    test_advance(500);
    test_tap(button(nn_dialog_active(), "New game"));
    CHECK(!nn_dialog_is_open() && got(NN_CARO_NEW_GAME, NN_CARO_NONE));
    s.phase = NN_CARO_LOST;
    s.line_count = 5;
    for (int i = 0; i < 5; i++) s.cells[s.line[i] = (int16_t)(100 + i)] = NN_CARO_O;
    CHECK(nn_caro_app_set_state(app, &s) && find(root, "The machine won"));
    test_tap(button(root, "New game"));
    CHECK(!nn_dialog_is_open() && got(NN_CARO_NEW_GAME, NN_CARO_NONE));

    /* A host that answers inside the callback. */
    s = new_game();
    CHECK(nn_caro_app_set_state(app, &s));
    nn_caro_state_t next = s;
    next.cells[50] = NN_CARO_X;
    next.phase = NN_CARO_THINKING;
    sent.answer = &next;
    tap(app, 50);
    tap(app, 50);
    sent.answer = NULL;
    CHECK(got(NN_CARO_PLACE, 50) && find(root, "Machine is thinking"));

    /* Back, a state while hidden, and the way back in. An open dialog goes with the screen. */
    test_tap(button(root, "New game"));
    CHECK(nn_dialog_is_open());
    nn_caro_app_hide(app);
    CHECK(!nn_dialog_is_open() && !nn_caro_app_visible(app) && got(NN_CARO_CLOSED, NN_CARO_NONE) && !lv_obj_get_child_count(root));
    next.phase = NN_CARO_YOUR_TURN;
    next.losses = 4000000000u;
    CHECK(nn_caro_app_set_state(app, &next) && !nn_caro_app_aim(app, 3));
    nn_caro_app_show(app);
    CHECK(got(NN_CARO_OPENED, NN_CARO_NONE) && find(root, "Machine won 4000000000"));
    test_tap(lv_obj_get_child(lv_obj_get_child(root, 0), -1));
    CHECK(sent.controls == 1);
    test_tap(lv_obj_get_child(lv_obj_get_child(root, 0), 0));
    CHECK(!nn_caro_app_visible(app) && got(NN_CARO_CLOSED, NN_CARO_NONE));
    nn_caro_app_show(app);
    sent.count = 0;
    test_tap(button(root, "New game"));
    CHECK(nn_dialog_is_open());
    nn_caro_app_destroy(app);
    CHECK(!nn_dialog_is_open() && !sent.count);
    test_advance(100);
}

static unsigned checked(lv_obj_t *root)
{
    unsigned count = 0;
    const char *const names[] = { "Easy", "Medium", "Hard" };
    for (int i = 0; i < 3; i++) count += lv_obj_has_state(button(root, names[i]), LV_STATE_CHECKED);
    return count;
}

static void test_review(void)
{
    const nn_caro_config_t config = { .ctx = &sent, .send = keep };
    nn_caro_app_t *app = nn_caro_app_create(lv_layer_top(), &config);
    lv_obj_t *root = nn_caro_app_root(app);
    nn_caro_app_show(app);
    sent.count = 0;
    enum { TAKEN = NN_CARO_CELL(7, 7), FREE = NN_CARO_CELL(3, 3) };
    nn_caro_state_t s = new_game();
    s.cells[TAKEN] = NN_CARO_O;
    s.cells[0] = NN_CARO_X;
    s.can_undo = true;
    s.level = NN_CARO_HARD;
    CHECK(nn_caro_app_set_state(app, &s) && checked(root) == 1);
    lv_obj_t *play = button(root, "Play");

    for (int i = 0; i < 3; i++) tap(app, TAKEN); /* Taps on a piece aim beside it. */
    CHECK(!sent.count && !lv_obj_has_state(play, LV_STATE_DISABLED));

    /* Undo and New game drop the aim, a question that is refused does not. */
    test_tap(button(root, "Undo"));
    CHECK(got(NN_CARO_UNDO, NN_CARO_NONE) && lv_obj_has_state(play, LV_STATE_DISABLED));
    tap(app, FREE);
    test_tap(button(root, "New game"));
    test_advance(500);
    test_tap(button(nn_dialog_active(), "Keep playing"));
    CHECK(!sent.count && !lv_obj_has_state(play, LV_STATE_DISABLED));
    test_tap(button(root, "New game"));
    test_advance(500);
    test_tap(button(nn_dialog_active(), "New game"));
    CHECK(got(NN_CARO_NEW_GAME, NN_CARO_NONE) && lv_obj_has_state(play, LV_STATE_DISABLED));

    /* The question goes away with the game that it is about, and stays through any other report. */
    test_tap(button(root, "New game"));
    s.wins++;
    CHECK(nn_caro_app_set_state(app, &s) && nn_dialog_is_open());
    s.phase = NN_CARO_LOST;
    CHECK(nn_caro_app_set_state(app, &s) && !nn_dialog_is_open() && !sent.count);

    /* No level is lit while a game loads, whatever level the state has. */
    s.phase = NN_CARO_LOADING;
    s.level = NN_CARO_EASY;
    CHECK(nn_caro_app_set_state(app, &s) && checked(root) == 0);

    /* A touch that the display takes away puts the aim back. */
    s.phase = NN_CARO_YOUR_TURN;
    CHECK(nn_caro_app_set_state(app, &s) && checked(root) == 1);
    touch(app, FREE, true);
    lv_obj_send_event(board_of(app), LV_EVENT_PRESS_LOST, NULL);
    CHECK(lv_obj_has_state(play, LV_STATE_DISABLED));
    touch(app, FREE, false);
    tap(app, FREE);
    CHECK(!sent.count);
    touch(app, FREE, true); /* The confirming tap, taken away. */
    lv_obj_send_event(board_of(app), LV_EVENT_PRESS_LOST, NULL);
    touch(app, FREE, false);
    CHECK(!sent.count && !lv_obj_has_state(play, LV_STATE_DISABLED));

    /* The theme changes while a cell is aimed at. */
    nn_ui_set_tokens(&nn_tokens_light_4in3);
    test_advance(100);
    CHECK(!sent.count && find(root, "Tap it again or press Play") && !lv_obj_has_state(play, LV_STATE_DISABLED));
    CHECK(lv_obj_get_width(board_of(app)) == 15 * 27 + 1);
    nn_ui_set_tokens(&nn_tokens_dark_4in3);
    tap(app, FREE);
    CHECK(got(NN_CARO_PLACE, FREE));

    /* No answer came. Back and in again releases the board without a new state. */
    tap(app, FREE + 1);
    CHECK(!sent.count && !nn_caro_app_aim(app, FREE));
    nn_caro_app_hide(app);
    CHECK(got(NN_CARO_CLOSED, NN_CARO_NONE));
    nn_caro_app_show(app);
    CHECK(got(NN_CARO_OPENED, NN_CARO_NONE));
    tap(app, FREE);
    tap(app, FREE);
    CHECK(got(NN_CARO_PLACE, FREE));
    nn_caro_app_destroy(app);
}

/* How much a report repaints, in pixels. A cell with its lines is 28 x 28. */
static size_t cost(nn_caro_app_t *app, const nn_caro_state_t *state)
{
    lv_refr_now(NULL);
    painted = 0;
    CHECK(nn_caro_app_set_state(app, state));
    lv_obj_update_layout(nn_caro_app_root(app));
    return painted;
}

static void test_repaint(void)
{
    const nn_caro_config_t config = { .ctx = &sent, .send = keep };
    lv_display_t *display = lv_display_get_default();
    lv_display_add_event_cb(display, add_area, LV_EVENT_INVALIDATE_AREA, NULL);
    nn_caro_app_t *app = nn_caro_app_create(lv_layer_top(), &config);
    nn_caro_app_show(app);
    nn_caro_state_t s = new_game();
    for (int i = 0; i < 60; i++) s.cells[i * 3] = i % 2 ? NN_CARO_O : NN_CARO_X;
    s.last = 3;
    CHECK(nn_caro_app_set_state(app, &s));
    const size_t cell = 28 * 28;
    CHECK(cost(app, &s) == 0);
    s.cells[100] = NN_CARO_O;
    s.last = 100;
    CHECK(cost(app, &s) == 2 * cell); /* The new move, and the mark of the one before. */
    s.last = NN_CARO_NONE;
    CHECK(cost(app, &s) == cell);
    /* The end of a game costs its five cells, beside the words. A new game costs the board once, not a cell at a time. */
    lv_obj_t *board = nn_caro_board_create(nn_caro_app_root(app));
    nn_caro_board_set(board, &s);
    lv_refr_now(NULL);
    s.line_count = 5;
    for (int i = 0; i < 5; i++) s.line[i] = (int16_t)(60 + i);
    painted = areas = 0;
    nn_caro_board_set(board, &s);
    CHECK(painted == 5 * cell && areas == 5);
    lv_refr_now(NULL);
    const nn_caro_state_t empty = new_game();
    painted = areas = 0;
    nn_caro_board_set(board, &empty);
    CHECK(painted == 406 * 406 && areas == 1);
    s.line_count = 0;
    lv_obj_delete(board);
    CHECK(nn_caro_app_aim(app, 101));
    lv_refr_now(NULL);
    painted = 0;
    CHECK(nn_caro_app_aim(app, 118)); /* What a sliding finger costs: a cell and two thin lines, before and after. */
    CHECK(painted == 2 * (cell + 2 * 2 * 406));
    const nn_model_media_device_t clock = { .has_now_s = true, .now_s = 60, .online = true };
    nn_caro_app_set_device(app, &clock);
    lv_refr_now(NULL);
    painted = 0;
    nn_model_media_device_t louder = clock;
    louder.volume.value = 30;
    louder.now_s = 70;
    nn_caro_app_set_device(app, &louder);
    CHECK(!painted);
    nn_caro_app_destroy(app);
    lv_display_remove_event_cb_with_user_data(display, add_area, NULL);
}

static nn_hal_wall_time_t no_clock(void *context)
{
    LV_UNUSED(context);
    return (nn_hal_wall_time_t){0};
}

static void poll(nn_chat_app_t *chat)
{
    test_advance(20);
    nn_chat_app_poll(chat, lv_tick_get());
}

/* The quick controls stay above whichever of the two covers is on top. */
static void test_two_covers(const nn_hal_t *hal, const nn_caro_config_t *caro)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    const nn_media_config_t media = { .reduced_motion = true };
    const nn_chat_config_t config = { .request_ms = 1000, .caro = caro, .media = &media };
    nn_chat_app_t *chat = nn_chat_app_create(screen, hal, &config);
    CHECK(chat);
    lv_obj_t *covers[] = { nn_caro_app_root(chat->caro), nn_media_app_root(chat->media) };
    nn_caro_app_show(chat->caro);
    nn_media_app_show(chat->media, NN_MODEL_MEDIA_KIND_TV);
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_CONTROLS }, lv_tick_get());
    poll(chat);
    for (int i = 0; i < 2; i++) {
        lv_obj_move_to_index(covers[1 - i], 0);
        lv_obj_move_foreground(covers[i]);
        CHECK(chat->shade && lv_obj_get_index(chat->shade) < lv_obj_get_index(covers[i]) &&
              lv_obj_get_index(chat->shade) > lv_obj_get_index(covers[1 - i]));
        poll(chat);
        CHECK(lv_obj_get_index(chat->shade) > lv_obj_get_index(covers[i]));
    }
    lv_screen_load(lv_obj_create(NULL));
    lv_obj_delete(screen);
    sent.count = 0;
}

static void test_launcher(void)
{
    const nn_hal_t hal = { .wall_clock = no_clock };
    const nn_caro_config_t caro = { .ctx = &sent, .send = keep };
    nn_chat_config_t config = { .request_ms = 1000 };
    static const nn_chat_app_id_t games[] = { NN_CHAT_APP_GAMES };
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    config.apps = games;
    config.app_count = 1;
    CHECK(!nn_chat_app_create(screen, &hal, &config)); /* Caro needs its adapter. */
    config.apps = NULL;
    config.caro = &caro;
    nn_chat_app_t *chat = nn_chat_app_create(screen, &hal, &config);
    CHECK(chat && !nn_chat_app_media(chat) && chat->config.app_count == 5 && chat->apps[4] == NN_CHAT_APP_GAMES);
    nn_caro_app_t *app = nn_chat_app_caro(chat);
    nn_chat_event_t event = { .kind = NN_CHAT_NETWORK, .data.network = { NN_CHAT_CONNECTED, true, "Lab", "Lab" } };
    nn_chat_app_event(chat, &event, lv_tick_get());
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_APPS }, lv_tick_get());
    poll(chat);
    sent.count = 0;
    test_tap(button(screen, "Caro"));
    CHECK(nn_caro_app_visible(app) && got(NN_CARO_OPENED, NN_CARO_NONE));
    const nn_caro_state_t s = new_game();
    nn_caro_app_set_state(app, &s);

    /* The quick controls open above, and reports do not rebuild the screen below or take the game away. */
    test_tap(lv_obj_get_child(lv_obj_get_child(nn_caro_app_root(app), 0), -1));
    poll(chat);
    CHECK(chat->shade && lv_obj_get_index(chat->shade) > lv_obj_get_index(nn_caro_app_root(app)));
    nn_caro_app_show(app); /* The host may raise the game at any time. */
    CHECK(lv_obj_get_index(chat->shade) < lv_obj_get_index(nn_caro_app_root(app)));
    poll(chat);
    CHECK(chat->shade && lv_obj_get_index(chat->shade) > lv_obj_get_index(nn_caro_app_root(app)));
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_BACK }, lv_tick_get());
    poll(chat);
    CHECK(!chat->shade && nn_caro_app_visible(app));
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_REPORT, .data.preference = { NN_CHAT_VOLUME, 30 } }, lv_tick_get());
    poll(chat);
    CHECK(nn_caro_app_visible(app));

    /* The top edge belongs to the quick controls, the board to the game. */
    test_finger(300, 4, true);
    test_finger(300, 60, true);
    test_finger(300, 120, true);
    test_finger(300, 120, false);
    poll(chat);
    CHECK(chat->shade && !sent.count);
    nn_chat_app_event(chat, &(nn_chat_event_t){ .kind = NN_CHAT_BACK }, lv_tick_get());
    poll(chat);
    test_advance(500);
    touch(app, 20, true);
    touch(app, 20 + 8 * NN_CARO_SIZE, true);
    touch(app, 20 + 8 * NN_CARO_SIZE, false);
    CHECK(nn_caro_app_visible(app) && !chat->shade);
    test_tap(button(nn_caro_app_root(app), "Play"));
    CHECK(got(NN_CARO_PLACE, 20 + 8 * NN_CARO_SIZE));

    /* A conversation needs the display. */
    event = (nn_chat_event_t){ .kind = NN_CHAT_PHASE, .data.phase = { 1, 1, NN_CHAT_LISTENING } };
    nn_chat_app_event(chat, &event, lv_tick_get());
    poll(chat);
    CHECK(!nn_caro_app_visible(app) && got(NN_CARO_CLOSED, NN_CARO_NONE));
    nn_caro_app_show(app);
    sent.count = 0;
    lv_screen_load(lv_obj_create(NULL));
    CHECK(got(NN_CARO_CLOSED, NN_CARO_NONE));
    lv_obj_delete(screen);
    CHECK(!sent.count);
    test_two_covers(&hal, &caro);
}

void test_caro(void)
{
    test_pick();
    test_aim();
    test_redirect();
    test_state();
    puts("ok   Caro: pick, aim and state checks");
    lv_indev_t *input;
    lv_display_t *display = test_plane_open(&input);
    lv_indev_set_display(input, lv_display_get_default());
    lv_display_delete(display);
    lv_screen_load(lv_obj_create(NULL)); /* The media screen of an earlier test would keep redrawing. */
    test_screen();
    test_review();
    test_repaint();
    test_launcher();
    lv_indev_delete(input);
    puts("ok   Caro: two taps, one move; reports in place; dialog, quick controls, launcher and conversation");
}
