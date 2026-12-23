#pragma once
#include "nn_tv_guide.h"
#include "nn_ui.h"

/* Parts that the TV list and the channel drawer share. */

/* The filter chips: all, favourites and one per group. Leaves the chips alone when the words are the same. The index
 * of a chip is the filter of nn_tv_matches. False when nothing was built. */
bool nn_tv_chips(lv_obj_t *chips, const nn_tv_groups_t *groups, bool vi, lv_event_cb_t click, void *context);
/* Says why a filter shows no channel. */
lv_obj_t *nn_tv_nothing(lv_obj_t *parent, size_t filter, bool vi);
