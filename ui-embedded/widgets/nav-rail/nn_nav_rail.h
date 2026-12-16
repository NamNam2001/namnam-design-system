#ifndef NN_NAV_RAIL_H
#define NN_NAV_RAIL_H

#include "nn_badge.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*nn_nav_rail_select_t)(lv_obj_t * rail, uint32_t id, bool reselected, void * context);

/** The owner sets the current destination. A tap only reports intent. */
lv_obj_t * nn_nav_rail_create(lv_obj_t * parent, nn_nav_rail_select_t select, void * context);
/** Adds a destination with a unique ID and copies its glyph and label. Returns its button. */
lv_obj_t * nn_nav_rail_add(lv_obj_t * rail, uint32_t id, const char * icon, const char * label);
void nn_nav_rail_set_current(lv_obj_t * rail, uint32_t id);
void nn_nav_rail_set_disabled(lv_obj_t * rail, uint32_t id, bool disabled);
/** A zero count clears the badge. The owner supplies critical or neutral tone as appropriate. */
void nn_nav_rail_set_badge(lv_obj_t * rail, uint32_t id, int32_t count, nn_badge_tone_t tone);

#ifdef __cplusplus
}
#endif
#endif
