#pragma once
#include "nn_model.h"

/* Pure rules of the TV list: which channels a filter shows and how far the programme on air is.
 * The web twin is design/specimen/modules/tv-guide.js. */

enum { NN_TV_FILTER_ALL, NN_TV_FILTER_FAVORITES, NN_TV_FILTER_GROUPS, NN_TV_GROUPS_MAX = 16 };

/* The groups in the data, in order of appearance. They borrow the catalog's text, so use them at once
 * and do not store them. */
typedef struct {
    const char *names[NN_TV_GROUPS_MAX];
    size_t count;
} nn_tv_groups_t;

nn_tv_groups_t nn_tv_groups(const nn_model_channel_catalog_t *catalog);
/* The words on a chip. The known group names have an English form, others stay as written. */
const char *nn_tv_group_label(const char *group, bool vi);
bool nn_tv_favorite(const nn_model_tv_state_t *state, const char *id);
/* filter: all, favourites, or NN_TV_FILTER_GROUPS plus the index of a group. */
bool nn_tv_matches(const nn_model_channel_t *channel, size_t filter, const nn_tv_groups_t *groups,
                   const nn_model_tv_state_t *state);
/* Percent of the programme on air, or -1 while its times or the clock are not known. */
int nn_tv_progress(const nn_model_channel_t *channel, const nn_model_media_device_t *device);
/* Whole minutes that are left, rounded up, or -1. */
int nn_tv_minutes_left(const nn_model_channel_t *channel, const nn_model_media_device_t *device);
/* Local hour and minute of a UTC time. */
void nn_tv_clock(uint64_t utc_s, const nn_model_media_device_t *device, int *hour, int *minute);
