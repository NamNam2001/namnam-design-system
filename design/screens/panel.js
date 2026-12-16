/*
 * The composed panel (design/screens/*.spec.md): Home, Alarms, Area (level 2), Devices and Settings in the AppShell
 * (RFC 005) with the NavRail (RFC 010). A screen only composes widgets and modules and lays them out (PLAYBOOK §3.2):
 * the alarms and the connection are the AppShell's, and the mock transport owns reported and desired values.
 *
 * Areas, devices and readings follow the panel data contract (design/contracts/).
 * The panel clock is a fake one, moved by the simulation buttons, so every timed branch can be tested.
 */
(function () {
  'use strict';
  const { el } = DS;
  const START = new Date(2026, 10, 16, 14, 30).getTime();
  const IDLE_HOME = 5 * 60 * 1000; // home spec: back to Home after 5 minutes without a touch (proposal)
  const L = (copy) => DS.L(copy);

  // ------------------------------------------------------------------ persisted specimen settings and data
  const STORE = 'ds.panel';
  let sim = { clock: START, log: [], route: { screen: 'home', area: null }, homeData: 'loaded', outcome: 'ack',
    lastTouch: START, on: {}, confirmed: {}, version: '1.2.0', brightness: 70 };
  try {
    const saved = JSON.parse(sessionStorage.getItem(STORE));
    if (saved && Array.isArray(saved.log)) sim = { ...sim, ...saved };
  } catch { /* a new tab */ }
  const save = () => { try { sessionStorage.setItem(STORE, JSON.stringify(sim)); } catch { /* no storage */ } };
  const now = () => new Date(sim.clock);
  const hm = (at) => new Intl.DateTimeFormat(NN.locale(), { hour: '2-digit', minute: '2-digit', hourCycle: 'h23' }).format(at);

  let shell = null;
  let dom = {};
  let view = null;

  function shellEvent(event) {
    if (event.type === 'availability') return { type: 'link', up: event.available, at: event.at };
    if (event.type !== 'alarm') return event;
    const { kind, id, at, areaId, deviceId, level, title, body, source, status, icon } = event;
    if (kind === 'info') return { type: kind, title: L(title), icon, at };
    if (kind !== 'raise') return { type: kind, id, at };
    return { type: kind, id, at, areaId, deviceId, level, title: L(title), body: L(body), source: L(source), statusText: L(status) };
  }

  const transport = NNMockTransport.create({ now, log: sim.log, on: sim.on, confirmed: sim.confirmed, receive(event) {
    if (event.type === 'alarm' || event.type === 'tick' || (event.type === 'availability' && !event.deviceId)) {
      shell.dispatch(shellEvent(event));
      return;
    }
    save();
    renderHome(false);
    if (sim.route.screen === 'area') renderArea(false);
    renderDevices();
  } });
  const areas = transport.snapshot.areas;
  const areaById = (id) => areas.find((area) => area.id === id);
  const send = (entry) => transport.simulate(entry);

  // ------------------------------------------------------------------ derived state
  const RANK = { critical: 0, warning: 1, offline: 2, ok: 3 };
  const plural = (key, n) => NN.t(`${key}.${new Intl.PluralRules(NN.locale()).select(n) === 'one' ? 'one' : 'other'}`, { n: NN.num(n, 0) });
  const activeAlarms = () => (view ? view.alarmState.alarms.filter((a) => a.active) : []);
  const locked = () => !!(view && view.connection.locked);
  const offlineText = () => (view.connection.phase === 'offline' ? NN.t('connection.offlineSince', { time: hm(view.connection.downAt) }) : NN.t('connection.reconnecting'));

  function areaStatus(area) {
    if (locked()) return { status: 'offline', text: offlineText() };
    const mine = activeAlarms().filter((alarm) => alarm.areaId === area.id);
    if (!mine.length) return { status: 'ok', text: NN.t('status.ok') };
    const critical = mine.some((a) => a.level === 'critical');
    return { status: critical ? 'critical' : 'warning', text: plural(critical ? 'area.critical' : 'area.warning', mine.length) };
  }

  function deviceAlarm(device) {
    return activeAlarms().find((alarm) => alarm.deviceId === device.id);
  }

  const units = { temperature: '°C', humidity: '%', co2: 'ppm' };
  function reading(device) {
    const [[field, value]] = Object.entries(device.reported.reading);
    return field === 'text' ? { value: L(value), unit: '' } : { value: NN.num(value, 0), unit: units[field] };
  }

  // ------------------------------------------------------------------ navigation
  /** Shows one screen. The rail marks Home for an area (one level down from Home). */
  function go(screen, area = null) {
    sim.route = { screen, area };
    save();
    shell.navigate(screen === 'area' ? 'home' : screen);
    for (const [key, node] of Object.entries(dom.views)) node.hidden = key !== screen;
    if (screen === 'home') renderHome(true); // the order changes only when Home is opened again
    if (screen === 'area') renderArea(true);
    dom.content.scrollTop = 0;
    renderClock();
  }

  // ------------------------------------------------------------------ Home
  let homeCards = new Map();
  function renderHome(resort) {
    const host = dom.views.home;
    if (sim.homeData !== 'loaded') {
      homeCards = new Map();
      if (sim.homeData === 'loading') {
        const placeholder = () => el('div', { class: 'loading-card', 'aria-busy': 'true', 'aria-label': NN.t('loading') },
          el('span', { class: 'loading-card__header' }, NN.skeleton({ shape: 'circle' })),
          NN.skeleton({ size: 'body' }), NN.skeleton({ size: 'headline' }),
          el('span', { class: 'loading-card__lines' }, NN.skeleton({ size: 'caption' })));
        host.replaceChildren(el('div', { class: 'grid' }, ...areas.map(placeholder)));
      } else if (sim.homeData === 'empty') {
        host.replaceChildren(NN.emptyState({ icon: 'domain_disabled', title: NN.t('home.empty.title'), body: NN.t('home.empty.body') }));
      } else {
        host.replaceChildren(NN.emptyState({ kind: 'error', icon: 'sync_problem', title: NN.t('home.error.title'), body: NN.t('home.error.body', { time: hm(now()) }),
          action: { label: NN.t('tryAgain'), onClick: () => { setHomeData('loading'); setTimeout(() => setHomeData('loaded'), 1200); } } }));
      }
      return;
    }
    if (!homeCards.size || !host.querySelector('.grid')) {
      homeCards = new Map(areas.map((area) => [area.id, NN.deviceCard({ icon: area.icon, title: L(area.name), control: 'chevron', onClick: () => go('area', area.id) })]));
      host.replaceChildren(el('div', { class: 'grid' }));
      resort = true;
    }
    for (const area of areas) {
      const key = area.devices.find((d) => d.id === area.primaryDeviceId);
      const { status, text } = areaStatus(area);
      homeCards.get(area.id).update({ ...reading(key), status, statusText: text });
    }
    if (resort) {
      const order = areas.map((a, i) => ({ a, i, rank: RANK[areaStatus(a).status] })).sort((x, y) => x.rank - y.rank || x.i - y.i);
      host.querySelector('.grid').replaceChildren(...order.map(({ a }) => homeCards.get(a.id)));
    }
  }

  function setHomeData(state) {
    sim.homeData = state;
    save();
    renderHome(true);
    renderClock();
  }

  // ------------------------------------------------------------------ Area (level 2)
  let areaCards = new Map();
  function renderArea(rebuild) {
    const area = areaById(sim.route.area);
    if (!area) return;
    const { status, text } = areaStatus(area);
    if (rebuild || !areaCards.size) {
      areaCards = new Map();
      for (const d of area.devices) {
        const card = NN.deviceCard({
          icon: d.icon, title: L(d.name), control: d.reported.controls ? 'toggle' : 'none',
          onToggle: (power) => transport.command(d.id, { power }, sim.outcome),
        });
        areaCards.set(d.id, card);
      }
      dom.areaTitle.textContent = L(area.name);
      dom.areaGrid.replaceChildren(...areaCards.values());
    }
    dom.areaDot.replaceWith(dom.areaDot = NN.statusDot({ status, label: text }));
    for (const d of area.devices) {
      const card = areaCards.get(d.id);
      const unavailable = locked() || !d.available;
      const offline = locked() ? offlineText() : NN.t('status.offline');
      if (d.reported.controls) {
        const { desired, state } = transport.commandView(d.id);
        const pending = !unavailable && state === 'pending';
        const error = !unavailable && (state === 'error' || state === 'timeout');
        const on = d.reported.controls.power;
        const active = pending ? desired.power ?? on : on;
        const statusText = unavailable ? offline : pending ? NN.t(active ? 'turningOn' : 'turningOff')
          : error ? NN.t(state === 'timeout' ? 'stateNoResponse' : 'stateRejected') : NN.t(on ? 'running' : 'off');
        card.update({ status: unavailable ? 'offline' : 'ok', statusText, pending, error, active, value: onWord(on) });
      } else {
        const alarm = deviceAlarm(d);
        card.update({ ...reading(d), ...(unavailable ? { status: 'offline', statusText: offline }
          : alarm ? { status: alarm.level, statusText: alarm.statusText } : { status: 'ok', statusText: NN.t('status.ok') }) });
      }
    }
  }
  const onWord = (on) => L(on ? { en: 'On', vi: 'Bật' } : { en: 'Off', vi: 'Tắt' });

  // ------------------------------------------------------------------ Alarms
  function renderAlarms() {
    const levelRank = { critical: 0, warning: 1 };
    const alarms = (view ? view.alarmState.alarms : []).slice()
      .sort((a, b) => levelRank[a.level] - levelRank[b.level] || b.raisedAt - a.raisedAt || b.seq - a.seq);
    const rows = alarms.map((a) => {
      const state = !a.active ? NN.t('waitingAck') : a.ackedAt ? NN.t('acknowledgedAt', { time: hm(a.ackedAt) }) : null;
      return NN.listItem({
        status: a.level, icon: a.level === 'critical' ? 'error' : 'warning',
        title: `${a.title} · ${a.source}`,
        subtitle: [NN.t(`level.${a.level}`), state].filter(Boolean).join(' · '),
        trailing: hm(a.raisedAt),
        interactive: !!a.areaId, onClick: a.areaId ? () => go('area', a.areaId) : undefined,
      });
    });
    dom.activeList.replaceChildren(NN.list({ header: NN.t('alarms.active'), items: rows.length ? rows : [NN.listItem({ icon: 'check_circle', title: NN.t('alarms.none') })] }));
  }

  // ------------------------------------------------------------------ Devices
  function renderDevices() {
    dom.views.devices.replaceChildren(el('h3', { class: 'view__title', text: NN.t('nav.devices') }), ...areas.map((area) => NN.list({
      header: L(area.name),
      items: area.devices.map((d) => {
        const alarm = deviceAlarm(d);
        const unavailable = locked() || !d.available;
        const r = d.reported.reading ? reading(d) : null;
        return NN.listItem({
          icon: d.icon, title: L(d.name), interactive: true, onClick: () => go('area', area.id),
          status: unavailable ? 'offline' : alarm?.level,
          subtitle: unavailable ? (locked() ? offlineText() : NN.t('status.offline')) : alarm?.statusText,
          trailing: r ? `${r.value}${r.unit ? ` ${r.unit}` : ''}` : onWord(d.reported.controls.power),
        });
      }),
    })));
  }

  // ------------------------------------------------------------------ Settings
  let update = { phase: 'idle', value: 0, timer: null };
  function renderSettings() {
    const seg = (label, options, value, onChange) => NN.segmented({ label, options, value, onChange });
    const theme = seg(NN.t('settings.theme'), [{ value: 'dark', label: NN.t('settings.theme.dark') }, { value: 'light', label: NN.t('settings.theme.light') }], DS.theme(), (v) => DS.set('theme', v));
    const language = seg(NN.t('settings.language'), [{ value: 'en', label: NN.t('lang.en') }, { value: 'vi', label: NN.t('lang.vi') }], DS.locale(), (v) => DS.setLocale(v));
    const c = view ? view.connection : { phase: 'online' };
    const controller = c.phase === 'online' || c.phase === 'lost' ? { trailing: NN.t('connection.online') }
      : { status: c.phase === 'offline' ? 'warning' : undefined, trailing: c.phase === 'offline' ? NN.t('connection.offline') : NN.t('connection.reconnecting') };
    const updateBlock = el('div', { class: 'update' });
    renderUpdate(updateBlock);
    dom.views.settings.replaceChildren(
      el('h3', { class: 'view__title', text: NN.t('nav.settings') }),
      NN.list({ header: NN.t('settings.display'), items: [
        NN.listItem({ icon: 'contrast', title: NN.t('settings.theme'), trailing: theme }),
        NN.listItem({ icon: 'translate', title: NN.t('settings.language'), trailing: language }),
      ] }),
      brightnessGroup(),
      NN.list({ header: NN.t('settings.network'), items: [
        NN.listItem({ icon: 'wifi', title: NN.t('settings.wifi'), trailing: 'Office-5G' }),
        NN.listItem({ icon: 'hub', title: NN.t('settings.controller'), ...controller }),
      ] }),
      NN.list({ header: NN.t('settings.system'), items: [
        NN.listItem({ icon: 'info', title: NN.t('settings.version'), trailing: sim.version }),
        NN.listItem({ icon: 'system_update', title: NN.t('settings.update'),
          subtitle: sim.version === '1.2.0' ? NN.t('settings.updateAvailable', { v: '1.3.0' }) : NN.t('settings.upToDate'),
          trailing: sim.version === '1.2.0' ? NN.badge({ text: L({ en: 'New', vi: 'Mới' }), tone: 'accent' }) : undefined }),
      ] }),
      updateBlock);
  }

  /** The brightness: a visible label and value over the slider (the slider's own label is for screen readers). */
  function brightnessGroup() {
    const percent = (v) => new Intl.NumberFormat(NN.locale(), { style: 'percent', maximumFractionDigits: 0 }).format(v / 100);
    const value = el('span', { class: 'setting__value', text: percent(sim.brightness) });
    const slider = NN.slider({ label: NN.t('settings.brightness'), value: sim.brightness, unit: '%',
      onInput: (v) => { value.textContent = percent(v); }, onChange: (v) => { sim.brightness = v; save(); } });
    return el('div', { class: 'setting' }, el('div', { class: 'setting__head' }, el('span', { text: NN.t('settings.brightness') }), value), slider);
  }

  function renderUpdate(host) {
    if (sim.version !== '1.2.0') { host.replaceChildren(); return; }
    if (update.phase === 'idle') {
      host.replaceChildren(NN.button({ variant: 'secondary', icon: 'download', label: NN.t('settings.install'), onClick: () => startUpdate(host) }));
    } else if (update.phase === 'running' || update.phase === 'error') {
      const bar = NN.progress({ label: NN.t('settings.downloading'), value: update.value, status: update.phase === 'error' ? 'error' : undefined,
        valueText: update.phase === 'error' ? NN.t('settings.updateFailed') : undefined });
      host.replaceChildren(bar, update.phase === 'error' ? NN.button({ variant: 'secondary', icon: 'refresh', label: NN.t('tryAgain'), onClick: () => startUpdate(host) }) : '');
    }
  }

  function startUpdate(host) {
    clearInterval(update.timer);
    update = { phase: 'running', value: 0, timer: null };
    const fails = sim.outcome !== 'ack' || locked();
    renderUpdate(host);
    update.timer = setInterval(() => {
      update.value = Math.min(1, update.value + 0.2);
      if (fails && update.value >= 0.4) { clearInterval(update.timer); update.phase = 'error'; renderUpdate(host); return; }
      if (update.value >= 1) { clearInterval(update.timer); update = { phase: 'idle', value: 0, timer: null }; sim.version = '1.3.0'; save(); renderSettings(); return; }
      host.querySelector('.nn-progress').set({ value: update.value });
    }, 250);
  }

  // ------------------------------------------------------------------ simulation controls
  function renderSim() {
    const btn = (label, onClick) => NN.button({ variant: 'secondary', size: 'sm', label, onClick });
    const row = (label, ...parts) => el('div', { class: 'sim__row' }, el('span', { class: 'sim__label', text: label }), ...parts);
    const advance = (ms) => () => { sim.clock += ms; send({ type: 'tick', at: sim.clock }); };
    document.getElementById('sim').replaceChildren(
      row('Alarms', btn('Raise temperature (critical)', () => send({ type: 'raise', key: 'temperature', at: sim.clock })), btn('Clear temperature', () => send({ type: 'clear', key: 'temperature', at: sim.clock })),
        btn('Raise humidity', () => send({ type: 'raise', key: 'humidity', at: sim.clock })), btn('Clear humidity', () => send({ type: 'clear', key: 'humidity', at: sim.clock })),
        btn('Raise filter', () => send({ type: 'raise', key: 'filter', at: sim.clock })), btn('Clear filter', () => send({ type: 'clear', key: 'filter', at: sim.clock }))),
      row('Link to the controller', btn('Link down', () => send({ type: 'link', up: false, at: sim.clock })), btn('Link up', () => send({ type: 'link', up: true, at: sim.clock }))),
      row('Panel clock', btn('+5 s', advance(5000)), btn('+30 s', advance(30000)), btn('+5 min', advance(IDLE_HOME))),
      row('Home configuration', NN.choice('home', [['loaded', 'Loaded'], ['loading', 'Loading'], ['empty', 'Empty'], ['error', 'Error']], sim.homeData, setHomeData)),
      row('Command outcome', NN.choice('outcome', [['ack', 'Ack'], ['error', 'Error'], ['timeout', 'Timeout']], sim.outcome, (v) => { sim.outcome = v; save(); })),
      row('Reset', btn('Reset everything', () => { clearInterval(update.timer); try { sessionStorage.removeItem(STORE); } catch { /* no storage */ } location.reload(); })));
  }

  function renderClock() {
    const hms = new Intl.DateTimeFormat(NN.locale(), { hour: '2-digit', minute: '2-digit', second: '2-digit', hourCycle: 'h23' }).format(now());
    const idle = Math.round((sim.clock - sim.lastTouch) / 1000);
    document.getElementById('clock').textContent = `Panel clock: ${hms} · screen: ${sim.route.screen}${sim.route.area ? ` (${sim.route.area})` : ''} · ${idle} s since the last touch (Home after ${IDLE_HOME / 60000} min)`;
  }

  // ------------------------------------------------------------------ frame
  function renderFrame() {
    dom = {
      bar: el('div', { id: 'bar-slot' }),
      rail: el('div', { id: 'rail-slot', style: 'display:contents' }),
      banner: el('div', { id: 'banner-slot' }),
      overlay: el('div', { class: 'ds-stage ds-stage--cover', id: 'overlay', hidden: '' }),
      toasts: el('div', { class: 'toast-layer', id: 'toasts' }),
      activeList: el('div', { id: 'active-alarms' }),
      history: el('div', { id: 'history' }),
      areaTitle: el('h3', { class: 'view__title' }),
      areaDot: el('span'),
      areaGrid: el('div', { class: 'grid' }),
    };
    const head = el('div', { class: 'view__head' },
      NN.button({ variant: 'ghost', icon: 'arrow_back', label: NN.t('back'), onClick: () => go('home') }), dom.areaTitle, dom.areaDot);
    dom.views = {
      home: el('div', { class: 'view', 'data-view': 'home' }),
      area: el('div', { class: 'view', 'data-view': 'area' }, head, dom.areaGrid),
      alarms: el('div', { class: 'view', 'data-view': 'alarms' }, el('h3', { class: 'view__title', text: NN.t('nav.alarms') }), dom.activeList, dom.history),
      devices: el('div', { class: 'view', 'data-view': 'devices' }),
      settings: el('div', { class: 'view', 'data-view': 'settings' }),
    };
    dom.content = el('div', { class: 'app__content' }, dom.banner, ...Object.values(dom.views));
    const frame = document.getElementById('frame');
    frame.replaceChildren(el('div', { class: 'screen' }, dom.bar, el('div', { class: 'app' }, dom.rail, dom.content)), dom.overlay, dom.toasts);
    // Any touch on the panel restarts the idle timer.
    frame.onpointerdown = () => { sim.lastTouch = sim.clock; save(); };
  }

  function render() {
    clearInterval(update.timer);
    update = { phase: 'idle', value: 0, timer: null };
    renderSim();
    renderFrame();
    homeCards = new Map();
    shell = NN.appShell({
      statusBar: dom.bar, bannerSlot: dom.banner, overlay: dom.overlay, toastHost: dom.toasts, history: dom.history, now,
      onOpenAlarms: () => go('alarms'),
      nav: {
        slot: dom.rail, current: 'home', onSelect: (id) => go(id), onReselect: (id) => go(id),
        items: [
          { id: 'home', icon: 'home', label: NN.t('nav.home') },
          { id: 'alarms', icon: 'notifications', label: NN.t('nav.alarms') },
          { id: 'devices', icon: 'devices', label: NN.t('nav.devices') },
          { id: 'settings', icon: 'settings', label: NN.t('nav.settings') },
        ],
      },
      onChange: (v, event) => {
        view = v;
        transport.setControllerLocked(v.connection.locked);
        if (event && event.type === 'acknowledge') transport.noteAcknowledgment(event.id, +event.at);
        if (event && event.type === 'tick' && sim.route.screen !== 'home' && sim.clock - sim.lastTouch >= IDLE_HOME) { save(); go('home'); }
        save();
        renderHome(false);
        if (sim.route.screen === 'area') renderArea(false);
        renderAlarms();
        renderDevices();
        if (!event || event.type === 'link' || event.type === 'tick') renderSettings();
        renderClock();
      },
    });
    view = shell.replay(transport.history().map(shellEvent));
    go(sim.route.screen, sim.route.area);
  }

  DS.onChange(render);
  render();
})();
