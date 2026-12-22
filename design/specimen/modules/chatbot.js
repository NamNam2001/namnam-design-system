/* Pure display adapter for T4/T6/T7. No controller P1 commands. */
(function () {
  const active = (s) => ['connecting', 'listening', 'thinking', 'speaking'].includes(s.phase);
  const available = (s) => s.wifi === 'connected' && s.online;
  const canStop = (s) => active(s) && s.phase !== 'connecting' && !s.operation;
  const canCancel = (s) =>
    s.route === 'setup' &&
    !s.first &&
    ['networks', 'failed'].includes(s.setup.phase) &&
    !s.operation;
  const locked = (s) => !!(s.operation || s.confirm || active(s) || s.route === 'setup');
  const idle = (s) => s.route === 'chat' && s.phase === 'idle' && available(s) && !locked(s);
  const voice = (s) => s.operation || (s.phase === 'fatal' ? 'fatal' : !available(s) ? 'unreachable' : s.phase);
  const utf8 = new TextEncoder();
  function clean(text) {
    const plain = text
      .normalize('NFC')
      .replace(
        /[^\x20-\x7e\n\u00c0-\u00c3\u00c8-\u00ca\u00cc\u00cd\u00d2-\u00d5\u00d9\u00da\u00dd\u00e0-\u00e3\u00e8-\u00ea\u00ec\u00ed\u00f2-\u00f5\u00f9\u00fa\u00fd\u0102\u0103\u0110\u0111\u0128\u0129\u0168\u0169\u01a0\u01a1\u01af\u01b0\u1ea0-\u1ef9°·…–—×−‘’“”]/gu,
        '?',
      );
    const bytes = utf8.encode(plain);
    if (bytes.length <= 384) return plain;
    let end = 381;
    while ((bytes[end] & 192) === 128) end--;
    return new TextDecoder().decode(bytes.subarray(0, end)) + '...';
  }
  function init(locale = 'en', idleMs = 60000, requestMs = 5000) {
    return {
      route: 'home',
      wifi: 'offline',
      online: false,
      phase: 'idle',
      session: 0,
      turn: 0,
      closed: 0,
      lines: [],
      lastMessage: 0,
      clock: { state: 'syncing' },
      weather: { state: 'loadingWeather' },
      locale,
      volume: null,
      min: 0,
      max: 100,
      step: 1,
      metadata: false,
      languageReady: false,
      pending: {},
      seq: 0,
      idleMs,
      requestMs,
      last: 0,
      setup: {},
      first: false,
    };
  }
  function request(s, command, data = s.setup) {
    const phase = { scan: 'scanning', connect: 'joining', setServerUrl: 'saving', cancel: 'teardown' }[command];
    s.setup = { ...data, command, phase, id: ++s.seq, progress: null };
  }
  function begin(s) {
    s.route = 'setup';
    s.confirm = false;
    request(s, 'scan', { networks: [] });
  }
  function setupReport(s, e) {
    const a = s.setup;
    if (s.route !== 'setup' || !a.id || a.id !== e.id) return;
    if (e.phase === 'failed') {
      s.setup = { ...a, id: 0, phase: 'failed', reason: e.reason || 'failure' };
    } else if (a.phase === 'teardown' && e.phase === 'canceled') {
      s.route = s.origin;
      s.setup = {};
    } else if (a.phase === 'scanning' && e.phase === 'networks') {
      if (!Array.isArray(e.networks) || e.networks.length > 16 ||
          e.networks.some(n => !n.ssid || utf8.encode(n.ssid).length > 32 || ![1, 2, 3, 4].includes(n.bars))) return;
      s.setup = { phase: 'networks', networks: e.networks };
      if (e.serverUrl && utf8.encode(e.serverUrl).length <= 255) s.serverUrl = e.serverUrl;
    } else if (a.phase === 'saving' && e.phase === 'urlSaved' && e.serverUrl && utf8.encode(e.serverUrl).length <= 255) {
      s.serverUrl = e.serverUrl;
      s.setup = { phase: 'networks', networks: a.networks };
    } else if (['joining', 'writing'].includes(a.phase)) {
      if (e.phase === 'writing' || (a.phase === 'joining' && e.phase === 'joining'))
        s.setup = { ...a, phase: e.phase, progress: e.progress };
      if (e.phase === 'success' && e.joined && e.saved && e.ssid === a.ssid) {
        s.setup = { phase: 'success' };
        s.ssid = s.saved = e.ssid;
        s.wifi = 'connected';
        s.online = false;
      }
    }
  }
  function setupInput(s, e) {
    if (s.route !== 'setup' || s.operation) return;
    const a = s.setup;
    if (a.phase === 'networks') {
      if (e.type === 'refresh') request(s, 'scan');
      if (e.type === 'other') s.setup = { ...a, phase: 'name' };
      if (e.type === 'advanced') s.setup = { ...a, phase: 'server' };
      if (e.type === 'pick' && a.networks[e.index]) {
        const { ssid, secured } = a.networks[e.index];
        s.setup = { ...a, phase: 'secret', ssid, secured };
        if (!secured) request(s, 'connect');
      }
    } else if (e.type === 'discard' && ['name', 'secret', 'server', 'failed'].includes(a.phase)) {
      s.setup = { phase: 'networks', networks: a.networks };
    } else if (e.type === 'submit') {
      if (a.phase === 'name' && e.value && utf8.encode(e.value).length <= 32)
        s.setup = { ...a, phase: 'secret', ssid: e.value, secured: false };
      if (a.phase === 'secret' && (e.hasPassword || !a.secured))
        request(s, 'connect', { ...a, secured: !!e.hasPassword });
      if (a.phase === 'server' && e.value && utf8.encode(e.value).length <= 255)
        request(s, 'setServerUrl', { ...a, desiredUrl: e.value });
    } else if (e.type === 'retry' && a.phase === 'failed') {
      if (a.command === 'connect' && (a.secured || a.reason === 'password'))
        s.setup = { ...a, phase: 'secret' };
      else if (a.command === 'setServerUrl') s.setup = { phase: 'server', networks: a.networks };
      else request(s, a.command);
    }
  }
  function finish(s, phase) {
    s.closed = s.turn;
    s.phase = phase;
    s.stop = null;
    s.stopError = false;
    s.lines = s.lines.map((l) => (l.final ? l : { ...l, incomplete: true }));
  }
  function reduce(state, e, now) {
    const s = { ...state };
    switch (e.type) {
      case 'clock':
        s.clock = e.data;
        break;
      case 'weather':
        s.weather = e.data;
        break;
      case 'network':
        Object.assign(s, { wifi: e.wifi, online: e.online, ssid: e.ssid, saved: e.saved });
        if (!available(s) && active(s)) finish(s, 'idle');
        break;
      case 'operation':
        s.operation = e.value;
        if (e.value) s.confirm = false;
        break;
      case 'nav':
        if (!locked(s) && ['home', 'chat', 'settings'].includes(e.route)) s.route = e.route;
        else if (e.route === 'settings' && canCancel(s))
          request(s, 'cancel');
        break;
      case 'turn':
        if (s.route === 'setup' || s.operation || !available(s) || e.session < s.session) break;
        if (e.session > s.session) {
          finish(s, 'idle');
          Object.assign(s, { session: e.session, lines: [], closed: 0, lastMessage: 0, turn: 0 });
        }
        if (e.turn <= s.closed || e.turn < s.turn) break;
        if (e.turn > s.turn) finish(s, 'idle');
        s.turn = e.turn;
        s.route = 'chat';
        s.confirm = false;
        s.phase = e.phase;
        break;
      case 'terminal':
        if (
          e.session === s.session &&
          e.turn === s.turn &&
          (active(s) || e.phase === 'idle' || e.phase === 'fatal')
        )
          finish(s, e.phase);
        break;
      case 'message': {
        if (!active(s) || e.session !== s.session || e.turn !== s.turn) break;
        const old = s.lines.find((l) => l.id === e.id);
        if (old ? old.final || old.incomplete || old.role !== e.role || old.rev >= e.rev : e.id <= s.lastMessage)
          break;
        const m = { id: e.id, rev: e.rev, role: e.role, final: e.final, text: clean(e.text) };
        s.lines = old ? s.lines.map((l) => (l === old ? m : l)) : [...s.lines, m].slice(-12);
        s.lastMessage = Math.max(s.lastMessage, e.id);
        break;
      }
      case 'interrupt':
        if (canStop(s) && !s.stop) {
          s.stop = { id: ++s.seq, at: now };
          s.stopError = false;
        }
        break;
      case 'stopResult':
        if (s.stop && e.id === s.stop.id) {
          if (e.ok) finish(s, 'idle');
          else {
            s.stop = null;
            s.stopError = true;
          }
        }
        break;
      case 'metadata':
        s.metadata = true;
        s.model = e.model;
        s.version = e.version;
        break;
      case 'report':
        s[e.key] = e.value;
        if (e.key === 'locale') s.languageReady = true;
        else if (e.range) [s.min, s.max, s.step] = e.range;
        if (s.pending[e.key]?.value === e.value) {
          s.pending = { ...s.pending };
          delete s.pending[e.key];
        }
        break;
      case 'save':
        if (
          s.route !== 'settings' ||
          locked(s) ||
          s.pending[e.key] ||
          s[e.key] === e.value ||
          (e.key === 'volume' ? s.volume == null || e.value < s.min || e.value > s.max : !s.languageReady)
        )
          break;
        s.pending = { ...s.pending, [e.key]: { id: ++s.seq, at: now, value: e.value } };
        s.saveError = false;
        break;
      case 'saved': {
        const p = s.pending[e.key];
        if (!p || p.id !== e.id) break;
        s.pending = { ...s.pending };
        delete s.pending[e.key];
        if (e.ok) s[e.key] = e.value ?? p.value;
        else s.saveError = true;
        break;
      }
      case 'ask':
        if (s.operation || s.confirm) break;
        if (s.panel) {
          s.panel = false;
          if (s.route === 'setup') break;
          s.appsOpen = false;
          s.confirm = true;
        } else if (!locked(s)) s.confirm = true;
        break;
      case 'decline':
        s.confirm = false;
        break;
      case 'confirm':
        if (s.confirm && !s.operation) {
          s.origin = s.route;
          s.first = false;
          begin(s);
        }
        break;
      case 'first':
        if (s.route !== 'setup' && !s.operation) {
          finish(s, 'idle');
          s.first = true;
          begin(s);
        }
        break;
      case 'pick':
      case 'other':
      case 'advanced':
      case 'submit':
      case 'discard':
      case 'refresh':
      case 'retry':
        setupInput(s, e);
        break;
      case 'cancel':
        if (canCancel(s)) request(s, 'cancel');
        break;
      case 'setup':
        setupReport(s, e);
        break;
      case 'continue':
        if (!s.operation && s.route === 'setup' && s.setup.phase === 'success') {
          s.route = s.first ? 'home' : 'settings';
          s.setup = {};
        }
        break;
      case 'tick':
        if (s.stop && now - s.stop.at >= s.requestMs) {
          s.stop = null;
          s.stopError = true;
        }
        for (const [key, p] of Object.entries(s.pending))
          if (now - p.at >= s.requestMs) {
            s.saveError = true;
            s.pending = { ...s.pending };
            delete s.pending[key];
          }
        if (idle(s) && s.idleMs && now - s.last >= s.idleMs) s.route = 'home';
        break;
    }
    if (idle(s) && (!idle(state) || ['interact', 'nav', 'terminal'].includes(e.type))) s.last = now;
    return s;
  }
  function home(s) {
    const c = s.clock,
      w = s.weather;
    const valid = c.state === 'valid';
    const date = valid ? new Date(c.local + 'T00:00:00Z') : null;
    const range = valid && w.day === c.local;
    return {
      time: valid ? c.time : '',
      date: date ? new Intl.DateTimeFormat(s.locale, { dateStyle: 'full', timeZone: 'UTC' }).format(date) : '',
      lunar: valid && c.lunar?.date === c.local ? c.lunar : null,
      low: range ? w.low : null,
      high: range ? w.high : null,
    };
  }
  window.Chatbot = { init, reduce, active, voice, canStop, canCancel, locked, home };
})();
