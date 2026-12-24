#pragma once
#include "nn_ui.h"

/* The header of every app page: back, title, room for a search field, clock, network and quick controls. The page
 * adds the parts from left to right and connects the buttons. */
#define NN_APP_ICON_BACK u8"\ue5c4"
#define NN_APP_ICON_CONTROLS u8"\ue429"

lv_obj_t *nn_app_header_create(lv_obj_t *parent);
/* An icon from the assistant subset. */
lv_obj_t *nn_app_header_button(lv_obj_t *header, const char *icon);
lv_obj_t *nn_app_header_title(lv_obj_t *header, const char *title);
/* Takes the free room, so that what follows sits at the right edge. */
lv_obj_t *nn_app_header_space(lv_obj_t *header);
lv_obj_t *nn_app_header_time(lv_obj_t *header, const char *time);
lv_obj_t *nn_app_header_network(lv_obj_t *header);
/* problem: NULL while connected, else the words of the warning. detail: optional words while connected. */
void nn_app_header_set_network(lv_obj_t *network, const char *problem, const char *detail);
