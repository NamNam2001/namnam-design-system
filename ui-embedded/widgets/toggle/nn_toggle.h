/**
 * Toggle widget for LVGL 9 (block: toggle): turns one device or setting on or off.
 *   Spec:    design/specimen/components/toggle.spec.json (the same contract as the web widget)
 *   Tokens:  tokens/component/toggle.json, through nn_ui_tokens()
 *
 * The whole object is the hit area (at least toggle.hit-area); the visible track is smaller and centered in it.
 * States:    LV_STATE_CHECKED    on: the desired state (the web's aria-checked)
 *            LV_STATE_PRESSED    state layer on the track at opacity.state.pressed (pre-blended, PLAYBOOK §13)
 *            LV_STATE_FOCUS_KEY  focus ring around the track (keypad / encoder focus)
 *            LV_STATE_DISABLED   the track, thumb included, at toggle.disabled-opacity
 *            pending             nn_toggle_set_pending(): spinner in the thumb, taps ignored
 * There is no hover on touch panels.
 *
 * Desired vs reported (PLAYBOOK §6.2). A tap flips LV_STATE_CHECKED at once and sends LV_EVENT_VALUE_CHANGED.
 * The module that owns the device then marks the toggle pending until the device answers:
 *
 *   ack                nn_toggle_set_pending(toggle, false)
 *   error / timeout    nn_toggle_set_checked(toggle, previous); nn_toggle_set_pending(toggle, false); say why
 *   offline            lv_obj_add_state(toggle, LV_STATE_DISABLED) and an "Offline" label next to it
 *
 * Widgets are dumb (PLAYBOOK §3.2): the toggle never talks to a device. Name the device in the screen copy next
 * to it (a list item title): there is no label inside the toggle.
 */
#ifndef NN_TOGGLE_H
#define NN_TOGGLE_H

#include "nn_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Creates an off toggle. Needs nn_ui_init() first. */
lv_obj_t * nn_toggle_create(lv_obj_t * parent);

/**
 * Sets on/off from code, without LV_EVENT_VALUE_CHANGED (e.g. reverting after an error). The thumb slides,
 * except before the toggle is first drawn: a new screen shows its state at once.
 */
void nn_toggle_set_checked(lv_obj_t * toggle, bool checked);

/** Pending (aria-busy on the web): a spinner turns in the thumb and taps are ignored until it ends. */
void nn_toggle_set_pending(lv_obj_t * toggle, bool pending);

bool nn_toggle_get_checked(lv_obj_t * toggle);
bool nn_toggle_get_pending(lv_obj_t * toggle);

/** True if `obj` was created with nn_toggle_create(). */
bool nn_toggle_is(lv_obj_t * obj);

#ifdef __cplusplus
}
#endif

#endif /* NN_TOGGLE_H */
