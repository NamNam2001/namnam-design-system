/* Simulated F21 transport. Image identifiers are resolved by the host. */
(function () {
  'use strict';

  // id, title, title in Vietnamese, channel, seconds (null while live), topics
  const videos = [
    ['walkHanoi01', 'A morning walk through H\u00e0 N\u1ed9i', '\u0110i\u1ec3m h\u1eb9n b\u1ea3n s\u1eafc: bu\u1ed5i s\u00e1ng \u1edf ph\u1ed1 c\u1ed5 H\u00e0 N\u1ed9i', 'City Walks', 742, 'travel'],
    ['coffeeVN001', 'Vietnamese coffee at home', 'C\u00e0 ph\u00ea s\u1eefa \u0111\u00e1 pha t\u1ea1i nh\u00e0', 'Kitchen Notes', 213, 'cooking'],
    ['coastal0001', 'Live from the coast', 'Tr\u1ef1c ti\u1ebfp t\u1eeb bi\u1ec3n Nha Trang', 'Coast Watch', null, 'news'],
    ['gardenVN001', 'A small balcony garden', 'Khu v\u01b0\u1eddn nh\u1ecf tr\u00ean ban c\u00f4ng', 'Green Spaces', 426, 'cooking'],
    ['riverVN0001', 'Along the Mekong', 'D\u1ecdc d\u00f2ng M\u00ea K\u00f4ng', 'Field Notes', 3751, 'travel'],
    ['railway0001', 'The train to \u0110\u00e0 N\u1eb5ng', 'Chuy\u1ebfn t\u00e0u \u0111\u1ebfn \u0110\u00e0 N\u1eb5ng', 'Field Notes', 1280, 'travel'],
  ];
  const videoRows = (vi) => videos.map(([id, title, title_vi, channel, duration_s], index) =>
    ({ id, title: vi ? title_vi : title, channel, duration_s, live: duration_s === null, thumb: 'video-' + index }));
  const topicIds = Object.fromEntries(videos.map(([id, , , , , topic]) => [id, topic]));
  const searchable = Object.fromEntries(videos.map(([id, ...words]) => [id, words.slice(0, 3).join(' ').toLowerCase()]));
  // The host names its topics in the language of the panel. No sample video has the last one.
  const TOPICS = [['cooking', 'Cooking', 'N\u1ea5u \u0103n'], ['travel', 'Travel', 'Du l\u1ecbch'], ['news', 'News', 'Tin t\u1ee9c'], ['kids', 'Kids', 'Thi\u1ebfu nhi']];
  const RECENT = '@recent';
  const RESUME_NOTICE_MS = 4000, NEXT_SECONDS = 5, STILL_SECONDS = 45, WATCHED_END = 95;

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

  function create({ receive = () => {}, schedule = setTimeout, cancel = clearTimeout, vi = false } = {}) {
    const rows = videoRows(vi);
    const item = (kind, id) => (kind === 'tv' ? channels : rows).find((row) => row.id === id);
    const topics = TOPICS.map(([id, en, name]) => ({ id, title: vi ? name : en }));
    let watched = { walkHanoi01: 34, gardenVN001: 78, riverVN0001: 100 };
    let recent = ['walkHanoi01', 'gardenVN001', 'riverVN0001'];
    let video = { autoplay: true, previous: false, next: false };
    let resumeAt = null;
    let notice = null;
    let noticing, nexting;
    let report = null;
    let pending, listing, saving, scheduling;
    let tv = { favorites: ['vtv1', 'htv7'], last_id: 'vtv3', sleep_minutes: 0, sleep_end_s: null };
    const level = (value) => ({ ready: true, value, min: 0, max: 100, step: 5, pending: false });
    let device = { now_s: NOW_S, utc_offset_minutes: 420, online: true, volume: level(35), muted: false,
      brightness: level(80) };
    let online = true;
    let fail = false;
    let request = { kind: 'yt', q: '', topic: '' };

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

    const inTopic = (topic) => topic === RECENT ? recent.map((id) => item('yt', id))
      : rows.filter(({ id }) => !topic || topicIds[id] === topic);

    function list(kind, q = '', topic = '') {
      request = { kind, q, topic };
      cancel(listing);
      receive({ type: 'catalog', kind, state: 'loading', items: [] });
      listing = schedule(() => {
        const words = q.trim().toLowerCase();
        const found = kind === 'tv' ? channels : words ? rows.filter(({ id }) => searchable[id].includes(words)) : inTopic(topic);
        const state = !online ? 'offline' : fail ? 'error' : found.length ? 'ready' : 'empty';
        receive({ type: 'catalog', kind, state, items: state === 'ready' ? found : [] });
      }, 250);
    }

    // ----------------------------------------------------------- Videos: the host owns every time and list.

    const queue = (id) => rows.slice(rows.findIndex((row) => row.id === id) + 1);

    function setVideo(next) {
      video = { ...video, ...next };
      receive({ type: 'video', video });
    }

    function tell(next) {
      cancel(noticing);
      notice = next;
      receive({ type: 'notice', notice });
    }

    /* Counts a notice down in place. */
    function count(next, done) {
      tell(next);
      noticing = schedule(() => (notice.seconds > 1 ? count({ ...notice, seconds: notice.seconds - 1 }, done) : done()), 1000);
    }

    function remember() {
      if (report?.kind !== 'yt') return;
      const { id, position_ms, duration_ms } = report;
      recent = [id, ...recent.filter((other) => other !== id)];
      if (duration_ms) watched = { ...watched, [id]: Math.round(position_ms / duration_ms * 100) };
    }

    function watch(id, state) {
      const row = item('yt', id);
      if (!row) return;
      remember();
      tell(null);
      if (report) receive({ type: 'switch', video: row });
      const percent = watched[id] ?? 0;
      resumeAt = row.duration_s && percent > 0 && percent < WATCHED_END ? Math.round(row.duration_s * percent / 100) * 1000 : null;
      setVideo({ previous: rows[0].id !== id, next: queue(id).length > 0 });
      start('yt', id, state, resumeAt ?? 0);
    }

    function change(id) {
      if (report?.kind === 'yt' && id && id !== report.id) watch(id, 'switching');
    }

    function finish() {
      const [next] = queue(report.id);
      if (!video.autoplay || !next) return emit('ended');
      emit('paused');
      count({ kind: 'next', title: next.title, seconds: NEXT_SECONDS }, () => change(next.id));
    }

    function askStillWatching() {
      if (report?.kind === 'yt') count({ kind: 'still_watching', seconds: STILL_SECONDS }, () => emit('ended'));
    }

    function loadNext(id) {
      cancel(nexting);
      receive({ type: 'next', id, state: 'loading', items: [] });
      nexting = schedule(() => {
        const items = online && !fail ? queue(id) : [];
        receive({ type: 'next', id, items, state: !online || fail ? 'error' : items.length ? 'ready' : 'empty' });
      }, 400);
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
        if (kind !== 'yt' || resumeAt === null) return;
        tell({ kind: 'resumed', position_ms: resumeAt });
        resumeAt = null;
        noticing = schedule(() => tell(null), RESUME_NOTICE_MS);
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
        case 'MEDIA_TOPIC': list('yt', '', intent.topic); break;
        case 'MEDIA_VIDEO_STEP':
          if (report?.kind === 'yt') change(rows[rows.findIndex(({ id }) => id === report.id) + intent.step]?.id);
          break;
        case 'MEDIA_PLAY': change(intent.id); break;
        case 'MEDIA_NEXT_LIST': loadNext(intent.id); break;
        case 'MEDIA_AUTOPLAY': setVideo({ autoplay: intent.on }); break;
        case 'MEDIA_CANCEL_NEXT':
        case 'MEDIA_STILL_WATCHING': tell(null); break;
        case 'MEDIA_OPEN':
          if (intent.kind === 'yt') watch(intent.id, 'opening');
          else start(intent.kind, intent.id, 'opening');
          break;
        case 'MEDIA_CLOSE':
          cancel(pending);
          if (report?.kind === 'tv') patch({ tv: { last_id: report.id } });
          remember();
          tell(null);
          report = null;
          receive({ type: 'player', report });
          break;
        case 'MEDIA_RETRY':
          if (report?.state === 'error') start(report.kind, report.id, 'opening', report.position_ms);
          else if (!report) list(request.kind, request.q, request.topic);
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
      emit('playing', { position_ms });
      if (position_ms === report.duration_ms) finish();
    }

    function simulate(state) {
      if (!report) return;
      cancel(pending);
      emit(state, { error_code: state === 'error' ? 'stream_failed' : null });
    }

    return { list, send, advance, simulate, item, patch, askStillWatching, state: () => ({ device, tv, topics, video }),
      watched: (id) => watched[id] ?? 0,
      setRecent: (ids) => { recent = ids; },
      setOnline: (value) => { online = value; device = { ...device, online: value }; },
      setFailure: (value) => { fail = value; } };
  }

  globalThis.NNMediaMock = { create };
})();
