#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Single-contact coordinates in display units. Call cancel on lost contact or a second finger. */
typedef enum {
    NN_SWIPE_IGNORE, NN_SWIPE_ROUTE, NN_SWIPE_HOME, NN_SWIPE_MONTH,
    NN_SWIPE_LAUNCHER, NN_SWIPE_PANEL, NN_SWIPE_SHADE, NN_SWIPE_TOP, NN_SWIPE_BOTTOM
} nn_swipe_owner_t;
typedef enum {
    NN_SWIPE_NONE, NN_SWIPE_CANCEL, NN_SWIPE_CONTROLS, NN_SWIPE_APPS, NN_SWIPE_BACK,
    NN_SWIPE_CALENDAR, NN_SWIPE_CLOCK, NN_SWIPE_MONTH_PREV, NN_SWIPE_MONTH_NEXT,
    NN_SWIPE_APPS_PREV, NN_SWIPE_APPS_NEXT
} nn_swipe_action_t;
typedef struct { int32_t edge, travel, cross; } nn_swipe_limits_t;
typedef struct {
    nn_swipe_owner_t owner;
    nn_swipe_limits_t limits;
    int32_t x, y;
} nn_chat_gesture_t;
void nn_chat_gesture_start(nn_chat_gesture_t *g, nn_swipe_owner_t owner, nn_swipe_limits_t limits,
                           int32_t x, int32_t y, int32_t height);
void nn_chat_gesture_cancel(nn_chat_gesture_t *g);
nn_swipe_action_t nn_chat_gesture_end(nn_chat_gesture_t *g, int32_t x, int32_t y);
