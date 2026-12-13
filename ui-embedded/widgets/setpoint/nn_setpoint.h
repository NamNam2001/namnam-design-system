/**
 * Setpoint widget for LVGL 9 (NamNam design system). Contract: design/specimen/components/setpoint.spec.json.
 * A target value (temperature) changed in steps with - / +, always shown with its context line.
 *
 *   lv_obj_t * sp = nn_setpoint_create(parent);                 // 100% wide
 *   nn_setpoint_set_label(sp, "Setpoint");
 *   nn_setpoint_set_format(sp, 1, "°C");                        // values in tenths: 245 is 24.5 °C
 *   nn_setpoint_set_range(sp, 160, 300);
 *   nn_setpoint_set_step(sp, 5);
 *   nn_setpoint_set_value(sp, 240);                             // from code: no events
 *   nn_setpoint_set_context(sp, "Now 26.0°C, normal 22.0-26.0°C");
 *   lv_obj_add_event_cb(sp, on_change, LV_EVENT_VALUE_CHANGED, NULL); // a tap changed the desired value
 *   lv_obj_add_event_cb(sp, on_commit, LV_EVENT_READY, NULL);         // 600 ms after the last tap: send it
 *
 * The owner (a module) runs desired vs reported (PLAYBOOK §6.2): on LV_EVENT_READY it calls
 * nn_setpoint_set_pending(sp, "Sending to device...") and sends the command; on ack, set_pending(sp, NULL) and a
 * new context; on error or timeout, the previous value back with set_value, set_pending(sp, NULL) and
 * set_error(sp, reason). A tap clears the error. Offline: LV_STATE_DISABLED on the setpoint (both buttons off,
 * value dimmed) and a context that says so. Texts come from the owner, localized; numbers use nn_format_number().
 *
 * States: pending (nn_setpoint_set_pending: value dimmed, spinner on the context line), error
 * (nn_setpoint_set_error: context line in the critical color), disabled (LV_STATE_DISABLED).
 */
#ifndef NN_SETPOINT_H
#define NN_SETPOINT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "nn_ui.h"

/** Creates a setpoint: range 0..100, step 1, value 0, no decimals, no unit. */
lv_obj_t * nn_setpoint_create(lv_obj_t * parent);

/** What is being set. Copied. */
void nn_setpoint_set_label(lv_obj_t * setpoint, const char * text);

/** How values are shown: `decimals` places of a fixed-point integer, then `unit` (copied; NULL or "" for none). */
void nn_setpoint_set_format(lv_obj_t * setpoint, uint8_t decimals, const char * unit);

/** Sets the range (min < max; otherwise ignored) and clamps the value into it. Sends no event. */
void nn_setpoint_set_range(lv_obj_t * setpoint, int32_t min, int32_t max);

/** Sets the step of - and + (>= 1). */
void nn_setpoint_set_step(lv_obj_t * setpoint, int32_t step);

/** Sets the desired value from code (clamped; no event): the start value, or the previous one after an error. */
void nn_setpoint_set_value(lv_obj_t * setpoint, int32_t value);

int32_t nn_setpoint_get_value(lv_obj_t * setpoint);

/** The resting context line: reported reading and normal range, or why it cannot be adjusted. Copied. */
void nn_setpoint_set_context(lv_obj_t * setpoint, const char * text);

/** Pending with `message` on the context line (copied), or not pending with NULL. */
void nn_setpoint_set_pending(lv_obj_t * setpoint, const char * message);

bool nn_setpoint_get_pending(lv_obj_t * setpoint);

/** Shows why the last command failed (copied), in the critical color; NULL clears it. */
void nn_setpoint_set_error(lv_obj_t * setpoint, const char * message);

/** True if `obj` was made by nn_setpoint_create(). */
bool nn_setpoint_is(lv_obj_t * obj);

#ifdef __cplusplus
}
#endif

#endif /* NN_SETPOINT_H */
