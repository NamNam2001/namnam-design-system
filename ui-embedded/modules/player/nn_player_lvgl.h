#pragma once
#include "nn_player.h"
#include "nn_ui.h"

typedef struct nn_player_lvgl nn_player_lvgl_t;

typedef struct {
    const char *title;
    const char *now;
    const lv_image_dsc_t *image;
    uint64_t number;
    bool live;
} nn_player_media_t;

typedef struct {
    bool vi;
    bool still_frame; /* Simulator only. Production supplies the underlying video plane. */
    void *ctx;
    nn_player_media_t (*lookup)(void *ctx, nn_model_media_kind_t kind, const char *id);
    void (*send)(void *ctx, const nn_player_intent_t *intent);
    void (*exiting)(void *ctx);
    void (*closed)(void *ctx);
} nn_player_lvgl_config_t;

nn_player_timing_t nn_player_lvgl_timing(const nn_tokens_t *tokens);

/* Parent supplies its own ARGB surface and video viewport. Only the transition
 * image, controls and status feedback paint into the otherwise transparent root. */
nn_player_lvgl_t *nn_player_lvgl_create(lv_obj_t *parent, const nn_player_lvgl_config_t *config);
void nn_player_lvgl_open(nn_player_lvgl_t *ui, nn_model_media_kind_t kind, const char *id, lv_obj_t *image);
void nn_player_lvgl_report(nn_player_lvgl_t *ui, const nn_model_player_report_t *report);
void nn_player_lvgl_action(nn_player_lvgl_t *ui, nn_player_event_kind_t kind, int direction);
void nn_player_lvgl_forget_source(nn_player_lvgl_t *ui);
lv_obj_t *nn_player_lvgl_root(nn_player_lvgl_t *ui);
const nn_player_t *nn_player_lvgl_model(const nn_player_lvgl_t *ui);
