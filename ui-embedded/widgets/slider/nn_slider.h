/**
 * Slider widget for LVGL 9 (NamNam design system). Contract: design/specimen/components/slider.spec.json.
 *
 *   lv_obj_t * s = nn_slider_create(parent);       // 100% wide, slider.hit-area tall
 *   nn_slider_set_range(s, 0, 100);
 *   nn_slider_set_normal_range(s, 40, 80);        // ISA-101: the normal band under the track
 *   nn_slider_set_value(s, 62);                   // from code (the device's reported value): no events
 *   lv_obj_add_event_cb(s, on_input, LV_EVENT_VALUE_CHANGED, NULL); // while the finger moves: show the value
 *   lv_obj_add_event_cb(s, on_commit, LV_EVENT_READY, NULL);        // finger lifted or a key step: send it
 *
 * Input: drag or tap anywhere on the slider; keys RIGHT / UP and LEFT / DOWN step, HOME / END jump to the ends.
 * Values snap to multiples of the step, then clamp to the range, as on the web. The panels are touch only
 * (PLAYBOOK §18 Q2), so there is no encoder edit mode.
 *
 * States, as LVGL states on the slider (passed down to its parts):
 *   pressed   LV_STATE_PRESSED while a finger is down: the halo around the thumb
 *   focused   LV_STATE_FOCUS_KEY (keypad / encoder focus): the ring around the thumb; a tap shows no ring
 *   disabled  LV_STATE_DISABLED: track and thumb fade, input ignored
 */
#ifndef NN_SLIDER_H
#define NN_SLIDER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "nn_ui.h"

/** Creates a slider: range 0..100, step 1, value 0, no normal band. */
lv_obj_t * nn_slider_create(lv_obj_t * parent);

/** Sets the range (min < max; otherwise ignored) and clamps the value into it. Sends no event. */
void nn_slider_set_range(lv_obj_t * slider, int32_t min, int32_t max);

/** Sets the step (>= 1). The value snaps to it on the next user change. */
void nn_slider_set_step(lv_obj_t * slider, int32_t step);

/** Sets the value from code: snapped to the step, clamped to the range, no event, no animation. */
void nn_slider_set_value(lv_obj_t * slider, int32_t value);

int32_t nn_slider_get_value(lv_obj_t * slider);

/** Sets the track outline for a host surface with its own contrast requirements. */
void nn_slider_set_track_border_color(lv_obj_t * slider, lv_color_t color);

/** Shows the normal operating range under the track (clamped to the range). */
void nn_slider_set_normal_range(lv_obj_t * slider, int32_t low, int32_t high);

/** Hides the normal range band. */
void nn_slider_clear_normal_range(lv_obj_t * slider);

/** True if `obj` was made by nn_slider_create(). */
bool nn_slider_is(lv_obj_t * obj);

#ifdef __cplusplus
}
#endif

#endif /* NN_SLIDER_H */
