/**
 * Button widget for LVGL 9 (block: button).
 *   Spec:    design/specimen/components/button.spec.json (the same contract as the web widget)
 *   Tokens:  tokens/component/button.json, through nn_ui_tokens()
 *
 * Variants:  primary | secondary | ghost | danger         nn_button_set_variant()
 * Sizes:     sm | md | lg (md is the default)             nn_button_set_size()
 * Shape:     icon-only when there is an icon and no text (looks square on the panel; name the action in the screen copy)
 * States:    LV_STATE_PRESSED    state layer at opacity.state.pressed (pre-blended, PLAYBOOK §13)
 *            LV_STATE_FOCUS_KEY  focus ring (keypad / encoder focus, the web's :focus-visible)
 *            LV_STATE_DISABLED   disabled tokens; content at button.disabled.opacity
 *            loading             nn_button_set_loading(): spinner, same width, activation blocked
 * There is no hover on touch panels.
 *
 * Widgets are dumb (PLAYBOOK §3.2): the button renders and reports LV_EVENT_CLICKED; the module that owns
 * the command decides what happens and when loading starts and ends.
 */
#ifndef NN_BUTTON_H
#define NN_BUTTON_H

#include "nn_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NN_BUTTON_VARIANT_PRIMARY,
    NN_BUTTON_VARIANT_SECONDARY,
    NN_BUTTON_VARIANT_GHOST,
    NN_BUTTON_VARIANT_DANGER,
    NN_BUTTON_VARIANT_COUNT,
} nn_button_variant_t;

typedef enum {
    NN_BUTTON_SIZE_SM,
    NN_BUTTON_SIZE_MD,
    NN_BUTTON_SIZE_LG,
    NN_BUTTON_SIZE_COUNT,
} nn_button_size_t;

/** Creates a primary, md button with no content. Needs nn_ui_init() first. */
lv_obj_t * nn_button_create(lv_obj_t * parent);

void nn_button_set_variant(lv_obj_t * button, nn_button_variant_t variant);
void nn_button_set_size(lv_obj_t * button, nn_button_size_t size);

/** Sets the label (UTF-8, copied). NULL or "" removes it; with an icon set, the button becomes icon-only. */
void nn_button_set_text(lv_obj_t * button, const char * text);

/** Sets the icon: a UTF-8 glyph of the icon font (not copied: pass a literal or static string). NULL removes it. */
void nn_button_set_icon(lv_obj_t * button, const char * glyph);

/**
 * Loading (aria-busy on the web): the icon and label turn transparent, so the width stays the same, and
 * a spinner turns in their place. Clicks are swallowed until loading ends; nothing reaches the parent.
 */
void nn_button_set_loading(lv_obj_t * button, bool loading);

nn_button_variant_t nn_button_get_variant(lv_obj_t * button);
nn_button_size_t nn_button_get_size(lv_obj_t * button);
bool nn_button_get_loading(lv_obj_t * button);

/** True when obj was made by nn_button_create(). */
bool nn_button_is(lv_obj_t * obj);

#ifdef __cplusplus
}
#endif

#endif /* NN_BUTTON_H */
