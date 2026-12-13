/**
 * @file nn_audit.h
 * Geometry audit of a rendered LVGL tree (PLAYBOOK §15.1): the embedded counterpart of the specimens' DS.audit().
 * `npm run sim` runs it on every specimen; on the board, call it after a screen is built (debug builds).
 *
 *   hit-area     a control's touch area (its size plus the extended click area) is at least hit-area.min on both axes
 *   overlap      the touch areas of two controls do not overlap (a tap between them would be ambiguous)
 *   containment  the visible parts of a control stay inside its content box, clear of padding and border
 *   overflow     nothing visible, focus ring included, extends past an ancestor that clips it, or past the redraw
 *                area of one that shows overflow (it would leave stale pixels); checked up to the first ancestor
 *                that scrolls
 *
 * Controls are LVGL's interactive classes (button, switch, slider, checkbox, dropdown, roller, textarea, button
 * matrix; arc when clickable). Hidden objects and their children are skipped.
 */
#ifndef NN_AUDIT_H
#define NN_AUDIT_H

#include "nn_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NN_AUDIT_HIT_AREA,
    NN_AUDIT_OVERLAP,
    NN_AUDIT_CONTAINMENT,
    NN_AUDIT_OVERFLOW,
    NN_AUDIT_RULE_COUNT
} nn_audit_rule_t;

/** Receives one problem: the rule and a readable message ("button \"Turn on\" at 24,456: ..."). */
typedef void (*nn_audit_report_t)(nn_audit_rule_t rule, const char * message, void * user_data);

/**
 * Audits `root` and everything below it against the active tokens (updates the layout first). Returns the number of
 * problems reported. Call it from the LVGL thread; it uses static storage, so it is not reentrant.
 */
uint32_t nn_audit(lv_obj_t * root, nn_audit_report_t report, void * user_data);

/** "hit-area", "overlap", "containment" or "overflow". */
const char * nn_audit_rule_name(nn_audit_rule_t rule);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* NN_AUDIT_H */
