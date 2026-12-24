#include "nn_tv_guide.h"

#include <string.h>

enum { SECONDS_PER_MINUTE = 60, MINUTES_PER_HOUR = 60, MINUTES_PER_DAY = 1440, PERCENT = 100 };

nn_tv_groups_t nn_tv_groups(const nn_model_channel_catalog_t *catalog)
{
    nn_tv_groups_t groups = {0};
    for (size_t i = 0; i < catalog->channels_count && groups.count < NN_TV_GROUPS_MAX; i++) {
        const char *name = catalog->channels[i].group;
        if (!name || !*name) continue;
        size_t at = 0;
        while (at < groups.count && strcmp(groups.names[at], name)) at++;
        if (at == groups.count) groups.names[groups.count++] = name;
    }
    return groups;
}

const char *nn_tv_group_label(const char *group, bool vi)
{
    static const char *const english[][2] = {
        { "Phim", "Movies" }, { u8"Thi\u1ebfu nhi", "Kids" }, { u8"\u0110\u1ecba ph\u01b0\u01a1ng", "Local" },
        { u8"T\u1ed5ng h\u1ee3p", "General" },
    };
    for (size_t i = 0; !vi && i < sizeof(english) / sizeof(*english); i++)
        if (!strcmp(group, english[i][0])) return english[i][1];
    return group;
}

bool nn_tv_favorite(const nn_model_tv_state_t *state, const char *id)
{
    for (size_t i = 0; id && i < state->favorites_count; i++) if (!strcmp(state->favorites[i], id)) return true;
    return false;
}

bool nn_tv_matches(const nn_model_channel_t *channel, size_t filter, const nn_tv_groups_t *groups,
                   const nn_model_tv_state_t *state)
{
    if (filter == NN_TV_FILTER_ALL) return true;
    if (filter == NN_TV_FILTER_FAVORITES) return nn_tv_favorite(state, channel->id);
    const size_t group = filter - NN_TV_FILTER_GROUPS;
    return group < groups->count && channel->group && !strcmp(channel->group, groups->names[group]);
}

static bool timed(const nn_model_channel_t *channel, const nn_model_media_device_t *device)
{
    return channel->has_now && channel->has_now_start_s && channel->has_now_end_s && device->has_now_s &&
           channel->now_end_s > channel->now_start_s;
}

int nn_tv_progress(const nn_model_channel_t *channel, const nn_model_media_device_t *device)
{
    if (!timed(channel, device)) return -1;
    if (device->now_s <= channel->now_start_s) return 0;
    if (device->now_s >= channel->now_end_s) return PERCENT;
    return (int)((device->now_s - channel->now_start_s) * PERCENT / (channel->now_end_s - channel->now_start_s));
}

int nn_tv_minutes_left(const nn_model_channel_t *channel, const nn_model_media_device_t *device)
{
    if (!timed(channel, device) || device->now_s >= channel->now_end_s) return -1;
    return (int)((channel->now_end_s - device->now_s + SECONDS_PER_MINUTE - 1) / SECONDS_PER_MINUTE);
}

void nn_tv_clock(uint64_t utc_s, const nn_model_media_device_t *device, int *hour, int *minute)
{
    int64_t minutes = ((int64_t)(utc_s / SECONDS_PER_MINUTE) + device->utc_offset_minutes) % MINUTES_PER_DAY;
    if (minutes < 0) minutes += MINUTES_PER_DAY;
    *hour = (int)(minutes / MINUTES_PER_HOUR);
    *minute = (int)(minutes % MINUTES_PER_HOUR);
}
