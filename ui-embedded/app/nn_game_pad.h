/* The screen of a running game: keys at both sides of a picture that LVGL does not draw. LVGL draws it once. Then its host
 * may stop LVGL, read touches itself, and copy the pictures of the keys into the frame. Nothing on it moves or goes stale.
 * Used through nn_chat_app.h. */
#pragma once
#include "nn_ui.h"

/* The picture of 240 x 320, one and a half times as large, in the middle over the full height of the 4.3-inch panel. */
enum { NN_GAME_PICTURE_WIDTH = 360, NN_GAME_PICTURE_HEIGHT = 480 };

typedef enum {
    NN_GAME_KEY_UP, NN_GAME_KEY_DOWN, NN_GAME_KEY_LEFT, NN_GAME_KEY_RIGHT,
    NN_GAME_KEY_FIRE, NN_GAME_KEY_SOFT_LEFT, NN_GAME_KEY_SOFT_RIGHT, NN_GAME_KEY_EXIT, NN_GAME_KEY_COUNT
} nn_game_key_t;

typedef enum {
    NN_GAME_LOOK_RELEASED, NN_GAME_LOOK_PRESSED,
    NN_GAME_LOOK_HOLD, /* Only EXIT: tells that it must be held. */
    NN_GAME_LOOK_COUNT
} nn_game_look_t;

/* Areas are inclusive, as all of LVGL, in pixels of the display. */
typedef struct {
    nn_game_key_t key;
    lv_area_t draw;  /* All that changes with the look. These never overlap. */
    lv_area_t touch; /* Where a finger counts. Only UP or DOWN overlap LEFT or RIGHT: there a finger presses both. */
} nn_game_pad_key_t;

typedef struct nn_game_pad nn_game_pad_t;

/* Over everything in the parent, which must cover the display. NULL without memory, or when the sides are too small.
 * Deleting the root releases it. */
nn_game_pad_t *nn_game_pad_create(lv_obj_t *parent, bool vi);
lv_obj_t *nn_game_pad_root(const nn_game_pad_t *pad);
const nn_game_pad_key_t *nn_game_pad_keys(const nn_game_pad_t *pad); /* NN_GAME_KEY_COUNT, in the order of the enum. */
bool nn_game_pad_picture(nn_game_pad_t *pad, nn_game_key_t key, nn_game_look_t look, uint16_t *pixels, size_t bytes);
