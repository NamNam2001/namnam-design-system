#include "nn_chat_gesture.h"
#include <stdlib.h>

void nn_chat_gesture_cancel(nn_chat_gesture_t *g) { g->owner = NN_SWIPE_IGNORE; }

void nn_chat_gesture_start(nn_chat_gesture_t *g, nn_swipe_owner_t owner, nn_swipe_limits_t limits,
                           int32_t x, int32_t y, int32_t height)
{
    if (owner == NN_SWIPE_IGNORE || y < 0 || y >= height || limits.travel <= limits.cross ||
        limits.cross < 0 || limits.edge <= 0) {
        nn_chat_gesture_cancel(g);
        return;
    }
    if (owner != NN_SWIPE_PANEL && owner != NN_SWIPE_SHADE) {
        if (y < limits.edge) owner = NN_SWIPE_TOP;
        else if (owner != NN_SWIPE_LAUNCHER && y >= height - limits.edge) owner = NN_SWIPE_BOTTOM;
    }
    *g = (nn_chat_gesture_t){owner, limits, x, y};
}

nn_swipe_action_t nn_chat_gesture_end(nn_chat_gesture_t *g, int32_t x, int32_t y)
{
    nn_swipe_owner_t owner = g->owner;
    nn_chat_gesture_cancel(g);
    if (owner == NN_SWIPE_IGNORE) return NN_SWIPE_NONE;
    int32_t dx = x - g->x, dy = y - g->y;
    if (abs(dx) <= g->limits.cross && abs(dy) <= g->limits.cross)
        return owner == NN_SWIPE_SHADE ? NN_SWIPE_BACK : NN_SWIPE_NONE;
    if (abs(dx) <= g->limits.cross && abs(dy) >= g->limits.travel) {
        if (owner == NN_SWIPE_TOP && dy > 0) return NN_SWIPE_CONTROLS;
        if (owner == NN_SWIPE_BOTTOM && dy < 0) return NN_SWIPE_APPS;
        if (owner == NN_SWIPE_LAUNCHER && dy > 0) return NN_SWIPE_BACK;
        if ((owner == NN_SWIPE_PANEL || owner == NN_SWIPE_SHADE) && dy < 0) return NN_SWIPE_BACK;
    }
    if (abs(dy) <= g->limits.cross && abs(dx) >= g->limits.travel) {
        if (owner == NN_SWIPE_HOME) return dx < 0 ? NN_SWIPE_CALENDAR : NN_SWIPE_CLOCK;
        if (owner == NN_SWIPE_MONTH) return dx < 0 ? NN_SWIPE_MONTH_NEXT : NN_SWIPE_MONTH_PREV;
        if (owner == NN_SWIPE_LAUNCHER) return dx < 0 ? NN_SWIPE_APPS_NEXT : NN_SWIPE_APPS_PREV;
    }
    return NN_SWIPE_CANCEL; /* Consume a drag even when it did not navigate. */
}
