/* The report controls stand in for the firmware. No network, audio or persistence. */
(function () {
  const M = Chatbot,
    root = document.getElementById('panel');
  const locale = DS.locale();
  const clock = {
    state: 'valid',
    local: '2026-12-30',
    time: '09:41',
    lunar: { date: '2026-12-30', day: 22, month: 11, year: 2026 },
  };
  const weather = {
    state: 'fresh',
    day: clock.local,
    sky: 'partly',
    current: 21.5,
    low: 18,
    high: 26,
    updated: '08:55',
  };
  const network = { wifi: 'connected', online: true, ssid: 'Studio', saved: 'Studio' };
  const networks = [
    { ssid: 'Studio', bars: 4, secured: true },
    { ssid: 'Guest', bars: 3, secured: false },
    { ssid: 'Demo Lab', bars: 2, secured: true },
    { ssid: 'Long-network-name-on-floor-00001', bars: 1, secured: true },
  ];
  const setupScenes = [
    'First setup', 'Scanning', 'Networks', 'Empty scan', 'Other network', 'Hidden password',
    'Password entry', 'Advanced', 'Save server', 'Server error', 'Joining', 'Saving network',
    'Password', 'Timeout', 'Storage error', 'Success', 'Canceling',
  ];
  const scenes = [
    'Home',
    'Syncing',
    'Unavailable',
    'Stale',
    'Midnight',
    'Leap month',
    'Outage',
    'Reconnect',
    'Assistant offline',
    'Chat',
    'Listening',
    'Thinking',
    'Speaking',
    'Stopping',
    'Stop error',
    'Interrupted',
    'Fatal',
    'Long transcript',
    'Settings',
    'Loading settings',
    'No network',
    'Saving',
    'Refused',
    'Long values',
    'Confirmation',
    ...setupScenes,
    'Activation',
    'Upgrade',
  ];
  const study = window.chatStudy;
  let now = 0;
  const send = (type, data = {}) => study.event(type, data, now);
  const { render, send: dispatch } = study;
  function report(phase, extra = {}) {
    send('setup', { id: study.state.setup.id, phase, ...extra });
  }
  function ready(results = networks) {
    report('networks', { networks: results, serverUrl: study.state.serverUrl || 'wss://server.example/ws' });
  }
  function response(ok) {
    if (study.state.stop) send('stopResult', { id: study.state.stop.id, ok });
    for (const [key, p] of Object.entries(study.state.pending)) send('saved', { key, id: p.id, ok });
  }
  const turn = (phase) =>
    send('turn', { session: study.state.session || 1, turn: M.active(study.state) ? study.state.turn : study.state.turn + 1, phase });
  const end = (phase) => send('terminal', { session: study.state.session, turn: study.state.turn, phase });
  function message(id, role, text, final = false) {
    send('message', {
      session: study.state.session,
      turn: study.state.turn,
      id,
      rev: (study.state.lines.find((l) => l.id === id)?.rev || 0) + 1,
      role,
      text,
      final,
    });
  }
  function scene(name) {
    now = performance.now();
    study.init();
    document.documentElement.lang = locale;
    send('network', network);
    if (name !== 'Syncing') {
      send('clock', { data: clock });
      send('weather', { data: weather });
    }
    if (name !== 'Loading settings') {
      send('report', { key: 'volume', value: 45, range: [0, 100, 5] });
      send('report', { key: 'locale', value: locale });
      send('metadata', { model: 'ESP32-S31-Korvo-1', version: '1.0.0' });
    }
    if (name === 'Unavailable') {
      send('clock', { data: { state: 'noTime' } });
      send('weather', { data: { state: 'noWeather' } });
    }
    if (name === 'Stale' || name === 'Midnight') send('weather', { data: { ...weather, state: 'stale' } });
    if (name === 'Midnight') send('clock', { data: { ...clock, time: '00:00', local: '2026-12-31' } });
    if (name === 'Leap month')
      send('clock', { data: { ...clock, lunar: { ...clock.lunar, month: 12, day: 29, year: 2030, leap: true } } });
    if (name === 'Outage' || name === 'Reconnect')
      send('network', { wifi: name === 'Outage' ? 'offline' : 'reconnecting', saved: 'Studio', online: false });
    if (name === 'Assistant offline') send('network', { ...network, online: false });
    if (['Activation', 'Upgrade'].includes(name)) send('operation', { value: name.toLowerCase() });
    if (name === 'Chat') send('nav', { route: 'chat' });
    if (
      [
        'Listening',
        'Thinking',
        'Speaking',
        'Stopping',
        'Stop error',
        'Interrupted',
        'Fatal',
        'Long transcript',
      ].includes(name)
    ) {
      turn('listening');
      message(
        1,
        'you',
        DS.L({ en: 'What is the weather like today?', vi: 'Thời tiết hôm nay thế nào?' }),
        name !== 'Listening',
      );
      if (name !== 'Listening') turn('thinking');
      if (!['Listening', 'Thinking'].includes(name)) {
        turn('speaking');
        message(
          2,
          'assistant',
          DS.L({ en: 'Partly cloudy with a high of 26 degrees.', vi: 'Có mây rải rác, nhiệt độ cao nhất 26 độ.' }),
        );
      }
      if (name === 'Stopping' || name === 'Stop error') send('interrupt');
      if (name === 'Stop error') response(false);
      if (name === 'Interrupted') end('retryVoice');
      if (name === 'Fatal') end('fatal');
      if (name === 'Long transcript')
        for (let id = 3; id <= 15; id++)
          message(
            id,
            id % 2 ? 'you' : 'assistant',
            DS.L({ en: 'Hello ', vi: 'Xin chào ' }) + 'word'.repeat(80),
            id !== 15,
          );
    }
    if (
      ['Settings', 'Loading settings', 'No network', 'Saving', 'Refused', 'Long values', 'Confirmation'].includes(
        name,
      )
    ) {
      send('nav', { route: 'settings' });
      if (name === 'No network') {
        send('network', { wifi: 'offline', online: false });
        send('metadata');
      }
      if (name === 'Saving' || name === 'Refused') send('save', { key: 'volume', value: 75 });
      if (name === 'Refused') response(false);
      if (name === 'Long values') {
        send('network', { wifi: 'offline', online: false, saved: 'Demo-Conference-Room-Floor-005' });
        send('metadata', { model: 'Korvo', version: 'development-build-'.repeat(8) });
      }
      if (name === 'Confirmation') send('ask');
    }
    if (setupScenes.includes(name)) {
      if (name === 'First setup') {
        send('network', { wifi: 'offline', online: false });
        send('first');
      } else {
        send('nav', { route: 'settings' });
        send('ask');
        send('confirm');
      }
      if (name !== 'Scanning') ready(name === 'Empty scan' ? [] : networks);
      if (name === 'Canceling') send('cancel');
      if (['Other network', 'Hidden password'].includes(name)) {
        send('other');
        if (name === 'Hidden password') send('submit', { value: 'Lab' });
      }
      if (['Advanced', 'Save server', 'Server error'].includes(name)) {
        send('advanced');
        if (name !== 'Advanced') send('submit', { value: 'wss://server.example/chat' });
        if (name === 'Server error') report('failed');
      }
      if (['Password entry', 'Joining', 'Saving network', 'Password', 'Timeout', 'Storage error', 'Success'].includes(name)) {
        send('pick', { index: 0 });
        if (name !== 'Password entry') {
          send('submit', { hasPassword: true });
          send('network', { wifi: 'offline', online: false, saved: 'Studio' });
        }
        if (['Saving network', 'Success', 'Storage error'].includes(name)) report('writing', { progress: 0.7 });
        if (name === 'Success') report('success', { ssid: 'Studio', saved: true, joined: true });
        if (['Password', 'Timeout', 'Storage error'].includes(name))
          report('failed', { reason: name === 'Storage error' ? 'saveFault' : name.toLowerCase() });
      }
    }
    render();
  }
  const events = {
    'Wake / PLAY': () => turn('connecting'),
    Listen: () => turn('listening'),
    Think: () => turn('thinking'),
    Speak: () => turn('speaking'),
    Partial: () => message(study.state.lastMessage + 1, 'you', 'Hi'),
    Final: () => message(study.state.lastMessage || 1, 'you', 'Hi ESP', true),
    Idle: () => end('idle'),
    'Turn failed': () => end('retryVoice'),
    SET: () => send('ask'),
    'VOL +': () => send('report', { key: 'volume', value: Math.min(study.state.max, study.state.volume + study.state.step) }),
    Accept: () => response(true),
    Refuse: () => response(false),
    'Expire request': () => {
      now += study.state.requestMs;
      send('tick');
    },
    'Scan results': () => ready(),
    'Server saved': () => report('urlSaved', { serverUrl: study.state.setup.desiredUrl }),
    'Wrong password': () => report('failed', { reason: 'password' }),
    Joining: () => report('joining'),
    Saving: () => report('writing'),
    Joined: () => report('success', { joined: true, saved: true, ssid: study.state.setup.ssid }),
    'Setup timeout': () => report('failed', { reason: 'timeout' }),
    Canceled: () => report('canceled'),
    'Link lost': () => send('network', { wifi: 'offline', online: false, saved: 'Studio' }),
    Recover: () => send('network', network),
    Upgrade: () => send('operation', { value: 'upgrade' }),
    Done: () => send('operation', { value: null }),
    'Fresh weather': () => send('weather', { data: weather }),
    'Idle deadline': () => {
      now += study.state.idleMs;
      send('tick');
    },
  };
  for (const sky of ['clear', 'partly', 'cloudy', 'rain', 'storm', 'fog', 'snow', 'unknown'])
    events[sky] = () => send('weather', { data: { ...weather, sky } });
  function add(host, label, action) {
    const b = DS.el('button', { type: 'button', text: label });
    b.onclick = action;
    document.getElementById(host).append(b);
  }
  for (const label of scenes) add('scenes', label, () => scene(label));
  for (const [label, fn] of Object.entries(events))
    add('events', label, () => {
      now = performance.now();
      fn();
      render();
    });
  window.chatDemo = {
    scene,
    dispatch,
    get state() {
      return study.state;
    },
  };
  DS.onChange(render);
  const requested = new URLSearchParams(location.search).get('scene');
  scene(scenes.includes(requested) ? requested : 'Home');
  setInterval(() => {
    now = performance.now();
    const old = study.state;
    send('tick');
    if (old.route !== study.state.route || old.stop !== study.state.stop || old.pending !== study.state.pending) render();
  }, 250);
})();
