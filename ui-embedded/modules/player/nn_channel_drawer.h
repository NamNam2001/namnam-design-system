#pragma once
#include "nn_tv_guide.h"
#include "nn_ui.h"

/* The channel list, or the next videos, over the right side of the picture: one opaque block. Channels have filter chips. It builds
 * only the rows that fit and gives them new content on the way through the list. It keeps
 * positions and copies, never a pointer into the list, and reads the current list whenever it needs more. */
typedef struct {
    bool vi;
    void *ctx;
    const nn_model_channel_catalog_t *(*channels)(void *ctx); /* NULL while the list loads. */
    /* Not NULL: the drawer holds videos, and channels, current and state are not used. It returns NULL while they load. */
    const nn_model_video_feed_t *(*videos)(void *ctx);
    bool (*failed)(void *ctx); /* Asked when there are no videos. */
    void (*retry)(void *ctx);
    const lv_image_dsc_t *(*image)(void *ctx, nn_model_image_handle_t handle);
    const char *(*current)(void *ctx);
    const nn_model_tv_state_t *(*state)(void *ctx);
    void (*pick)(void *ctx, const char *id);
    void (*close)(void *ctx);
} nn_channel_drawer_config_t;

/* Where the reader is. The owner keeps it, so the drawer can be built again at the same place. */
typedef struct {
    size_t filter;
    int32_t top;  /* First row in view. */
    bool started; /* False: show all channels with the current one in view. */
} nn_channel_drawer_place_t;

lv_obj_t *nn_channel_drawer_create(lv_obj_t *parent, const nn_channel_drawer_config_t *config,
                                   nn_channel_drawer_place_t *place);
/* The channels, the current one, the favourites or a picture changed. Redraws only what differs. */
void nn_channel_drawer_refresh(lv_obj_t *drawer);
/* The picture of this handle changed. The next refresh paints it again, even when the descriptor is the same. */
void nn_channel_drawer_forget_picture(lv_obj_t *drawer, nn_model_image_handle_t handle);
/* Index in the catalog or feed of the first row in view. */
size_t nn_channel_drawer_first(lv_obj_t *drawer);
/* For tests: the rows' parent. */
lv_obj_t *nn_channel_drawer_list(lv_obj_t *drawer);
