#include "nn_caro_aim.h"

int16_t nn_caro_cell_at(int32_t pitch, int32_t x, int32_t y)
{
    if (pitch <= 0 || x < 0 || y < 0 || x >= pitch * NN_CARO_SIZE || y >= pitch * NN_CARO_SIZE) return NN_CARO_NONE;
    return NN_CARO_CELL(y / pitch, x / pitch);
}

int16_t nn_caro_pick(const uint8_t cells[NN_CARO_CELLS], int32_t pitch, int32_t x, int32_t y)
{
    const int16_t at = nn_caro_cell_at(pitch, x, y);
    if (at == NN_CARO_NONE || !cells[at]) return at;
    const int32_t row = at / NN_CARO_SIZE, column = at % NN_CARO_SIZE;
    int16_t best = NN_CARO_NONE;
    int32_t nearest = 4 * pitch * pitch + 1; /* Twice the distance, squared, so that half pixels count. */
    for (int32_t r = row - 1; r <= row + 1; r++) for (int32_t c = column - 1; c <= column + 1; c++) {
        if (r < 0 || c < 0 || r >= NN_CARO_SIZE || c >= NN_CARO_SIZE || cells[NN_CARO_CELL(r, c)]) continue;
        const int32_t dx = 2 * x - (2 * c + 1) * pitch, dy = 2 * y - (2 * r + 1) * pitch;
        if (dx * dx + dy * dy >= nearest) continue;
        nearest = dx * dx + dy * dy;
        best = NN_CARO_CELL(r, c);
    }
    return best;
}

void nn_caro_aim_clear(nn_caro_aim_t *aim)
{
    *aim = (nn_caro_aim_t){ .cell = NN_CARO_NONE, .before = NN_CARO_NONE };
}

void nn_caro_aim_press(nn_caro_aim_t *aim, int16_t cell)
{
    const int16_t before = aim->cell;
    *aim = (nn_caro_aim_t){ .cell = cell == NN_CARO_NONE ? before : cell, .before = before, .down = true,
                            .moved = cell == NN_CARO_NONE || cell != before };
}

void nn_caro_aim_move(nn_caro_aim_t *aim, int16_t cell)
{
    if (!aim->down || cell == NN_CARO_NONE || cell == aim->cell) return;
    aim->cell = cell;
    aim->moved = true;
}

void nn_caro_aim_under(nn_caro_aim_t *aim, int16_t cell)
{
    if (cell != aim->cell) aim->moved = true;
}

bool nn_caro_aim_release(nn_caro_aim_t *aim)
{
    const bool play = aim->down && !aim->moved;
    aim->down = false;
    return play;
}

void nn_caro_aim_cancel(nn_caro_aim_t *aim)
{
    if (aim->down) aim->cell = aim->before;
    aim->down = false;
}

static bool on_board(int16_t cell) { return cell >= 0 && cell < NN_CARO_CELLS; }

bool nn_caro_valid(const nn_caro_state_t *state)
{
    if ((unsigned)state->phase > NN_CARO_FAILED || (unsigned)state->level >= NN_CARO_LEVEL_COUNT) return false;
    if (state->last != NN_CARO_NONE && !on_board(state->last)) return false;
    if (state->line_count > NN_CARO_LINE_MAX) return false;
    for (unsigned i = 0; i < state->line_count; i++) if (!on_board(state->line[i])) return false;
    for (unsigned i = 0; i < NN_CARO_CELLS; i++) if (state->cells[i] > NN_CARO_O) return false;
    return true;
}

bool nn_caro_over(const nn_caro_state_t *state)
{
    return state->phase == NN_CARO_WON || state->phase == NN_CARO_LOST || state->phase == NN_CARO_DRAW;
}

bool nn_caro_running(const nn_caro_state_t *state)
{
    if (state->phase != NN_CARO_YOUR_TURN && state->phase != NN_CARO_THINKING) return false;
    for (unsigned i = 0; i < NN_CARO_CELLS; i++) if (state->cells[i] == NN_CARO_X) return true;
    return false;
}
