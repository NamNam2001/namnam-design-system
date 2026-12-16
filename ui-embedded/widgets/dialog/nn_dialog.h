#ifndef NN_DIALOG_H
#define NN_DIALOG_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NN_DIALOG_STATUS_NEUTRAL,
    NN_DIALOG_STATUS_INFO,
    NN_DIALOG_STATUS_WARNING,
    NN_DIALOG_STATUS_CRITICAL,
    NN_DIALOG_STATUS_COUNT,
} nn_dialog_status_t;

typedef enum {
    NN_DIALOG_RESULT_DISMISSED,
    NN_DIALOG_RESULT_CONFIRMED,
} nn_dialog_result_t;

typedef void (*nn_dialog_done_t)(nn_dialog_result_t result, void * context);

typedef struct {
    nn_dialog_status_t status;
    const char * icon;
    const char * title;
    const char * body;
    const char * meta;
    const char * dismiss;
    const char * confirm;
    bool destructive;
    nn_dialog_done_t on_done;
    void * context;
} nn_dialog_config_t;

/** Panel preview for specimens. It does not acquire focus or raise an overlay. */
lv_obj_t * nn_dialog_create_inline(lv_obj_t * parent, const nn_dialog_config_t * config);
/**
 * Opens one modal on the default display. A NULL owner uses the active screen. The owner and the
 * caller's input groups must remain valid while open. The opener is optional and can be deleted.
 * Destructive confirmation requires a dismiss action. Returns NULL when a modal is already open.
 */
lv_obj_t * nn_dialog_create(lv_obj_t * owner, lv_obj_t * opener, const nn_dialog_config_t * config);
/** Closes the modal, restoring focus without choosing an action. */
void nn_dialog_close(lv_obj_t * dialog);
/** Returns the live modal on the default display, or NULL. */
lv_obj_t * nn_dialog_active(void);
bool nn_dialog_is_open(void);
void nn_dialog_set_status(lv_obj_t * panel, nn_dialog_status_t status);

#ifdef __cplusplus
}
#endif
#endif
