/* Pure helpers of the Caro screen, the twin of design/specimen/modules/caro.js. No LVGL and no allocation.
 *
 * A cell is smaller than a fingertip, so touching the board only aims. The aim follows the finger, stays when it lifts,
 * and is played by a second tap on the same cell or by the Play button. */
#pragma once
#include "nn_caro.h"

typedef struct {
    int16_t cell;   /* The aimed cell or NN_CARO_NONE. */
    int16_t before; /* The aim before the finger came down, for a cancelled touch. */
    bool down, moved;
} nn_caro_aim_t;

/* The cell under a touch, taken or not. NN_CARO_NONE outside the board. */
int16_t nn_caro_cell_at(int32_t pitch, int32_t x, int32_t y);
/* The empty cell for a touch at x, y in pixels from the top left of the board: the cell itself, or the nearest empty
 * neighbour if it is taken and the middle of that neighbour is at most one cell away. Otherwise, and outside the board,
 * NN_CARO_NONE. */
int16_t nn_caro_pick(const uint8_t cells[NN_CARO_CELLS], int32_t pitch, int32_t x, int32_t y);

void nn_caro_aim_clear(nn_caro_aim_t *aim);
void nn_caro_aim_press(nn_caro_aim_t *aim, int16_t cell);
void nn_caro_aim_move(nn_caro_aim_t *aim, int16_t cell);
/* The cell really under the finger, after each press and move. A touch that was ever outside the aimed cell, such as one
 * on a piece beside it, does not play. */
void nn_caro_aim_under(nn_caro_aim_t *aim, int16_t cell);
/* True when this touch was a second tap inside the aimed cell: play it. */
bool nn_caro_aim_release(nn_caro_aim_t *aim);
void nn_caro_aim_cancel(nn_caro_aim_t *aim);

bool nn_caro_valid(const nn_caro_state_t *state);
bool nn_caro_over(const nn_caro_state_t *state);
/* A game that New game would throw away. */
bool nn_caro_running(const nn_caro_state_t *state);
