#include "nn_press.h"

static bool finger_down(void)
{
    for (lv_indev_t *input = lv_indev_get_next(NULL); input; input = lv_indev_get_next(input))
        if (lv_indev_get_type(input) == LV_INDEV_TYPE_POINTER && lv_indev_get_state(input) == LV_INDEV_STATE_PRESSED)
            return true;
    return false;
}

bool nn_press_hold(nn_press_hold_t *hold)
{
    const bool down = finger_down();
    if (down && !hold->down) hold->since = lv_tick_get();
    hold->down = down;
    return down && lv_tick_elaps(hold->since) < NN_PRESS_HOLD_MS;
}
