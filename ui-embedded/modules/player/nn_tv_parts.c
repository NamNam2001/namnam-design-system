#include "nn_tv_parts.h"

#include "nn_chips.h"
#include "nn_empty_state.h"

#include <string.h>

static const char *chip_words(lv_obj_t *chips, size_t index)
{
    lv_obj_t *pill = lv_obj_get_child(lv_obj_get_child(chips, (int32_t)index), 0);
    return lv_label_get_text(lv_obj_get_child(pill, -1));
}

bool nn_tv_chips(lv_obj_t *chips, const nn_tv_groups_t *groups, bool vi, lv_event_cb_t click, void *context)
{
    bool same = lv_obj_get_child_count(chips) == NN_TV_FILTER_GROUPS + groups->count;
    for (size_t i = 0; same && i < groups->count; i++)
        same = !strcmp(chip_words(chips, NN_TV_FILTER_GROUPS + i), nn_tv_group_label(groups->names[i], vi));
    if (same) return false;
    lv_obj_clean(chips);
    nn_chips_add(chips, vi ? u8"T\u1ea5t c\u1ea3" : "All", false);
    nn_chips_add(chips, vi ? u8"Y\u00eau th\u00edch" : "Favourites", true);
    for (size_t i = 0; i < groups->count; i++) nn_chips_add(chips, nn_tv_group_label(groups->names[i], vi), false);
    const uint32_t count = lv_obj_get_child_count(chips);
    for (uint32_t i = 0; i < count; i++)
        lv_obj_add_event_cb(lv_obj_get_child(chips, (int32_t)i), click, LV_EVENT_CLICKED, context);
    return true;
}

lv_obj_t *nn_tv_nothing(lv_obj_t *parent, size_t filter, bool vi)
{
    const bool favorites = filter == NN_TV_FILTER_FAVORITES;
    const char *title = favorites ? vi ? u8"Ch\u01b0a c\u00f3 k\u00eanh y\u00eau th\u00edch" : "No favourites yet" :
        vi ? u8"Kh\u00f4ng c\u00f3 k\u1ebft qu\u1ea3" : "Nothing to show";
    const char *hint = !favorites ? NULL : vi ? u8"Khi \u0111ang xem, b\u1ea5m ng\u00f4i sao \u0111\u1ec3 th\u00eam." :
        "While watching, tap the star to add the channel.";
    return nn_empty_state_create(parent, NN_EMPTY_STATE_EMPTY, NULL, title, hint, NULL, NULL, NULL);
}
