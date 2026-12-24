/* Local study only. Reuse the T5d model for Chat, preferences and provisioning.
   Report buttons advance the mock clock. No device calls or credential storage. */
(function () {
  const M = Chatbot;
  const root = document.getElementById('panel');
  const syncTheme = () => { root.parentElement.dataset.theme = DS.theme(); };
  syncTheme();
  DS.onChange(syncTheme);
  const t = key => NN.t('desk.' + key);
  const bot = key => NN.t('bot.' + key);
  const scenes = ['Home', 'Calendar', 'Apps', 'Controls', 'Chat controls', 'Muted', 'Offline',
    'Vietnamese content', 'Long SSID', 'Reconnecting', 'Fixed backlight', 'No reports', 'Saving',
    'Refused', 'Syncing', 'Unavailable', 'Stale', 'Midnight', 'Leap month', 'Six weeks',
    'Month loading', 'Month failed', 'Nine apps', 'No apps', 'Game', 'Chat', 'Settings', 'Networks',
    'Keyboard', 'Upgrade'];
  const network = { wifi: 'connected', online: true, ssid: 'Studio', saved: 'Studio' };
  const clock = { state: 'valid', time: '09:41', local: '2026-12-30',
    lunar: { day: 22, month: 11, year: 2026, date: '2026-12-30' } };
  const weather = { state: 'fresh', day: clock.local, sky: 'partly', current: 21.5, low: 18, high: 26, updated: '08:55' };
  const forecast = [['2026-12-31', 'clear', 19, 27], ['2027-01-01', 'partly', 20, 26],
    ['2027-01-02', 'rain', 18, 23], ['2027-01-03', 'cloudy', 17, 24]]
    .map(([date, sky, min, max]) => ({ date, sky, min, max }));

  // Three illustrative snapshots anchored to the T5 date fixture. No lunar converter in the UI.
  function months() {
    return [[10, 9, 29], [11, 9, 30], [12, 8, 30]].map(([month, first, priorLength]) => {
      const start = new Date(Date.UTC(2026, month, 1));
      const count = new Date(Date.UTC(2026, month + 1, 0)).getUTCDate();
      const days = Array.from({ length: count }, (_, i) => ({
        date: new Date(Date.UTC(2026, month, i + 1)).toISOString().slice(0, 10),
        lunar: { day: i + 2 - first + (i + 1 < first ? priorLength : 0), month: month - (i + 1 < first ? 1 : 0) },
      }));
      return { start, days };
    });
  }
  function registry(name) {
    if (name === 'No apps') return [];
    const items = [
      ['chat', 'chat', bot('chat')], ['settings', 'settings', bot('settings')],
      ['wifi', 'wifi', 'Wi-Fi'], ['calendar', 'calendar_month', t('calendar')],
    ];
    if (name !== 'Nine apps' && window.NNMediaScreen) items.push(['yt', 'play_circle', 'YouTube'], ['tv', 'tv', NN.t('media.tv')]);
    if (name !== 'Nine apps' && window.NNCaroScreen) items.push(['games', 'sports_esports', t('games')]);
    if (name !== 'Nine apps' && hasGame) items.push(['game', 'videogame_asset', t('game')]);
    if (name === 'Nine apps') items.push(['clock', 'schedule', t('clock')],
      ['controls', 'tune', DS.L({ en: 'Controls', vi: 'Điều khiển' })], ['volume', 'volume_up', bot('volume')],
      ['brightness', 'brightness_6', t('brightness')], ['mute', 'volume_off', t('mute')]);
    return items.map(([id, icon, label]) => ({ id, icon, label }));
  }

  let hasGame = false, sceneName; // The host says whether it has the game.
  const legacy = document.body.dataset.study === 'chatbot';
  const media = window.NNMediaScreen?.mount(document.getElementById('media'), {
    videoBrightness: new URLSearchParams(location.search).has('videoBrightness'), onControls: () => send('controls') });
  const caro = window.NNCaroScreen?.mount(document.getElementById('caro'), { onControls: () => send('controls'),
    onLeave: () => { s.appsOpen = true; render(); }, device: { time: clock.time, online: true } });
  const game = window.NNGameScreen?.mount(document.getElementById('game'), { panel: root,
    onLeave: () => { s.panel = false; event('nav', { route: 'home' }); s.appsOpen = s.calendar = false; render(); } });
  let refusal = null; // Why the host cannot open the game now.
  function setGame(available) {
    hasGame = available;
    s.apps = registry(sceneName);
    s.appPage = Math.max(0, Math.min(Math.ceil(s.apps.length / 8) - 1, s.appPage));
  }
  const app = () => [media, caro].find((one) => one?.active); // The app that covers the assistant.
  let s, now;
  const event = (type, data = {}) => { s = M.reduce(s, { type, ...data }, now); };
  const report = (phase, data) => event('setup', { id: s.setup.id, phase, ...data });
  const networks = () => report('networks', { networks: [
    { ssid: 'Studio', bars: 4, secured: true }, { ssid: 'Guest', bars: 2, secured: false },
    { ssid: 'Lab', bars: 3, secured: true }, { ssid: 'Office', bars: 1, secured: true },
  ] });
  function respond(ok) {
    for (const [key, p] of Object.entries(s.pending)) event('saved', { key, id: p.id, ok });
  }
  function adjust({ key, value }) {
    if (!s.panel || s.operation || s.pending[key] || s[key] == null || value === s[key]) return;
    const id = s.seq + 1;
    s = { ...s, seq: id, saveError: false, pending: { ...s.pending, [key]: { id, at: now, value } } };
  }
  function scene(name) {
    now = 0;
    game?.hide();
    sceneName = name;
    hasGame = name === 'Game' && !!game;
    refusal = null;
    s = { ...M.init(DS.locale()), clock, weather, forecast, months: months(), month: 1,
      config: { assistant_name: bot('assistant') }, bars: 4, apps: registry(name), appPage: 0,
      calendar: ['Calendar', 'Six weeks', 'Month loading', 'Month failed'].includes(name),
      appsOpen: ['Apps', 'Nine apps', 'No apps', 'Game'].includes(name),
      panel: ['Controls', 'Chat controls', 'Muted', 'Offline', 'Long SSID', 'Reconnecting',
        'Fixed backlight', 'No reports', 'Saving', 'Refused', 'Upgrade'].includes(name) };
    event('network', network);
    if (name !== 'No reports') {
      event('report', { key: 'volume', value: 45, range: [0, 100, 5] });
      event('report', { key: 'muted', value: name === 'Muted' });
      if (name !== 'Fixed backlight') event('report', { key: 'brightness', value: 70 });
      event('report', { key: 'locale', value: s.locale });
      event('metadata', { model: 'ESP32-S31', version: '1.0.0' });
    }
    if (name === 'Six weeks') s.month = 0;
    if (name === 'Month loading') s.months[1].source = t('loading');
    if (name === 'Month failed') s.months[1].source = bot('noLunar');
    if (name === 'Syncing' || name === 'Unavailable') {
      event('clock', { data: { state: name === 'Syncing' ? 'syncing' : 'noTime' } });
      event('weather', { data: { state: name === 'Syncing' ? 'loadingWeather' : 'noWeather' } });
      s.forecast = [];
    }
    if (name === 'Midnight') event('clock', { data: { ...clock, local: '2026-12-31', time: '00:00' } });
    if (name === 'Leap month') event('clock', { data: { ...clock, lunar: { ...clock.lunar, leap: true } } });
    if (['Stale', 'Midnight', 'Offline'].includes(name)) event('weather', { data: { ...weather, state: 'stale' } });
    if (name === 'Offline') events.Disconnect();
    if (name === 'Reconnecting') event('network', { wifi: 'reconnecting', online: false });
    if (name === 'Long SSID') event('network', { ...network, ssid: 'Demo-Conference-Room-Floor-00001' });
    if (name === 'Saving' || name === 'Refused') adjust({ key: 'volume', value: 75 });
    if (name === 'Refused') respond(false);
    if (name === 'Upgrade') event('operation', { value: 'upgrade' });
    if (['Chat', 'Chat controls', 'Vietnamese content'].includes(name)) {
      event('turn', { session: 1, turn: 1, phase: 'speaking' });
      const lines = [
        { en: 'What day is it?', vi: 'Hôm nay là thứ mấy?' },
        { en: 'It is Wednesday.', vi: 'Hôm nay là thứ Tư.' },
        { en: 'How is the weather?', vi: 'Thời tiết hôm nay thế nào?' },
        { en: 'Partly cloudy with a high of 26 degrees.', vi: 'Có mây rải rác, nhiệt độ cao nhất 26 độ.' },
        { en: 'Will it rain tomorrow?', vi: 'Ngày mai có mưa không?' },
        { en: 'Tomorrow looks sunny.', vi: 'Ngày mai trời nắng.' },
      ];
      lines.forEach((copy, index) => event('message', { session: 1, turn: 1, id: index + 1,
        rev: 1, final: true, role: index % 2 ? 'assistant' : 'you',
        text: name === 'Vietnamese content' ? copy.vi : DS.L(copy) }));
      event('terminal', { session: 1, turn: 1, phase: 'idle' });
    }
    if (name === 'Settings') event('nav', { route: 'settings' });
    if (name === 'Networks' || name === 'Keyboard') {
      event('ask');
      event('confirm');
      networks();
      if (name === 'Keyboard') event('pick', { index: 0 });
    }
    render();
  }

  function open(id) {
    if (id === 'wifi' && s.panel) return event('ask');
    if (M.locked(s)) return;
    if (media && (id === 'yt' || id === 'tv')) {
      media.browse(id, () => { s.appsOpen = true; render(); });
      return;
    }
    if (caro && id === 'games') return caro.open();
    if (id === 'game') return refusal ? game.failed(refusal) : game.show();
    if (id === 'home') s.calendar = false;
    s.appsOpen = s.panel = false;
    if (id === 'wifi') event('ask');
    else if (id === 'chat' || id === 'settings' || id === 'home') event('nav', { route: id });
    else if (id === 'calendar' || id === 'clock') {
      event('nav', { route: 'home' });
      s.calendar = id === 'calendar';
      s.month = 1;
    } else s.panel = true;
  }
  function send(type, data) {
    if (legacy) now = performance.now();
    switch (type) {
      case 'controls': s.panel = true; break;
      case 'apps':
        if (M.locked(s)) return;
        s.appsOpen = true;
        s.appPage = 0;
        break;
      case 'back':
        if (s.panel) s.panel = false;
        else if (s.appsOpen) s.appsOpen = false;
        else return;
        break;
      case 'more': s.appPage = Math.max(0, Math.min(Math.ceil(s.apps.length / 8) - 1, s.appPage + data)); break;
      case 'month': s.month = Math.max(0, Math.min(s.months.length - 1, s.month + data)); break;
      case 'today': s.month = 1; break;
      case 'page':
        if (s.operation || s.calendar === data) return;
        s.calendar = data;
        s.month = 1;
        break;
      case 'adjust': adjust(data); break;
      case 'open': open(data); break;
      case 'interact': event(type); return;
      default:
        event(type, data);
        if (s.route !== 'home') s.calendar = false;
    }
    render();
  }
  // Reports of an app must not rebuild the pages behind it. Quick controls open over it.
  const render = () => {
    const controls = document.getElementById('controls');
    if (app() && !s.panel && controls.hidden) return;
    renderNavigation(s, send);
    app()?.cover(s.panel);
  };
  if (legacy) window.chatStudy = {
    get state() { return s; },
    init() {
      s = { ...M.init(DS.locale()), months: months(), month: 1, calendar: false, appsOpen: false,
        panel: false, apps: registry(), forecast, bars: 4, brightness: 70, muted: false };
    },
    event(type, data, at) {
      now = at;
      event(type, data);
      if (type === 'turn' && M.active(s)) s.panel = s.appsOpen = false;
      if (s.route !== 'home') s.calendar = false;
    },
    render, send,
  };

  // One pointer owner for the whole study. Native scrollers and control drags stay local.
  let start, suppress = false;
  root.addEventListener('pointerdown', e => {
    start = null;
    suppress = false;
    if (game?.active || (app() && !s.panel) || !e.isPrimary || e.button !== 0 || s.confirm || root.querySelector('input') ||
        e.target.closest('[role=slider],[role=switch],.bot-scroll')) return;
    const length = name => parseFloat(getComputedStyle(root).getPropertyValue('--nn-' + name));
    const bounds = root.getBoundingClientRect();
    const edge = length('gesture-edge');
    const owner = s.panel ? (e.target.closest('[role=dialog]') ? 'panel' : 'shade') : e.clientY - bounds.top <= edge ? 'top' :
      s.appsOpen ? 'apps' : bounds.bottom - e.clientY <= edge ? 'bottom' : s.route !== 'home' ? null :
      e.target.closest('table') ? 'month' : 'home';
    if (owner) start = { id: e.pointerId, owner, x: e.clientX, y: e.clientY,
      travel: length('gesture-travel'), cross: length('gesture-cross') };
  });
  root.addEventListener('pointercancel', () => { start = null; });
  root.addEventListener('pointerup', e => {
    if (start?.id !== e.pointerId) return;
    const { x, y, travel, cross, owner } = start;
    start = null;
    const dx = e.clientX - x, dy = e.clientY - y;
    suppress = Math.max(Math.abs(dx), Math.abs(dy)) > cross;
    if (owner === 'shade' && !suppress) {
      suppress = true;
      send('back');
      return;
    }
    if (Math.abs(dx) <= cross && Math.abs(dy) >= travel) {
      if (owner === 'top' && dy > 0) send('controls');
      if (owner === 'bottom' && dy < 0) send('apps');
      if ((['panel', 'shade'].includes(owner) && dy < 0) || (owner === 'apps' && dy > 0)) send('back');
    } else if (Math.abs(dy) <= cross && Math.abs(dx) >= travel) {
      if (owner === 'month') send('month', -Math.sign(dx));
      if (owner === 'home') send('page', dx < 0);
      if (owner === 'apps') send('more', -Math.sign(dx));
    }
  });
  root.addEventListener('click', e => {
    if (suppress && e.detail) e.stopImmediatePropagation();
    suppress = false;
  }, true);
  document.addEventListener('keydown', e => { if (e.key === 'Escape' && !s.confirm && !game?.active) { if (app() && !s.panel) app().leave(); else send('back'); } });

  if (legacy) return;
  window.mediaStudy = media;
  window.caroStudy = caro;
  const events = {
    Accept: () => respond(true), Refuse: () => respond(false),
    Expire: () => { now += s.requestMs; event('tick'); },
    Disconnect: () => event('network', { wifi: 'offline', online: false, saved: 'Studio' }),
    Recover: () => {
      event('network', network);
      event('clock', { data: clock });
      event('weather', { data: weather });
      s.months = months();
      s.forecast = forecast;
      event('operation', { value: null });
    },
    'Scan results': networks, Canceled: () => report('canceled'),
    Joined: () => report('success', { ssid: s.setup.ssid, joined: true, saved: true }),
    'Wake / PLAY': () => {
      caro?.close(); // A conversation needs the display.
      game?.hide();
      event('turn', { session: s.session + 1, turn: 1, phase: 'listening' });
      if (M.active(s)) s.panel = s.appsOpen = false;
    },
    Idle: () => event('terminal', { session: s.session, turn: s.turn, phase: 'idle' }),
  };
  function add(group, label, onclick) {
    document.getElementById(group).append(DS.el('button', { type: 'button', text: label, onclick }));
  }
  for (const name of scenes) add('scenes', name, () => scene(name));
  for (const [label, fn] of Object.entries(events)) add('events', label, () => { fn(); render(); });
  if (media) {
    for (const [label, report] of [['Media buffering', 'buffering'], ['Media END', 'ended'],
      ['Media error', 'error'], ['Media offline', 'offline'], ['Media available', 'playing']]) {
      add('events', label, () => media.simulate(report));
    }
    add('events', 'Media still watching', () => media.mock.askStillWatching());
  }
  if (caro) for (const name of ['new', 'yours', 'thinking', 'won', 'lost', 'failed']) add('events', 'Caro ' + name, () => caro.mock.scene(name));
  if (game) {
    for (const [label, fn] of [['Game available', () => setGame(true)], ['Game gone', () => setGame(false)],
      ...NNGameScreen.FAILURES.map((reason) => ['Game refuses: ' + reason, () => { refusal = reason; }]),
      ['Game opens again', () => { refusal = null; }], ['Game stops', () => game.failed('stopped')]]) add('events', label, () => { fn(); render(); });
  }
  const initial = new URLSearchParams(location.search).get('scene');
  scene(scenes.includes(initial) ? initial : 'Home');
})();
