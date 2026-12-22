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
    /* Software image scaling is too slow for a smooth zoom on some panels. Then the
     * thumbnail covers the viewport at once and closing cuts back to the catalog. */
    bool reduced_motion;
    void *ctx;
    nn_player_media_t (*lookup)(void *ctx, nn_model_media_kind_t kind, const char *id);
    void (*send)(void *ctx, const nn_player_intent_t *intent);
    void (*exiting)(void *ctx);
    void (*closed)(void *ctx);
} nn_player_lvgl_config_t;

nn_player_timing_t nn_player_lvgl_timing(const nn_tokens_t *tokens);

/* On a video plane only the transition image, controls and status feedback paint
 * into the otherwise transparent root. Off the plane an opaque backdrop hides the
 * parent, except in still-frame mode. */
nn_player_lvgl_t *nn_player_lvgl_create(lv_obj_t *parent, const nn_player_lvgl_config_t *config);
void nn_player_lvgl_open(nn_player_lvgl_t *ui, nn_model_media_kind_t kind, const char *id, lv_obj_t *image);
/* The same path as a drag on the slider. Ignored while the position cannot change. */
void nn_player_lvgl_seek(nn_player_lvgl_t *ui, uint64_t position_ms);
/* Same as open for a session that is already running, so no OPEN intent is sent. */
void nn_player_lvgl_adopt(nn_player_lvgl_t *ui, nn_model_media_kind_t kind, const char *id);
/* Ends the session without an exit animation. Reports CLOSE if it was active. */
void nn_player_lvgl_abort(nn_player_lvgl_t *ui);
/* Moves the player onto a transparent screen that the host blends over the video,
 * and with NULL back to the parent given at create. The plane belongs to the host,
 * covers the same panel and must outlive the stay. Input follows the plane. */
void nn_player_lvgl_set_plane(nn_player_lvgl_t *ui, lv_obj_t *plane);
/* An object of the host that lies over the player on the plane, or NULL. It takes the place of the controls, and
 * counts as painted. Remove it before it is deleted. */
void nn_player_lvgl_set_cover(nn_player_lvgl_t *ui, const lv_obj_t *cover);
/* Panel areas that may hold painted pixels, so the host can blend only those.
 * Writes at most capacity (at least 1) areas; the last one absorbs any excess. */
size_t nn_player_lvgl_blocks(const nn_player_lvgl_t *ui, lv_area_t *areas, size_t capacity);
void nn_player_lvgl_report(nn_player_lvgl_t *ui, const nn_model_player_report_t *report);
void nn_player_lvgl_action(nn_player_lvgl_t *ui, nn_player_event_kind_t kind, int direction);
void nn_player_lvgl_forget_source(nn_player_lvgl_t *ui);
lv_obj_t *nn_player_lvgl_root(nn_player_lvgl_t *ui);
const nn_player_t *nn_player_lvgl_model(const nn_player_lvgl_t *ui);
