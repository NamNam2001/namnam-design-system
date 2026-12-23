/* Simulated F21 transport. Image identifiers are resolved by the host. */
(function () {
  'use strict';

  const videos = [
    ['walkHanoi01', 'A morning walk through H\u00e0 N\u1ed9i', 'City Walks', 742],
    ['coffeeVN001', 'Vietnamese coffee at home', 'Kitchen Notes', 213],
    ['coastal0001', 'Live from the coast', 'Coast Watch', null],
    ['gardenVN001', 'A small balcony garden', 'Green Spaces', 426],
    ['riverVN0001', 'Along the Mekong', 'Field Notes', 3751],
    ['railway0001', 'The train to \u0110\u00e0 N\u1eb5ng', 'Field Notes', 1280],
  ].map(([id, title, channel, duration_s], index) =>
    ({ id, title, channel, duration_s, live: duration_s === null, thumb: 'video-' + index }));

  const NOW_S = 1792853000;
  const PROGRAMME_S = 3600;
  const SCHEDULE_ITEMS = 12;
  const KIDS = 'Thi\u1ebfu nhi', LOCAL = '\u0110\u1ecba ph\u01b0\u01a1ng';
  // id, name, number, group, programme, minutes since it began
  const channels = [
    ['vtv1', 'VTV1', 1, 'VTV', 'Morning news', 40], ['vtv2', 'VTV2', 2, 'VTV', 'Science and life', 15],
    ['vtv3', 'VTV3', 3, 'VTV', 'Weekend stories', 50], ['vtv4', 'VTV4', 4, 'VTV', null],
    ['vtv5', 'VTV5', 5, 'VTV', null], ['vtv9', 'VTV9', 9, 'VTV', 'Southern life', 30],
    ['htv7', 'HTV7', 11, 'HTV', 'Music hour', 5], ['htv9', 'HTV9', 12, 'HTV', null],
    ['cinemax', 'Cinemax', 21, 'Phim', 'The last warrior', 20], ['hbo', 'HBO', 22, 'Phim', 'The secret mission', 45],
    ['cartoonito', 'Cartoonito', 32, KIDS, 'Tom and Jerry', 10], ['dongnai1', '\u0110\u1ed3ng Nai 1', 41, LOCAL, null],
  ].map(([id, name, number, group, now, started]) => ({ id, name, number, group, logo: 'channel-' + id, now,
    now_start_s: now ? NOW_S - started * 60 : null, now_end_s: now ? NOW_S - started * 60 + PROGRAMME_S : null }));

  const item = (kind, id) => (kind === 'tv' ? channels : videos).find((row) => row.id === id);

  function create({ receive = () => {}, schedule = setTimeout, cancel = clearTimeout } = {}) {
    let report = null;
    let pending, listing, saving, scheduling;
    let tv = { favorites: ['vtv1', 'htv7'], last_id: 'vtv3', sleep_minutes: 0, sleep_end_s: null };
    const level = (value) => ({ ready: true, value, min: 0, max: 100, step: 5, pending: false });
    let device = { now_s: NOW_S, utc_offset_minutes: 420, online: true, volume: level(35), muted: false,
      brightness: level(80) };
    let online = true;
    let fail = false;
    let request = { kind: 'yt', q: '' };

    function emit(state, patch = {}) {
      report = { ...report, ...patch, state, buffering: state === 'buffering' };
      receive({ type: 'player', report });
    }

    /* The host keeps the device state. The UI shows what is reported here. */
    function patch(next) {
      device = { ...device, ...next.device };
      tv = { ...tv, ...next.tv };
      receive({ type: 'state', device, tv });
    }

    function setLevel(key, value) {
      if (!Number.isInteger(value) || value < 0 || value > 100) return;
      patch({ device: { [key]: { ...device[key], value, pending: true } } });
      cancel(saving);
      saving = schedule(() => patch({ device: { [key]: { ...device[key], pending: false } } }), 150);
    }

    function programmes(id) {
      const row = item('tv', id);
      if (!row?.now) return [];
      return Array.from({ length: SCHEDULE_ITEMS }, (_, i) => ({
        title: i ? ['Weather', 'Evening film', 'Discover the world', 'Late news'][i % 4] : row.now,
        start_s: row.now_start_s + i * PROGRAMME_S,
        end_s: i === SCHEDULE_ITEMS - 1 ? null : row.now_start_s + (i + 1) * PROGRAMME_S }));
    }

    function loadSchedule(id) {
      cancel(scheduling);
      receive({ type: 'schedule', id, state: 'loading', items: [] });
      scheduling = schedule(() => {
        const items = online && !fail ? programmes(id) : [];
        receive({ type: 'schedule', id, items, state: !online || fail ? 'error' : items.length ? 'ready' : 'empty' });
      }, 400);
    }

    function tune(id) {
      if (report?.kind !== 'tv' || !item('tv', id) || id === report.id) return;
      patch({ tv: { last_id: report.id } });
      start('tv', id, 'switching');
    }

    function list(kind, q = '') {
      request = { kind, q };
      cancel(listing);
      receive({ type: 'catalog', kind, state: 'loading', items: [] });
      listing = schedule(() => {
        const rows = kind === 'tv' ? channels : videos.filter(({ title, channel }) =>
          (title + ' ' + channel).toLowerCase().includes(q.trim().toLowerCase()));
        const state = !online ? 'offline' : fail ? 'error' : rows.length ? 'ready' : 'empty';
        receive({ type: 'catalog', kind, state, items: state === 'ready' ? rows : [] });
      }, 250);
    }

    function start(kind, id, state, position_ms = 0) {
      const row = item(kind, id);
      if (!row) return;
      cancel(pending);
      report = { kind, id, position_ms, duration_ms: row.duration_s == null ? null : row.duration_s * 1000,
        error_code: null };
      emit(state);
      pending = schedule(() => {
        if (!online || fail) return emit('error', { error_code: online ? 'stream_failed' : 'offline' });
        emit('playing');
      }, 650);
    }

    function seek(position) {
      if (!['playing', 'paused'].includes(report?.state) || report.kind !== 'yt' ||
          report.duration_ms === null || !Number.isSafeInteger(position)) return;
      start('yt', report.id, 'buffering', Math.max(0, Math.min(report.duration_ms, position)));
    }

    function send(intent) {
      switch (intent.type) {
        case 'MEDIA_SEARCH':
          if (typeof intent.q === 'string' && [...intent.q].length <= 100) list('yt', intent.q);
          break;
        case 'MEDIA_OPEN': start(intent.kind, intent.id, 'opening'); break;
        case 'MEDIA_CLOSE':
          cancel(pending);
          if (report?.kind === 'tv') patch({ tv: { last_id: report.id } });
          report = null;
          receive({ type: 'player', report });
          break;
        case 'MEDIA_RETRY':
          if (report?.state === 'error') start(report.kind, report.id, 'opening', report.position_ms);
          else if (!report) list(request.kind, request.q);
          break;
        case 'MEDIA_TOGGLE_PAUSE':
          if (report?.kind === 'yt' && ['playing', 'paused'].includes(report.state)) {
            emit(report.state === 'playing' ? 'paused' : 'playing');
          }
          break;
        case 'MEDIA_SEEK': seek(intent.position_ms); break;
        case 'MEDIA_SEEK_REL':
          if (report && Math.abs(intent.delta_ms) === 10000) seek(report.position_ms + intent.delta_ms);
          break;
        case 'MEDIA_CHANNEL_STEP':
          if (report?.kind === 'tv' && ['playing', 'switching', 'buffering', 'error'].includes(report.state) &&
              Math.abs(intent.step) === 1) {
            const index = channels.findIndex(({ id }) => id === report.id);
            tune(channels[(index + intent.step + channels.length) % channels.length].id);
          }
          break;
        case 'MEDIA_TUNE':
        case 'MEDIA_LAST_CHANNEL': tune(intent.id); break;
        case 'MEDIA_FAVORITE':
          patch({ tv: { favorites: intent.favorite ? [...new Set([...tv.favorites, intent.id])]
            : tv.favorites.filter((id) => id !== intent.id) } });
          break;
        case 'MEDIA_VOLUME': setLevel('volume', intent.value); break;
        case 'MEDIA_BRIGHTNESS': setLevel('brightness', intent.value); break;
        case 'MEDIA_MUTE': patch({ device: { muted: intent.muted } }); break;
        case 'MEDIA_SLEEP':
          patch({ tv: { sleep_minutes: intent.minutes,
            sleep_end_s: intent.minutes ? device.now_s + intent.minutes * 60 : null } });
          break;
        case 'MEDIA_SCHEDULE': loadSchedule(intent.id); break;
      }
    }

    function advance(ms) {
      if (report?.state !== 'playing' || report.duration_ms === null || ms <= 0) return;
      const position_ms = Math.min(report.duration_ms, report.position_ms + ms);
      emit(position_ms === report.duration_ms ? 'ended' : 'playing', { position_ms });
    }

    function simulate(state) {
      if (!report) return;
      cancel(pending);
      emit(state, { error_code: state === 'error' ? 'stream_failed' : null });
    }

    return { list, send, advance, simulate, item, patch, state: () => ({ device, tv }),
      setOnline: (value) => { online = value; device = { ...device, online: value }; },
      setFailure: (value) => { fail = value; } };
  }

  globalThis.NNMediaMock = { create };
})();
