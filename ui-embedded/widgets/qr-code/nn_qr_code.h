#pragma once
#include "nn_ui.h"
typedef enum { NN_QR_CODE_READY, NN_QR_CODE_LOADING, NN_QR_CODE_EXPIRED } nn_qr_code_state_t;
/* The caption describes the current state. Expired codes omit meta and offer refresh. */
lv_obj_t *nn_qr_code_create(lv_obj_t *parent, const char *data, const char *caption, const char *meta,
                            nn_qr_code_state_t state, const char *refresh, lv_event_cb_t click, void *ctx);
