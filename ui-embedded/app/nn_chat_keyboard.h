#pragma once
#include "nn_ui.h"

/* Printable ASCII keyboard for a single-line field. The field must outlive the matrix.
 * The localized space label is borrowed for the lifetime of the matrix. */
lv_obj_t *nn_chat_keyboard_field(lv_obj_t *parent, const char *initial, unsigned limit, bool secret);
/* For text that may be Vietnamese in any locale, such as a search. See nn_content_font. */
void nn_chat_keyboard_field_content(lv_obj_t *field);
lv_obj_t *nn_chat_keyboard_create(lv_obj_t *parent, lv_obj_t *field, const char *space);

lv_obj_t *nn_chat_keyboard_create_with_enter(lv_obj_t *parent, lv_obj_t *field, const char *space);
