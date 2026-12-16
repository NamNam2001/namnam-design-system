#ifndef NN_CONNECTION_LVGL_H
#define NN_CONNECTION_LVGL_H

#include "nn_connection.h"
#include "nn_status_bar.h"

void nn_connection_bar_item(nn_status_bar_item_t *item, uint32_t id, nn_connection_view_t view, bool vi);
void nn_connection_render_dot(lv_obj_t *dot, nn_connection_view_t view, bool vi);
#endif
