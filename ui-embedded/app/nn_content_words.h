/* Puts the words of ready-made widgets in the faces that have every Vietnamese letter, for text whose language does not
 * follow the product font. See nn_content_font. The widgets keep their other styles. */
#pragma once
#include "nn_ui.h"

/* The first label of a widget that has words, or NULL. */
lv_obj_t *nn_content_label(lv_obj_t *widget);
void nn_content_words(lv_obj_t *label, int32_t size, uint16_t weight); /* Nothing happens with NULL. */
void nn_content_button(lv_obj_t *button);
void nn_content_dialog(lv_obj_t *dialog); /* Of nn_dialog_create, with a dismiss and a confirm button. */
