#pragma once
#include "nn_ui.h"
typedef enum { NN_EMPTY_STATE_EMPTY, NN_EMPTY_STATE_ERROR, NN_EMPTY_STATE_LOADING } nn_empty_state_kind_t;
lv_obj_t *nn_empty_state_create(lv_obj_t *parent, nn_empty_state_kind_t kind, const char *icon, const char *title,
                                const char *body, const char *action, lv_event_cb_t click, void *ctx);

/* Returns NULL if the state has no action. */
lv_obj_t *nn_empty_state_action(lv_obj_t *empty_state);
