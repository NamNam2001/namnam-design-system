/**
 * DeviceCard widget for LVGL 9 (block: device-card): one device at a glance: what it is, its main reading, its
 * on/off control and its health.
 *   Spec:    design/specimen/components/device-card.spec.json (the same contract as the web widget)
 *   Tokens:  tokens/component/device-card.json, through nn_ui_tokens()
 *
 *   lv_obj_t * card = nn_device_card_create(grid, NN_DEVICE_CARD_BEHAVIOR_TOGGLE);  // 100% wide: size it in the grid
 *   nn_device_card_set_icon(card, LV_SYMBOL_POWER);       // LV_SYMBOL_* until the icon font exists (PLAYBOOK §18 Q5)
 *   nn_device_card_set_title(card, "Air conditioner");
 *   nn_device_card_set_value(card, "24", "°C");
 *   nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OK, "Cooling, room 26°C");
 *   nn_device_card_set_active(card, true);
 *   lv_obj_add_event_cb(card, on_toggle, LV_EVENT_VALUE_CHANGED, NULL);  // the toggle was tapped
 *
 * ISA-101 (PLAYBOOK §2): abnormal states change only the status row (dot, color and text, never color alone) and
 * the icon, never the card. Offline is the one documented exception, as on the web: the value and the icon turn
 * secondary and the toggle is disabled.
 *
 * Desired vs reported (PLAYBOOK §6.2) is run by the owner (a module); the card never talks to a device:
 *   tap              the toggle and the icon show the desired state at once, an error shown is cleared, and the
 *                    card sends LV_EVENT_VALUE_CHANGED (nn_device_card_get_active() is the desired state)
 *   send             nn_device_card_set_pending(card, "Turning on...")   spinner after the text, toggle locked
 *   ack              nn_device_card_set_pending(card, NULL); nn_device_card_set_status(card, ..._OK, "Running")
 *   error, timeout   nn_device_card_set_active(card, previous); nn_device_card_set_pending(card, NULL);
 *                    nn_device_card_set_error(card, "No response, try again")   critical until the next command
 *   offline          nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OFFLINE, "Offline, 5 min ago")
 *
 * An interactive card is one tap target that opens the device (LV_EVENT_CLICKED), with a chevron and no toggle: a
 * card is either a tap target or holds a control, never both. States: LV_STATE_PRESSED and LV_STATE_FOCUS_KEY on
 * interactive cards; there is no hover on touch panels. Texts come from the owner, localized and copied; numbers
 * go through nn_format_number().
 */
#ifndef NN_DEVICE_CARD_H
#define NN_DEVICE_CARD_H

#include "nn_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

/** What the card does, fixed at creation (the web's `control` option). */
typedef enum {
    NN_DEVICE_CARD_BEHAVIOR_TOGGLE,      /* an on/off toggle in the header (the web's default control) */
    NN_DEVICE_CARD_BEHAVIOR_READ_ONLY,   /* no control: a sensor, or a device this screen does not switch */
    NN_DEVICE_CARD_BEHAVIOR_INTERACTIVE, /* --interactive: the whole card is one tap target, with a chevron */
    NN_DEVICE_CARD_BEHAVIOR_COUNT,
} nn_device_card_behavior_t;

typedef enum {
    NN_DEVICE_CARD_DENSITY_DEFAULT,
    NN_DEVICE_CARD_DENSITY_COMPACT, /* --compact: less padding, a smaller icon and value */
    NN_DEVICE_CARD_DENSITY_COUNT,
} nn_device_card_density_t;

/** Reported health (the web's data-status): the status dot's color, and the text's for warning and critical. */
typedef enum {
    NN_DEVICE_CARD_STATUS_OK,
    NN_DEVICE_CARD_STATUS_WARNING,
    NN_DEVICE_CARD_STATUS_CRITICAL,
    NN_DEVICE_CARD_STATUS_INFO,
    NN_DEVICE_CARD_STATUS_OFFLINE,
    NN_DEVICE_CARD_STATUS_COUNT,
} nn_device_card_status_t;

/** Creates a card: status ok, not active, no texts. Needs nn_ui_init() first. */
lv_obj_t * nn_device_card_create(lv_obj_t * parent, nn_device_card_behavior_t behavior);

void nn_device_card_set_density(lv_obj_t * card, nn_device_card_density_t density);

/** The device glyph (NULL for none); its color says on or off. */
void nn_device_card_set_icon(lv_obj_t * card, const char * glyph);

/** The device name: one line, ending in dots. */
void nn_device_card_set_title(lv_obj_t * card, const char * text);

/**
 * The main reading or mode and its unit (NULL or "" for none). No reading (NULL or "") shows an em dash, as on the
 * web, or "-" where the font has no em dash (the simulator's built-in font).
 */
void nn_device_card_set_value(lv_obj_t * card, const char * value, const char * unit);

/**
 * Reported health and the text that says it, in the UI language. Always pass text: state is never shown by color
 * alone (the web falls back to its catalog's status name; widgets here have no catalog, the owner localizes).
 */
void nn_device_card_set_status(lv_obj_t * card, nn_device_card_status_t status, const char * text);

/** Reported on/off (no LV_EVENT_VALUE_CHANGED): the icon's color and the toggle; also how to revert after an error. */
void nn_device_card_set_active(lv_obj_t * card, bool active);

/**
 * Pending (aria-busy on the web) with `message` in the status row and a spinner after it, toggle locked; NULL ends
 * it. A new command clears an error shown.
 */
void nn_device_card_set_pending(lv_obj_t * card, const char * message);

/**
 * Why the last command failed, in the critical color with a critical dot (the web's data-error); NULL clears it.
 * It stays until the next command (a toggle tap or nn_device_card_set_pending), also through status updates.
 */
void nn_device_card_set_error(lv_obj_t * card, const char * message);

/** The desired on/off: what the toggle shows. */
bool nn_device_card_get_active(lv_obj_t * card);
bool nn_device_card_get_pending(lv_obj_t * card);
nn_device_card_status_t nn_device_card_get_status(lv_obj_t * card);

/** True if `obj` was made by nn_device_card_create(). */
bool nn_device_card_is(lv_obj_t * obj);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* NN_DEVICE_CARD_H */
