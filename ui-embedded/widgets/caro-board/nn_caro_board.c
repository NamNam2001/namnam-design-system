#include "nn_caro_board.h"
#include "nn_caro_aim.h"

#include <string.h>

/* What a cell looks like: its piece in the low bits, and marks. */
enum { PIECE = 0x03, LAST = 0x04, WIN = 0x08 };
/* LVGL keeps 32 areas by default and repaints the whole display when they run out. */
enum { MANY_CELLS = 16 };

typedef struct {
    uint8_t look[NN_CARO_CELLS];
    int16_t aim;
} board_t;

static board_t *data_of(lv_obj_t *board) { return lv_obj_get_user_data(board); }

/* The cell with the grid lines on all of its sides. */
static lv_area_t cell_area(lv_obj_t *board, int32_t cell)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_area_t a;
    lv_obj_get_coords(board, &a);
    a.x1 += cell % NN_CARO_SIZE * t->caro_board_cell;
    a.y1 += cell / NN_CARO_SIZE * t->caro_board_cell;
    a.x2 = a.x1 + t->caro_board_cell + t->caro_board_grid_width - 1;
    a.y2 = a.y1 + t->caro_board_cell + t->caro_board_grid_width - 1;
    return a;
}

static void fill(lv_layer_t *layer, const lv_area_t *area, lv_color_t color)
{
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = color;
    lv_draw_rect(layer, &dsc, area);
}

static void ring(lv_layer_t *layer, const lv_area_t *area, lv_color_t color, int32_t width, int32_t radius)
{
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_opa = LV_OPA_TRANSP;
    dsc.border_color = color;
    dsc.border_width = width;
    dsc.radius = radius;
    lv_draw_rect(layer, &dsc, area);
}

static void draw_piece(lv_layer_t *layer, const lv_area_t *area, unsigned piece, lv_color_t color)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_area_t a = *area;
    lv_area_increase(&a, -t->caro_board_piece_inset, -t->caro_board_piece_inset);
    if (piece == NN_CARO_O) {
        ring(layer, &a, color, t->caro_board_piece_width, LV_RADIUS_CIRCLE);
        return;
    }
    /* Round ends reach half a width further. */
    const int32_t half = t->caro_board_piece_width / 2;
    lv_draw_line_dsc_t dsc;
    lv_draw_line_dsc_init(&dsc);
    dsc.color = color;
    dsc.width = t->caro_board_piece_width;
    dsc.round_start = dsc.round_end = 1;
    dsc.p1 = (lv_point_precise_t){ a.x1 + half, a.y1 + half };
    dsc.p2 = (lv_point_precise_t){ a.x2 - half, a.y2 - half };
    lv_draw_line(layer, &dsc);
    dsc.p1.x = a.x2 - half;
    dsc.p2.x = a.x1 + half;
    lv_draw_line(layer, &dsc);
}

static void draw_cell(lv_layer_t *layer, lv_obj_t *board, int32_t cell, unsigned look, bool aimed)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const lv_area_t area = cell_area(board, cell);
    const uint32_t bg = look & WIN ? t->caro_board_win_bg : look & LAST ? t->caro_board_last_bg : t->caro_board_bg;
    lv_area_t inside = area;
    lv_area_increase(&inside, -t->caro_board_grid_width, -t->caro_board_grid_width);
    fill(layer, &inside, nn_color(bg)); /* Also hides the aim lines, so they do not cross a piece. */
    if (aimed) {
        ring(layer, &area, nn_color(t->caro_board_aim_border), t->caro_board_last_border_width + t->caro_board_grid_width, 0);
        draw_piece(layer, &area, NN_CARO_X, nn_color_over(t->caro_board_x, bg, t->caro_board_aim_opacity));
        return;
    }
    if ((look & (LAST | WIN)) == LAST)
        ring(layer, &inside, nn_color(t->caro_board_last_border), t->caro_board_last_border_width, 0);
    const unsigned piece = look & PIECE;
    if (piece) draw_piece(layer, &area, piece, nn_color(look & WIN ? t->caro_board_win_fg :
                                                        piece == NN_CARO_X ? t->caro_board_x : t->caro_board_o));
}

/* The row and the column of the aim, as thin lines through the middle of the cells. */
static void aim_lines(lv_obj_t *board, int32_t cell, lv_area_t lines[2])
{
    const nn_tokens_t *t = nn_ui_tokens();
    const int32_t middle = (t->caro_board_cell + t->caro_board_grid_width - t->caro_board_aim_line_width) / 2;
    const lv_area_t at = cell_area(board, cell);
    lv_obj_get_coords(board, &lines[0]);
    lines[1] = lines[0];
    lines[0].y1 = at.y1 + middle;
    lines[0].y2 = lines[0].y1 + t->caro_board_aim_line_width - 1;
    lines[1].x1 = at.x1 + middle;
    lines[1].x2 = lines[1].x1 + t->caro_board_aim_line_width - 1;
}

