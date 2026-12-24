/* What test_player.c lends to the other files of nn_test_player: a video plane of 800 x 480 with a finger on it. */
#pragma once
#include "nn_media_app.h"

#include "test_media_lifetime.h"

/* A display for the plane, and its input. Delete both. */
lv_display_t *test_plane_open(lv_indev_t **input);
unsigned test_plane_redraws(void);
/* Fails if anything is painted outside the blocks that the host blends. Returns the painted pixels. */
size_t test_check_blocks(nn_player_lvgl_t *ui);
/* The main display of 800 x 480. Its pixels are also copied to frame until NULL. test_flushes counts its flushes. */
enum { TEST_WIDTH = 800, TEST_HEIGHT = 480 };
void test_frame(uint16_t *frame);
unsigned test_flushes(void);
void test_tap(lv_obj_t *obj);
void test_tap_at(int32_t x, int32_t y);

/* Puts the finger down or lifts it, and lets some time pass. */
void test_finger(int32_t x, int32_t y, bool down);

void test_media_video(void);
void test_press(void);
void test_scroll(void);
void test_caro(void);
void test_game(void);
void test_game_memory(void);
