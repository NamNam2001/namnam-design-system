#pragma once
#include "nn_ui.h"
/* Negative value means indeterminate. Supply localized value words for an error. */
lv_obj_t *nn_progress_create(lv_obj_t *parent, const char *label, int value, const char *words, bool error);
void nn_progress_set(lv_obj_t *root, int value, const char *words, bool error);
