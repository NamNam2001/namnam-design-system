#pragma once
#include "nn_player_lvgl.h"

typedef struct nn_media_app nn_media_app_t;
typedef enum {
    NN_MEDIA_CATALOG_LOADING, NN_MEDIA_CATALOG_READY, NN_MEDIA_CATALOG_EMPTY,
    NN_MEDIA_CATALOG_OFFLINE, NN_MEDIA_CATALOG_ERROR
} nn_media_catalog_state_t;

typedef struct {
    void *ctx;
    bool vi, still_frame, reduced_motion; /* See nn_player_lvgl_config_t. */
    /* Query text is borrowed for this callback. Copy it before returning to queue work. */
    void (*load)(void *ctx, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query);
    void (*send)(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent);
    /* NULL while the image is not here yet. Announce it with nn_media_app_image_ready. */
    const lv_image_dsc_t *(*image)(void *ctx, nn_model_image_handle_t handle);
    /* The app was hidden and holds no catalog or image reference any more. */
    void (*left)(void *ctx, nn_media_app_t *app);
} nn_media_config_t;

/* All methods run on the LVGL task. Catalog data and image descriptors must
 * remain valid until the next accepted catalog or until the app is hidden.
 * Catalog updates are refused while the player is active or exiting, and do
 * not release the previously accepted data. The player copies the report ID.
 * Any error code remains borrowed until the next accepted report or close. */
nn_media_app_t *nn_media_app_create(lv_obj_t *parent, const nn_media_config_t *config);
void nn_media_app_show(nn_media_app_t *app, nn_model_media_kind_t kind);
void nn_media_app_hide(nn_media_app_t *app);
void nn_media_app_destroy(nn_media_app_t *app);
/* False when refused. Offer the catalog again once the player has closed. */
bool nn_media_app_catalog(nn_media_app_t *app, nn_model_media_kind_t kind, nn_media_catalog_state_t state,
                          const nn_model_video_feed_t *feed, const nn_model_channel_catalog_t *channels);
/* Updates the cards of this handle in place. */
void nn_media_app_image_ready(nn_media_app_t *app, nn_model_image_handle_t handle);
/* Panel pixels of a card's picture. An image of this size is drawn without scaling. False before show. */
bool nn_media_app_image_size(const nn_media_app_t *app, int32_t *width, int32_t *height);
/* The same path as the field and Enter, or a tap on a card. False when not possible now. */
bool nn_media_app_search(nn_media_app_t *app, const char *query);
bool nn_media_app_open(nn_media_app_t *app, size_t index);
/* True while the search keyboard is open. */
bool nn_media_app_editing(const nn_media_app_t *app);
/* Shows the player for a session that was started elsewhere. Closing it returns to what was visible before.
 * The title is copied. False while another player is open. */
bool nn_media_app_adopt(nn_media_app_t *app, nn_model_media_kind_t kind, const char *id, const char *title);

typedef struct {
    bool visible;
    nn_model_media_kind_t kind;
    nn_media_catalog_state_t catalog;
    const char *query; /* Borrowed. Empty without a search field. */
    size_t count;
    int32_t scroll_y;
    size_t first_visible; /* The first card in view, a hint for loading pictures. */
} nn_media_app_info_t;
nn_media_app_info_t nn_media_app_info(const nn_media_app_t *app);
/* The layer that covers the screen, for a snapshot. It is opaque while visible and off the plane. */
lv_obj_t *nn_media_app_root(nn_media_app_t *app);
void nn_media_app_report(nn_media_app_t *app, const nn_model_player_report_t *report);
lv_obj_t *nn_media_app_results(nn_media_app_t *app);
nn_player_lvgl_t *nn_media_app_player(nn_media_app_t *app);
