#pragma once
#include "nn_caro.h"
#include "nn_model.h"
#include "nn_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nn_caro_app nn_caro_app_t;

typedef struct {
    void *ctx;
    bool vi;
    /* Every intent. Runs on the LVGL task: queue the work and return, never think in here. The intent is borrowed for
     * the callback. nn_caro_app_set_state may be called from inside it.
     * Answer every PLACE with a state, also when the move is refused: until then the screen takes no other move. The
     * other intents need a state only when something changes. */
    void (*send)(void *ctx, nn_caro_app_t *app, const nn_caro_intent_t *intent);
    /* The quick controls button of the header. The assistant app sets this by itself. NULL hides the button. */
    void *control_ctx;
    void (*controls)(void *control_ctx);
} nn_caro_config_t;

/* All methods run on the LVGL task. States and the device record are copied, so nothing is borrowed.
 *
 * Give the config to nn_chat_app_create as nn_chat_config_t.caro. This adds Games to the launcher, and
 * nn_chat_app_caro returns the app. The host then only answers intents and sends states. The screen opens from the launcher and
 * leaves on Back, and also when a conversation or a system operation starts or an event navigates. NN_CARO_CLOSED reports each one. */
nn_caro_app_t *nn_caro_app_create(lv_obj_t *parent, const nn_caro_config_t *config);
void nn_caro_app_show(nn_caro_app_t *app);
void nn_caro_app_hide(nn_caro_app_t *app); /* Nothing happens if it is hidden already. */
void nn_caro_app_destroy(nn_caro_app_t *app); /* Sends no intent. */
bool nn_caro_app_visible(const nn_caro_app_t *app);
/* The game as it is now. Paints only what differs from the state before. Call it at any time: while hidden the state is
 * kept for the next show. A state with a value out of range is refused whole, with false. */
bool nn_caro_app_set_state(nn_caro_app_t *app, const nn_caro_state_t *state);
/* Aims at an empty cell, as a first tap does. NN_CARO_NONE takes the aim away. False when no cell can be aimed at now. */
bool nn_caro_app_aim(nn_caro_app_t *app, int16_t cell);
/* The clock and network of the header. The assistant app does this. */
void nn_caro_app_set_device(nn_caro_app_t *app, const nn_model_media_device_t *device);
/* The layer that covers the screen. Opaque while visible. */
lv_obj_t *nn_caro_app_root(nn_caro_app_t *app);

#ifdef __cplusplus
}
#endif
