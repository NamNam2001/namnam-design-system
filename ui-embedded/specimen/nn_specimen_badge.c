#include "nn_specimen_kit.h"
#include "nn_badge.h"

void nn_specimen_badge(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "Badge");
    lv_obj_t * matrix = nn_specimen_section(screen);
    lv_obj_set_flex_flow(matrix, LV_FLEX_FLOW_COLUMN);
    const char * tones[] = { "Neutral", "Accent", "Critical" };
    for(unsigned i = 0; i < NN_BADGE_TONE_COUNT; i++) {
        lv_obj_t * row = nn_specimen_section(matrix);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        nn_specimen_text(row, NN_SPECIMEN_TEXT_CAPTION, tones[i]);
        lv_obj_t * count = nn_badge_create(row);
        lv_obj_t * capped = nn_badge_create(row);
        lv_obj_t * tag = nn_badge_create(row);
        lv_obj_t * empty = nn_badge_create(row);
        nn_badge_set_tone(count, (nn_badge_tone_t)i);
        nn_badge_set_tone(capped, (nn_badge_tone_t)i);
        nn_badge_set_tone(tag, (nn_badge_tone_t)i);
        nn_badge_set_tone(empty, (nn_badge_tone_t)i);
        nn_badge_set_count(count, 3, NN_BADGE_DEFAULT_MAX);
        nn_badge_set_count(capped, NN_BADGE_DEFAULT_MAX + 1, NN_BADGE_DEFAULT_MAX);
        nn_badge_set_text(tag, "New");
        nn_badge_set_count(empty, 0, NN_BADGE_DEFAULT_MAX);
        nn_specimen_text(row, NN_SPECIMEN_TEXT_CAPTION, "Zero: hidden");
    }
}
