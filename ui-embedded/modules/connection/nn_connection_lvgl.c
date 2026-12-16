#include "nn_connection_lvgl.h"
#include "nn_module_format.h"
#include "nn_status_dot.h"

#include <stdio.h>

static const nn_model_localized_text_t connected = { "Connected", u8"\u0110\u00E3 k\u1EBFt n\u1ED1i" };
static const nn_model_localized_text_t reconnecting = { "Reconnecting...", u8"\u0110ang k\u1EBFt n\u1ED1i l\u1EA1i..." };
static const nn_model_localized_text_t offline = { "Offline", u8"M\u1EA5t k\u1EBFt n\u1ED1i" };

void nn_connection_bar_item(nn_status_bar_item_t *item, uint32_t id, nn_connection_view_t view, bool vi)
{
    *item = (nn_status_bar_item_t){ .id = id, .icon = LV_SYMBOL_WIFI };
    if(view.phase == NN_CONNECTION_OFFLINE) {
        item->icon = LV_SYMBOL_WARNING;
        item->label = nn_module_text(offline, vi);
        item->status = NN_STATUS_BAR_STATUS_WARNING;
    } else if(view.phase == NN_CONNECTION_RECONNECTING) {
        item->icon = LV_SYMBOL_REFRESH;
        item->label = nn_module_text(reconnecting, vi);
    }
}

void nn_connection_render_dot(lv_obj_t *dot, nn_connection_view_t view, bool vi)
{
    if(view.phase == NN_CONNECTION_OFFLINE) {
        char time[8], label[96];
        nn_module_hm(time, sizeof(time), view.down_at);
        snprintf(label, sizeof(label), "%s %s", vi ? u8"M\u1EA5t k\u1EBFt n\u1ED1i t\u1EEB" : "Offline since", time);
        nn_status_dot_set_status(dot, NN_STATUS_DOT_STATUS_OFFLINE, label);
    } else if(view.phase == NN_CONNECTION_RECONNECTING) {
        nn_status_dot_set_status(dot, NN_STATUS_DOT_STATUS_OFFLINE, nn_module_text(reconnecting, vi));
    } else {
        nn_status_dot_set_status(dot, NN_STATUS_DOT_STATUS_OK, nn_module_text(connected, vi));
    }
}
