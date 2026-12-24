/**
 * @file nn_press.h
 * Holds a rebuild back while a finger is down. LVGL sends a click only to the object that got the press, so deleting
 * a control under the finger loses the tap. Values that change in place need no hold.
 */
#ifndef NN_PRESS_H
#define NN_PRESS_H

#include "nn_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The longest hold, so that a stuck touch panel cannot freeze the screen. */
#define NN_PRESS_HOLD_MS 5000

typedef struct {
    uint32_t since;
    bool down;
} nn_press_hold_t;

/**
 * True: a finger is down, so keep the rebuild for later and ask again. False: rebuild now. The click of a release has
 * been handled when this returns false outside of an input event. Ask on every poll, also without a rebuild to do:
 * the time counts from the first call that sees the finger. Zero the record before its first use.
 */
bool nn_press_hold(nn_press_hold_t *hold);

#ifdef __cplusplus
}
#endif

#endif
