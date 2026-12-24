/* The game screen, compiled again here with creation calls that fail on request: at every step without memory it returns
 * NULL and leaves nothing behind. LVGL itself cannot show this, because its own checks stop the program first. */
#include "test_player.h"
#include "../app/nn_game_pad.h"
#include "../app/nn_chat_copy.h"
#include "nn_content_font.h"
#include "nn_content_words.h"
#include "nn_parts.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL game memory:%d %s\n", __LINE__, #expr); exit(1); } } while (0)

static int left; /* Calls that still succeed. */
static bool next(void) { return left-- > 0; }

static void *some_zeroed(size_t size) { return next() ? lv_malloc_zeroed(size) : NULL; }
static void *some_malloc(size_t size) { return next() ? lv_malloc(size) : NULL; }
static lv_obj_t *some_obj(lv_obj_t *parent) { return next() ? lv_obj_create(parent) : NULL; }
static lv_obj_t *some_label(lv_obj_t *parent) { return next() ? lv_label_create(parent) : NULL; }
static lv_event_dsc_t *some_event(lv_obj_t *obj, lv_event_cb_t callback, lv_event_code_t code, void *data)
{
    return next() ? lv_obj_add_event_cb(obj, callback, code, data) : NULL;
}

#define lv_malloc_zeroed some_zeroed
#define lv_malloc some_malloc
#define lv_obj_create some_obj
#define lv_label_create some_label
#define lv_obj_add_event_cb some_event
#define nn_game_pad_create short_pad_create
#define nn_game_pad_root short_pad_root
#define nn_game_pad_keys short_pad_keys
#define nn_game_pad_picture short_pad_picture
#include "../app/nn_game_pad.c"
#undef lv_obj_create

static unsigned allocations(void)
{
    lv_mem_monitor_t memory;
    lv_mem_monitor(&memory);
    return (unsigned)memory.used_cnt;
}

void test_game_memory(void)
{
    enum { MANY = 1000 };
    lv_obj_t *parent = lv_obj_create(lv_layer_top());
    left = MANY;
    nn_game_pad_t *pad = short_pad_create(parent, true);
    CHECK(pad);
    const int steps = MANY - left;
    lv_obj_delete(short_pad_root(pad)); /* The styles and the parent keep what they took. */
    const unsigned used = allocations();
    for (int step = 0; step < steps; step++) {
        left = step;
        CHECK(!short_pad_create(parent, true));
        CHECK(!lv_obj_get_child_count(parent) && allocations() == used);
    }
    left = steps;
    pad = short_pad_create(parent, true);
    CHECK(pad);
    lv_obj_delete(parent);
    printf("ok   Game screen: nothing left behind when any of its %d steps has no memory\n", steps);
}
