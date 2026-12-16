#pragma once
#include "nn_ui.h"
lv_obj_t *nn_bubble_create(lv_obj_t *parent, const char *speaker, const char *text);
void nn_bubble_set_message(lv_obj_t *bubble, const char *speaker, const char *text);
