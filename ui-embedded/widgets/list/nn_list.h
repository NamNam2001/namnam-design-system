/**
 * List and ListItem widgets for LVGL 9 (NamNam design system). Contracts: design/specimen/components/list.spec.json
 * and list-item.spec.json; one CSS file (list-item.css) and one C file for both, as rows need to know their list.
 *
 *   lv_obj_t * list = nn_list_create(parent);                         // 100% wide, as tall as its rows
 *   nn_list_set_header(list, "Settings");                              // shown in capitals
 *
 *   lv_obj_t * wifi = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE);
 *   nn_list_item_set_icon(wifi, LV_SYMBOL_WIFI);
 *   nn_list_item_set_title(wifi, "Wi-Fi");
 *   nn_list_item_set_subtitle(wifi, "Office-5G");
 *   nn_list_item_set_value(wifi, "Connected");                        // the chevron comes with interactive rows
 *   lv_obj_add_event_cb(wifi, open_wifi, LV_EVENT_CLICKED, NULL);
 *
 *   lv_obj_t * light = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC);
 *   nn_list_item_set_title(light, "Ceiling light");
 *   lv_obj_t * toggle = nn_toggle_create(nn_list_item_get_trailing(light)); // the control takes the taps
 *
 * One tap target per row: an interactive row is one button (LV_EVENT_CLICKED, pressed state layer, focus ring); a
 * static row takes no taps and gives no feedback, and a control in its trailing slot works on its own. Every row
 * after the first in a list draws a divider above itself; the list keeps that right when rows are added, moved or
 * deleted. Texts are copied; titles and subtitles stay on one line and end in an ellipsis.
 *
 * States of an interactive row: pressed (LV_STATE_PRESSED), focused (LV_STATE_FOCUS_KEY), disabled
 * (LV_STATE_DISABLED: icon, texts and trailing slot fade; a control in the slot is the owner's to disable).
 * A static row can be disabled too (faded). No hover on touch.
 */
#ifndef NN_LIST_H
#define NN_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

#include "nn_ui.h"

/** The spec's behavior modifier, fixed at creation: the row is a different kind of object (<button> vs <div>). */
typedef enum {
    NN_LIST_ITEM_BEHAVIOR_STATIC,      /**< information, or a control in the trailing slot: the row takes no taps */
    NN_LIST_ITEM_BEHAVIOR_INTERACTIVE, /**< the whole row is one button, with a chevron */
    NN_LIST_ITEM_BEHAVIOR_COUNT,
} nn_list_item_behavior_t;

/** Creates an empty list: one surface with a border and rounded corners that clip its rows. */
lv_obj_t * nn_list_create(lv_obj_t * parent);

/** The section header above the rows, shown in capitals (copied); NULL removes it. */
void nn_list_set_header(lv_obj_t * list, const char * text);

bool nn_list_is(lv_obj_t * obj);

/** Creates a row, usually in a list (it also works on its own, without a divider). */
lv_obj_t * nn_list_item_create(lv_obj_t * parent, nn_list_item_behavior_t behavior);

/** The leading icon (an icon font glyph, e.g. LV_SYMBOL_WIFI until the icon font exists); NULL for none. */
void nn_list_item_set_icon(lv_obj_t * item, const char * glyph);

void nn_list_item_set_title(lv_obj_t * item, const char * text);

/** The second line; NULL or "" for none (the row then centers its title). */
void nn_list_item_set_subtitle(lv_obj_t * item, const char * text);

/** A value at the end of the row (e.g. "70%", "Connected"); NULL or "" for none. */
void nn_list_item_set_value(lv_obj_t * item, const char * text);

/** Shows or hides the chevron (interactive rows show it from creation). A control and a chevron do not go together. */
void nn_list_item_set_chevron(lv_obj_t * item, bool show);

/**
 * The trailing slot, after the value and chevron: create a control here (e.g. nn_toggle_create). The slot takes no
 * room while nothing in it shows, also when the owner hides its control.
 */
lv_obj_t * nn_list_item_get_trailing(lv_obj_t * item);

bool nn_list_item_is(lv_obj_t * obj);

#ifdef __cplusplus
}
#endif

#endif /* NN_LIST_H */
