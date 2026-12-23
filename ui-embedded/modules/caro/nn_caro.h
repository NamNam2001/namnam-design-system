/* The Caro (five in a row) screen: what the host reports, what the screen asks for, and the aim that turns two taps into
 * one move. There are no rules here: the host decides whose turn it is, who has won and what the machine plays. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NN_CARO_SIZE 15
#define NN_CARO_CELLS (NN_CARO_SIZE * NN_CARO_SIZE)
#define NN_CARO_NONE (-1) /* No cell. */
#define NN_CARO_LINE_MAX 9 /* A move that joins four and four. */
/* A cell is one number: row * NN_CARO_SIZE + column, both from 0 at the top left. */
#define NN_CARO_CELL(row, column) ((int16_t)((row) * NN_CARO_SIZE + (column)))

typedef enum { NN_CARO_EMPTY, NN_CARO_X /* the player */, NN_CARO_O /* the machine */ } nn_caro_mark_t;
typedef enum { NN_CARO_EASY, NN_CARO_MEDIUM, NN_CARO_HARD, NN_CARO_LEVEL_COUNT } nn_caro_level_t;
typedef enum {
    NN_CARO_LOADING,     /* No game yet. What a zeroed state means, and what the screen shows until the first state. */
    NN_CARO_YOUR_TURN,   /* The only phase in which a cell can be placed. */
    NN_CARO_THINKING,    /* The machine is choosing its move. */
    NN_CARO_WON,         /* The player has won. */
    NN_CARO_LOST,
    NN_CARO_DRAW,
    NN_CARO_FAILED       /* The machine cannot play, for example for lack of memory. New game asks to try again. */
} nn_caro_phase_t;

/* The whole game, always sent complete. */
typedef struct {
    uint8_t cells[NN_CARO_CELLS]; /* nn_caro_mark_t */
    nn_caro_phase_t phase;
    nn_caro_level_t level;
    int16_t last;                 /* The newest move, of either side, or NN_CARO_NONE. */
    int16_t line[NN_CARO_LINE_MAX]; /* The cells of the winning line, in any order. Only for WON and LOST. */
    uint8_t line_count;           /* 5 or more, or 0 without a line. */
    bool can_undo;                /* Whether Undo is enabled now, in any phase. */
    uint32_t wins, losses;        /* Of the player. */
} nn_caro_state_t;

typedef enum {
    NN_CARO_OPENED,   /* The screen is visible. Send a state, new or resumed. */
    NN_CARO_PLACE,    /* cell: the player confirmed this empty cell. */
    NN_CARO_UNDO,     /* Take back the last move of the player and the answer to it, if any. */
    NN_CARO_NEW_GAME, /* The player has confirmed already that a running game is lost. */
    NN_CARO_SET_LEVEL, /* level: another one than in the state. The screen shows it once a state has it. */
    NN_CARO_CLOSED    /* The screen is gone: Back, or the assistant needed the display. Keep the game. A state may still come and is kept. */
} nn_caro_intent_kind_t;
typedef struct {
    nn_caro_intent_kind_t kind;
    int16_t cell;           /* PLACE, otherwise NN_CARO_NONE. */
    nn_caro_level_t level;  /* SET_LEVEL, otherwise the level in the state. */
} nn_caro_intent_t;

#ifdef __cplusplus
}
#endif
