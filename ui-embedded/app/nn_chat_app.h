#pragma once
#include "nn_chatbot.h"
#include "nn_hal.h"
#include "nn_ui.h"

typedef struct nn_chat_app nn_chat_app_t;
typedef struct {
    bool vi; /* Simulator locale. ESP builds always use English chrome. */
    uint32_t idle_ms, request_ms;
    void *context;
    /* Copy requests into the product queue. A false return means immediate refusal. */
    bool (*send)(void *context, const nn_chat_request_t *request);
    bool no_saved_wifi; /* true at boot starts a scan during create, before the first poll */
    const char *server_url; /* copied at create, use the saved or factory endpoint */
    const char *assistant_name; /* UTF-8, at most NN_CHAT_ASSISTANT_NAME_BYTES bytes; default Assistant */
} nn_chat_config_t;

/* Host owns the screen, HAL and session text. Deleting the screen releases the app. */
nn_chat_app_t *nn_chat_app_create(lv_obj_t *screen, const nn_hal_t *hal, const nn_chat_config_t *config);
/* Call nn_chat_app_event and nn_chat_app_poll only from the LVGL/UI task. */
void nn_chat_app_event(nn_chat_app_t *app, const nn_chat_event_t *event, uint32_t now);
void nn_chat_app_poll(nn_chat_app_t *app, uint32_t now);
const nn_chatbot_t *nn_chat_app_state(const nn_chat_app_t *app);
