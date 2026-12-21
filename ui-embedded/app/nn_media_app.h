#pragma once
#include "nn_player_lvgl.h"

typedef struct nn_media_app nn_media_app_t;
typedef enum {
    NN_MEDIA_CATALOG_LOADING, NN_MEDIA_CATALOG_READY, NN_MEDIA_CATALOG_EMPTY,
    NN_MEDIA_CATALOG_OFFLINE, NN_MEDIA_CATALOG_ERROR
} nn_media_catalog_state_t;

typedef struct {
    void *ctx;
    bool vi, still_frame;
    /* Query text is borrowed for this callback. Copy it before returning to queue work. */
    void (*load)(void *ctx, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query);
    void (*send)(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent);
    const lv_image_dsc_t *(*image)(void *ctx, nn_model_image_handle_t handle);
} nn_media_config_t;

/* All methods run on the LVGL task. Catalog data and image descriptors must
 * remain valid until the next accepted catalog or until the app is destroyed.
 * Catalog updates are ignored while the player is active or exiting, and do
 * not release the previously accepted data. The player copies the report ID.
 * Any error code remains borrowed until the next accepted report or close. */
nn_media_app_t *nn_media_app_create(lv_obj_t *parent, const nn_media_config_t *config);
void nn_media_app_show(nn_media_app_t *app, nn_model_media_kind_t kind);
void nn_media_app_hide(nn_media_app_t *app);
void nn_media_app_destroy(nn_media_app_t *app);
void nn_media_app_catalog(nn_media_app_t *app, nn_model_media_kind_t kind, nn_media_catalog_state_t state,
                          const nn_model_video_feed_t *feed, const nn_model_channel_catalog_t *channels);
void nn_media_app_report(nn_media_app_t *app, const nn_model_player_report_t *report);
lv_obj_t *nn_media_app_results(nn_media_app_t *app);
nn_player_lvgl_t *nn_media_app_player(nn_media_app_t *app);
