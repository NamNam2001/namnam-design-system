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

  const channels = [
    ['vtv1', 'VTV1', 'Morning news'], ['vtv2', 'VTV2', 'Science and life'],
    ['vtv3', 'VTV3', 'Weekend stories'], ['vtv4', 'VTV4', null],
    ['htv7', 'HTV7', 'Music hour'], ['htv9', 'HTV9', null],
    ['vtv5', 'VTV5', null], ['vtv9', 'VTV9', 'Southern life'],
  ].map(([id, name, now], index) =>
    ({ id, name, group: 'Vi\u1ec7t Nam', number: index + 1, logo: 'channel-' + index, now }));

  const item = (kind, id) => (kind === 'tv' ? channels : videos).find((row) => row.id === id);

  function create({ receive = () => {}, schedule = setTimeout, cancel = clearTimeout } = {}) {
    let report = null;
    let pending, listing, lastChannel;
    let online = true;
    let fail = false;
    let request = { kind: 'yt', q: '' };

    function emit(state, patch = {}) {
      report = { ...report, ...patch, state, buffering: state === 'buffering' };
      receive({ type: 'player', report });
    }

    function list(kind, q = '') {
      request = { kind, q };
      cancel(listing);
      receive({ type: 'catalog', kind, state: 'loading', items: [] });
      listing = schedule(() => {
        const rows = kind === 'tv' ? channels : videos.filter(({ title, channel }) =>
          (title + ' ' + channel).toLowerCase().includes(q.trim().toLowerCase()));
        const state = !online ? 'offline' : fail ? 'error' : rows.length ? 'ready' : 'empty';
        receive({ type: 'catalog', kind, state, items: state === 'ready' ? rows : [], lastChannel });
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
        if (kind === 'tv') lastChannel = id;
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
          if (report?.kind === 'tv' && ['playing', 'switching', 'buffering'].includes(report.state) &&
              Math.abs(intent.step) === 1) {
            const index = channels.findIndex(({ id }) => id === report.id);
            start('tv', channels[(index + intent.step + channels.length) % channels.length].id, 'switching');
          }
          break;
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

    return { list, send, advance, simulate, item, setOnline: (value) => { online = value; },
      setFailure: (value) => { fail = value; } };
  }

  globalThis.NNMediaMock = { create };
})();
