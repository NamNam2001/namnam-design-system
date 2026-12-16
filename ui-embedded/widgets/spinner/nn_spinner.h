#pragma once
#include "nn_ui.h"
typedef enum { NN_SPINNER_SIZE_SM, NN_SPINNER_SIZE_MD, NN_SPINNER_SIZE_LG } nn_spinner_size_t;
lv_obj_t *nn_spinner_create_sized(lv_obj_t *parent, nn_spinner_size_t size);
