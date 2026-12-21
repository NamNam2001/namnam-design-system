#include "nn_video_card.h"
#include "../nn_media_card.h"

#include <inttypes.h>
#include <stdio.h>

void nn_video_card_duration(char *buffer, size_t size, uint64_t ms)
{
    const uint64_t seconds = ms / 1000;
    if (seconds >= 3600) {
        snprintf(buffer, size, "%" PRIu64 ":%02" PRIu64 ":%02" PRIu64,
                 seconds / 3600, seconds / 60 % 60, seconds % 60);
    } else {
        snprintf(buffer, size, "%" PRIu64 ":%02" PRIu64, seconds / 60, seconds % 60);
    }
}

lv_obj_t *nn_video_card_create(lv_obj_t *parent, int32_t width,
                              const nn_model_video_item_t *item, const lv_image_dsc_t *image, bool vi)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const nn_media_card_style_t s = {
        t->video_card_bg, t->video_card_border, t->video_card_fg, t->video_card_meta,
        t->video_card_image_bg, t->video_card_radius, t->video_card_padding, t->video_card_hit_area,
        LV_STATE_PRESSED, LV_STATE_FOCUS_KEY, LV_STATE_DISABLED
    };
    char duration[24] = "";
    if (item->has_duration_s) nn_video_card_duration(duration, sizeof(duration), item->duration_s * 1000);
    return nn_media_card_create(parent, width, image, LV_SYMBOL_PLAY, item->title, item->channel,
                                item->live ? (vi ? u8"TR\u1ef0C TI\u1ebeP" : "LIVE") : duration, 2, &s);
}
