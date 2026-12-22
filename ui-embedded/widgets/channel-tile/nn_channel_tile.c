#include "nn_channel_tile.h"
#include "../nn_media_card.h"

#include <inttypes.h>
#include <stdio.h>

static const char *recent(bool last_watched, bool vi)
{
    return last_watched ? (vi ? u8"\u0110\u00e3 xem" : "Last watched") : NULL;
}

void nn_channel_tile_set_last_watched(lv_obj_t *tile, bool last_watched, bool vi)
{
    nn_media_card_set_badge(tile, recent(last_watched, vi));
}

lv_obj_t *nn_channel_tile_create(lv_obj_t *parent, int32_t width,
                                const nn_model_channel_t *item, const lv_image_dsc_t *image,
                                bool last_watched, bool vi)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const nn_media_card_style_t s = {
        t->channel_tile_bg, t->channel_tile_border, t->channel_tile_fg, t->channel_tile_meta,
        t->channel_tile_image_bg, t->channel_tile_radius, t->channel_tile_padding, t->channel_tile_hit_area,
        LV_STATE_PRESSED, LV_STATE_FOCUS_KEY, LV_STATE_DISABLED
    };
    char label[512];
    snprintf(label, sizeof(label), "%" PRIu64 "  %s", item->number, item->name);
    return nn_media_card_create(parent, width, image, LV_SYMBOL_VIDEO, label,
                                item->has_now ? item->now : NULL, recent(last_watched, vi), 1, &s);
}
