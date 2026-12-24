/**
 * CaroBoard widget for LVGL 9 (NamNam design system). Contract: design/specimen/components/caro-board.spec.json.
 *
 * The 15 x 15 board as one object that draws itself: no object per cell. It keeps one byte per cell and redraws only the
 * cells whose look changed. It has no states of its own. The owner listens to the touch events and sets the aim.
 */
#pragma once
#include "nn_caro.h"
#include "nn_ui.h"

/* NULL without memory. */
lv_obj_t *nn_caro_board_create(lv_obj_t *parent);
/* Pieces, the newest move and the winning line. Copied. */
void nn_caro_board_set(lv_obj_t *board, const nn_caro_state_t *state);
/* The cell that would be played: a ring, a pale X and two lines that a finger does not cover. NN_CARO_NONE for none. */
void nn_caro_board_aim(lv_obj_t *board, int16_t cell);
/* The empty cell for a point on the display. See nn_caro_pick. */
int16_t nn_caro_board_pick(lv_obj_t *board, const lv_point_t *point);
/* The cell under a point on the display, taken or not. See nn_caro_cell_at. */
int16_t nn_caro_board_cell_at(lv_obj_t *board, const lv_point_t *point);