static void draw(lv_event_t *event)
{
    lv_obj_t *board = lv_event_get_current_target_obj(event);
    const board_t *data = data_of(board);
    lv_layer_t *layer = lv_event_get_layer(event);
    const nn_tokens_t *t = nn_ui_tokens();
    lv_area_t all;
    lv_obj_get_coords(board, &all);
    fill(layer, &all, nn_color(t->caro_board_bg));
    for (int32_t i = 0; i <= NN_CARO_SIZE; i++) {
        lv_area_t across = all, down = all;
        across.y1 += i * t->caro_board_cell;
        across.y2 = across.y1 + t->caro_board_grid_width - 1;
        down.x1 += i * t->caro_board_cell;
        down.x2 = down.x1 + t->caro_board_grid_width - 1;
        fill(layer, &across, nn_color(t->caro_board_grid));
        fill(layer, &down, nn_color(t->caro_board_grid));
    }
    if (data->aim != NN_CARO_NONE) {
        lv_area_t lines[2];
        aim_lines(board, data->aim, lines);
        for (int i = 0; i < 2; i++) fill(layer, &lines[i], nn_color(t->caro_board_aim_line));
    }
    /* Only the cells in the part that is being painted. */
    const lv_area_t *clip = &layer->_clip_area;
    for (int32_t cell = 0; cell < NN_CARO_CELLS; cell++) {
        const bool aimed = cell == data->aim;
        if (!data->look[cell] && !aimed) continue;
        const lv_area_t a = cell_area(board, cell);
        if (a.x2 < clip->x1 || a.x1 > clip->x2 || a.y2 < clip->y1 || a.y1 > clip->y2) continue;
        draw_cell(layer, board, cell, data->look[cell], aimed);
    }
}

static void release(lv_event_t *event) { lv_free(data_of(lv_event_get_current_target_obj(event))); }

static void resize(lv_obj_t *board)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const int32_t side = NN_CARO_SIZE * t->caro_board_cell + t->caro_board_grid_width;
    /* Setting a size is a style change too. */
    if (lv_obj_get_style_width(board, LV_PART_MAIN) != side) lv_obj_set_width(board, side);
    if (lv_obj_get_style_height(board, LV_PART_MAIN) != side) lv_obj_set_height(board, side);
}

static void restyle(lv_event_t *event) { resize(lv_event_get_current_target_obj(event)); }

lv_obj_t *nn_caro_board_create(lv_obj_t *parent)
{
    board_t *data = lv_malloc_zeroed(sizeof(*data));
    if (!data) return NULL;
    data->aim = NN_CARO_NONE;
    lv_obj_t *board = lv_obj_create(parent);
    lv_obj_remove_style_all(board);
    lv_obj_set_scrollable(board, false);
    lv_obj_set_press_lock(board, true); /* The aim follows a finger that slides off the edge. */
    lv_obj_set_user_data(board, data);
    resize(board);
    lv_obj_add_event_cb(board, draw, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_add_event_cb(board, restyle, LV_EVENT_STYLE_CHANGED, NULL);
    lv_obj_add_event_cb(board, release, LV_EVENT_DELETE, NULL);
    return board;
}

static void repaint(lv_obj_t *board, int32_t cell)
{
    const lv_area_t area = cell_area(board, cell);
    lv_obj_invalidate_area(board, &area);
}

void nn_caro_board_set(lv_obj_t *board, const nn_caro_state_t *state)
{
    board_t *data = data_of(board);
    uint8_t look[NN_CARO_CELLS];
    memcpy(look, state->cells, sizeof(look));
    if (state->last != NN_CARO_NONE) look[state->last] |= LAST;
    for (unsigned i = 0; i < state->line_count; i++) look[state->line[i]] |= WIN;
    unsigned changed = 0;
    for (int32_t cell = 0; cell < NN_CARO_CELLS; cell++) changed += look[cell] != data->look[cell];
    if (changed > MANY_CELLS) lv_obj_invalidate(board);
    else for (int32_t cell = 0; cell < NN_CARO_CELLS; cell++) if (look[cell] != data->look[cell]) repaint(board, cell);
    memcpy(data->look, look, sizeof(look));
}

static void repaint_aim(lv_obj_t *board, int16_t cell)
{
    if (cell == NN_CARO_NONE) return;
    lv_area_t lines[2];
    aim_lines(board, cell, lines);
    lv_obj_invalidate_area(board, &lines[0]);
    lv_obj_invalidate_area(board, &lines[1]);
    repaint(board, cell);
}

void nn_caro_board_aim(lv_obj_t *board, int16_t cell)
{
    board_t *data = data_of(board);
    if (data->aim == cell) return;
    repaint_aim(board, data->aim);
    data->aim = cell;
    repaint_aim(board, cell);
}

int16_t nn_caro_board_pick(lv_obj_t *board, const lv_point_t *point)
{
    const board_t *data = data_of(board);
    uint8_t cells[NN_CARO_CELLS];
    for (int i = 0; i < NN_CARO_CELLS; i++) cells[i] = data->look[i] & PIECE;
    lv_area_t a;
    lv_obj_get_coords(board, &a);
    return nn_caro_pick(cells, nn_ui_tokens()->caro_board_cell, point->x - a.x1, point->y - a.y1);
}

int16_t nn_caro_board_cell_at(lv_obj_t *board, const lv_point_t *point)
{
    lv_area_t a;
    lv_obj_get_coords(board, &a);
    return nn_caro_cell_at(nn_ui_tokens()->caro_board_cell, point->x - a.x1, point->y - a.y1);
}
