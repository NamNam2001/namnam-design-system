/**
 * Embedded specimens (PLAYBOOK §14): one screen per widget showing every modifier x state at the panel's
 * real size. The same screens render in the PC simulator (ui-embedded/sim, PNG files) and on the board,
 * so a review compares like with like.
 *
 * Specimens are screens: they only compose widgets and lay them out (PLAYBOOK §3.2).
 * Sample copy is English for now; Vietnamese needs the product font (PLAYBOOK §18 Q5).
 */
#ifndef NN_SPECIMEN_H
#define NN_SPECIMEN_H

#include "nn_ui.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const nn_tokens_t * dark;  /* the theme toggle switches between these two tables */
    const nn_tokens_t * light;
    const char * panel;        /* shown in the header, e.g. "7in 1024x600" */
} nn_specimen_config_t;

/**
 * Fills `screen` with the Button specimen. `config` must stay valid while the screen exists (use a static).
 * The header's theme button calls nn_ui_set_tokens(), so it also shows a run-time theme switch.
 */
void nn_specimen_button(lv_obj_t * screen, const nn_specimen_config_t * config);

/** Fills `screen` with the Toggle specimen: every state, off and on, and the desired-vs-reported demo. */
void nn_specimen_toggle(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_slider(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_setpoint(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_list(lv_obj_t * screen, const nn_specimen_config_t * config);
/** Every DeviceCard status, in default and compact density. */
void nn_specimen_device_card(lv_obj_t * screen, const nn_specimen_config_t * config);
/** The interactive DeviceCard x default, pressed, focused, compact; then desired vs reported on toggle cards. */
void nn_specimen_device_card_live(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_badge(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_status_dot(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_status_bar(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_nav_rail(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_banner(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_toast(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_dialog(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_dialog_neutral(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_dialog_info(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_dialog_warning(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_dialog_critical(lv_obj_t * screen, const nn_specimen_config_t * config);
void nn_specimen_alarm_center(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_alarm_latched(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_alarm_queue(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_alarm_toast(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_alarm_banner(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_connection(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell_lost(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell_reconnecting(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell_offline(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell_alarms(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell_recovered(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell_vi(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell_pending(lv_obj_t *screen, const nn_specimen_config_t *config);
void nn_specimen_app_shell_timeout(lv_obj_t *screen, const nn_specimen_config_t *config);

#ifdef __cplusplus
}
#endif

#endif /* NN_SPECIMEN_H */
