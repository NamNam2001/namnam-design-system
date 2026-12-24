/* Pure rules of the TV guide: filters, progress and minutes. Mirrors ui-embedded/modules/player/nn_tv_guide.c. */
(function () {
  'use strict';

  const LABELS = { Phim: 'movies', 'Thi\u1ebfu nhi': 'kids', '\u0110\u1ecba ph\u01b0\u01a1ng': 'local', 'T\u1ed5ng h\u1ee3p': 'general' };

  /** The groups in the data, in their order of appearance. */
  const groups = (channels) => [...new Set(channels.map(({ group }) => group).filter(Boolean))];

  /** The message key of a group that has a translation, else null. */
  const groupKey = (group) => LABELS[group] ?? null;

  /** filter: 'all', 'favorites' or a group as { group }. */
  function matches(channel, filter, favorites) {
    if (filter === 'all') return true;
    if (filter === 'favorites') return favorites.includes(channel.id);
    return channel.group === filter.group;
  }

  const timed = (channel, now_s) => channel.now != null && channel.now_start_s != null && channel.now_end_s != null &&
    now_s != null && channel.now_end_s > channel.now_start_s;

  function progress(channel, now_s) {
    if (!timed(channel, now_s)) return null;
    const part = (now_s - channel.now_start_s) / (channel.now_end_s - channel.now_start_s);
    return Math.trunc(Math.max(0, Math.min(1, part)) * 100);
  }

  const minutesLeft = (channel, now_s) => !timed(channel, now_s) || now_s >= channel.now_end_s ? null
    : Math.ceil((channel.now_end_s - now_s) / 60);

  function clock(utc_s, utc_offset_minutes) {
    const minutes = (((Math.floor(utc_s / 60) + utc_offset_minutes) % 1440) + 1440) % 1440;
    return String(Math.floor(minutes / 60)).padStart(2, '0') + ':' + String(minutes % 60).padStart(2, '0');
  }

  globalThis.NNTvGuide = { groups, groupKey, matches, progress, minutesLeft, clock };
})();
