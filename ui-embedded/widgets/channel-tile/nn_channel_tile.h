/**
 * ChannelTile widget for LVGL 9 (NamNam design system). Contract: design/specimen/components/channel-tile.spec.json.
 *
 * A channel as a card in the TV list or as a row in the channel drawer. Every setter works in place and redraws only
 * what changed, so a periodic programme report keeps the press state, the scroll position and the picture.
 * LV_STATE_CHECKED marks the current channel. The owner observes LV_EVENT_CLICKED.
 */
#pragma once
#include "nn_ui.h"

typedef enum { NN_CHANNEL_TILE_LAYOUT_CARD, NN_CHANNEL_TILE_LAYOUT_ROW } nn_channel_tile_layout_t;

typedef struct {
    uint64_t number;
    const char *name, *meta; /* Copied. meta: the programme on air, or the group. */
    int progress;            /* 0 to 100, or -1 when not known. A row does not show it. */
    bool favorite, current;
} nn_channel_tile_content_t;

lv_obj_t *nn_channel_tile_create(lv_obj_t *parent, nn_channel_tile_layout_t layout);
void nn_channel_tile_set(lv_obj_t *tile, const nn_channel_tile_content_t *content);
/* Borrowed. NULL returns to the glyph. An image of nn_channel_tile_image_size() is drawn without scaling. */
void nn_channel_tile_set_image(lv_obj_t *tile, const lv_image_dsc_t *image);
/* The square that holds the picture. */
lv_obj_t *nn_channel_tile_image(lv_obj_t *tile);
int32_t nn_channel_tile_image_size(nn_channel_tile_layout_t layout);
