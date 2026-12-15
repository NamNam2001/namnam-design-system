#ifndef NN_BADGE_H
#define NN_BADGE_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NN_BADGE_TONE_NEUTRAL,
    NN_BADGE_TONE_ACCENT,
    NN_BADGE_TONE_CRITICAL,
    NN_BADGE_TONE_COUNT,
} nn_badge_tone_t;

#define NN_BADGE_DEFAULT_MAX 99

/** A noninteractive label. The object starts hidden until given text or a positive count. */
lv_obj_t * nn_badge_create(lv_obj_t * parent);
void nn_badge_set_tone(lv_obj_t * badge, nn_badge_tone_t tone);
void nn_badge_set_text(lv_obj_t * badge, const char * text);
/** Zero and negative counts hide the badge. Values above max show max followed by "+". */
void nn_badge_set_count(lv_obj_t * badge, int32_t count, int32_t max);

#ifdef __cplusplus
}
#endif
#endif
