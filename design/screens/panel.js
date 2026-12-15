/*
 * The composed panel (design/screens/*.spec.md): Home, Alarms, Area (level 2), Devices and Settings in the AppShell
 * (RFC 005) with the NavRail (RFC 010). A screen only composes widgets and modules and lays them out (PLAYBOOK §3.2):
 * the alarms and the connection are the AppShell's, the device commands go through NN.bindOnOff (§6.2).
 *
 * Areas, devices and readings are mock data: the data contract (§16.14) and the device domain (§18 Q4) are open.
 * The panel clock is a fake one, moved by the simulation buttons, so every timed branch can be tested.
 */
(function () {
  'use strict';
  const { el } = DS;
  const START = new Date(2026, 10, 16, 14, 30).getTime();
  const IDLE_HOME = 5 * 60 * 1000; // home spec: back to Home after 5 minutes without a touch (proposal)
  const L = (copy) => DS.L(copy);

  // ------------------------------------------------------------------ mock data (until the data contract)
  const AREAS = [
    { id: 'server-room', icon: 'dns', name: { en: 'Server room', vi: 'Phòng máy chủ' }, key: 'temp', devices: [
      { id: 'temp', icon: 'thermostat', name: { en: 'Temperature', vi: 'Nhiệt độ' }, value: 24, alarmValue: 41, unit: '°C' },
      { id: 'humidity', icon: 'humidity_percentage', name: { en: 'Humidity', vi: 'Độ ẩm' }, value: 45, unit: '%' },
      { id: 'crac', icon: 'ac_unit', name: { en: 'Precision AC', vi: 'Điều hoà chính xác' }, onoff: true, on: true },
    ] },
    { id: 'meeting-a', icon: 'groups', name: { en: 'Meeting room A', vi: 'Phòng họp A' }, key: 'humidity', devices: [
      { id: 'humidity', icon: 'humidity_percentage', name: { en: 'Humidity', vi: 'Độ ẩm' }, value: 55, alarmValue: 72, unit: '%' },
      { id: 'temp', icon: 'thermostat', name: { en: 'Temperature', vi: 'Nhiệt độ' }, value: 23, unit: '°C' },
      { id: 'ac', icon: 'ac_unit', name: { en: 'Air conditioner', vi: 'Điều hoà' }, onoff: true, on: true },
      { id: 'light', icon: 'lightbulb', name: { en: 'Ceiling light', vi: 'Đèn trần' }, onoff: true, on: false },
    ] },
    { id: 'ahu-2', icon: 'air', name: { en: 'Air handling unit 2', vi: 'Máy xử lý không khí 2' }, key: 'supply', devices: [
      { id: 'supply', icon: 'thermostat', name: { en: 'Supply air', vi: 'Gió cấp' }, value: 18, unit: '°C' },
      { id: 'filter', icon: 'filter_alt', name: { en: 'Filter', vi: 'Bộ lọc' }, text: { en: 'Clean', vi: 'Sạch' }, alarmText: { en: 'Clogged', vi: 'Bị tắc' } },
      { id: 'fan', icon: 'mode_fan', name: { en: 'Supply fan', vi: 'Quạt cấp' }, onoff: true, on: true },
    ] },
    { id: 'lobby', icon: 'door_front', name: { en: 'Lobby', vi: 'Sảnh' }, key: 'temp', devices: [
      { id: 'temp', icon: 'thermostat', name: { en: 'Temperature', vi: 'Nhiệt độ' }, value: 23, unit: '°C' },
      { id: 'light', icon: 'lightbulb', name: { en: 'Lights', vi: 'Đèn' }, onoff: true, on: true },
    ] },
    { id: 'office-3', icon: 'desk', name: { en: 'Office floor 3', vi: 'Văn phòng tầng 3' }, key: 'temp', devices: [
      { id: 'temp', icon: 'thermostat', name: { en: 'Temperature', vi: 'Nhiệt độ' }, value: 24, unit: '°C' },
      { id: 'ac', icon: 'ac_unit', name: { en: 'Air conditioner', vi: 'Điều hoà' }, onoff: true, on: false },
    ] },
    { id: 'warehouse', icon: 'warehouse', name: { en: 'Warehouse', vi: 'Kho' }, key: 'temp', devices: [
      { id: 'temp', icon: 'thermostat', name: { en: 'Temperature', vi: 'Nhiệt độ' }, value: 19, unit: '°C' },
      { id: 'fan', icon: 'mode_fan', name: { en: 'Exhaust fan', vi: 'Quạt hút' }, onoff: true, on: false },
    ] },
  ];
  const areaById = (id) => AREAS.find((a) => a.id === id);

  /* The alarm sources the simulation can raise: each points at an area and a device in it. */
  const SOURCES = {
    temperature: { id: 'server-room.temp-high', level: 'critical', area: 'server-room', device: 'temp',
      title: () => L({ en: 'High temperature', vi: 'Nhiệt độ cao' }),
      body: () => L({ en: `Server room is at ${NN.num(41, 0)} °C, above its ${NN.num(35, 0)} °C limit. Check the precision AC.`, vi: `Phòng máy chủ đang ở ${NN.num(41, 0)} °C, vượt ngưỡng ${NN.num(35, 0)} °C. Kiểm tra điều hoà chính xác.` }),
      status: () => L({ en: `Above the ${NN.num(35, 0)} °C limit`, vi: `Vượt ngưỡng ${NN.num(35, 0)} °C` }) },
    humidity: { id: 'meeting-a.humidity-high', level: 'warning', area: 'meeting-a', device: 'humidity',
      title: () => L({ en: 'High humidity', vi: 'Độ ẩm cao' }),
      body: () => L({ en: `Meeting room A is at ${NN.num(72, 0)}%.`, vi: `Phòng họp A đang ở ${NN.num(72, 0)}%.` }),
      status: () => L({ en: `Above the ${NN.num(65, 0)}% limit`, vi: `Vượt ngưỡng ${NN.num(65, 0)}%` }) },
    filter: { id: 'ahu-2.filter-clogged', level: 'warning', area: 'ahu-2', device: 'filter',
      title: () => L({ en: 'Filter clogged', vi: 'Bộ lọc bị tắc' }),
      body: () => L({ en: 'The supply air filter of air handling unit 2 needs cleaning.', vi: 'Bộ lọc gió cấp của máy xử lý không khí 2 cần vệ sinh.' }),
      status: () => L({ en: 'Needs cleaning', vi: 'Cần vệ sinh' }) },
  };
  const sourceOfAlarm = (alarmId) => Object.values(SOURCES).find((s) => s.id === alarmId) || null;

  // ------------------------------------------------------------------ simulation state (kept over a language reload)
  const STORE = 'ds.panel';
  let sim = { clock: START, log: [], route: { screen: 'home', area: null }, homeData: 'loaded', outcome: 'ack', lastTouch: START, on: {}, version: '1.2.0', brightness: 70 };
  try {
    const saved = JSON.parse(sessionStorage.getItem(STORE));
    if (saved && Array.isArray(saved.log)) sim = { ...sim, ...saved };
  } catch { /* a new tab */ }
  const save = () => { try { sessionStorage.setItem(STORE, JSON.stringify(sim)); } catch { /* no storage */ } };
  const now = () => new Date(sim.clock);
  const deviceOn = (area, d) => (sim.on[`${area.id}.${d.id}`] ?? d.on);
  const hm = (at) => new Intl.DateTimeFormat(NN.locale(), { hour: '2-digit', minute: '2-digit', hourCycle: 'h23' }).format(at);

  const build = (x) => {
    if (x.type === 'raise') {
      const s = SOURCES[x.key];
      return { type: 'raise', id: s.id, level: s.level, title: s.title(), body: s.body(), source: L(areaById(s.area).name), at: x.at };
    }
    if (x.type === 'clear') return { type: 'clear', id: SOURCES[x.key].id, at: x.at };
    return x; // link, tick, acknowledge
  };

  let shell = null;
  let dom = {};
  let view = null; // the AppShell's last view

  function send(entry) {
    sim.log.push(entry);
    shell.dispatch(build(entry));
  }

  // ------------------------------------------------------------------ derived state
  const RANK = { critical: 0, warning: 1, offline: 2, ok: 3 };
  const plural = (key, n) => NN.t(`${key}.${new Intl.PluralRules(NN.locale()).select(n) === 'one' ? 'one' : 'other'}`, { n: NN.num(n, 0) });
  const activeAlarms = () => (view ? view.alarmState.alarms.filter((a) => a.active) : []);
  const locked = () => !!(view && view.connection.locked);
  const offlineText = () => (view.connection.phase === 'offline' ? NN.t('connection.offlineSince', { time: hm(view.connection.downAt) }) : NN.t('connection.reconnecting'));

  function areaStatus(area) {
    if (locked()) return { status: 'offline', text: offlineText() };
    const mine = activeAlarms().filter((a) => { const s = sourceOfAlarm(a.id); return s && s.area === area.id; });
    if (!mine.length) return { status: 'ok', text: NN.t('status.ok') };
    const critical = mine.some((a) => a.level === 'critical');
    return { status: critical ? 'critical' : 'warning', text: plural(critical ? 'area.critical' : 'area.warning', mine.length) };
  }

  function deviceAlarm(area, device) {
    return activeAlarms().map((a) => sourceOfAlarm(a.id)).find((s) => s && s.area === area.id && s.device === device.id) || null;
  }

  function reading(area, device) {
    const alarm = deviceAlarm(area, device);
    if (device.text) return { value: L(alarm ? device.alarmText : device.text), unit: '' };
    return { value: NN.num(alarm && device.alarmValue !== undefined ? device.alarmValue : device.value, 0), unit: device.unit };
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
        host.replaceChildren(el('div', { class: 'grid' }, ...AREAS.map(placeholder)));
      } else if (sim.homeData === 'empty') {
        host.replaceChildren(NN.emptyState({ icon: 'domain_disabled', title: NN.t('home.empty.title'), body: NN.t('home.empty.body') }));
      } else {
        host.replaceChildren(NN.emptyState({ kind: 'error', icon: 'sync_problem', title: NN.t('home.error.title'), body: NN.t('home.error.body', { time: hm(now()) }),
          action: { label: NN.t('tryAgain'), onClick: () => { setHomeData('loading'); setTimeout(() => setHomeData('loaded'), 1200); } } }));
      }
      return;
    }
    if (!homeCards.size || !host.querySelector('.grid')) {
      homeCards = new Map(AREAS.map((area) => [area.id, NN.deviceCard({ icon: area.icon, title: L(area.name), control: 'chevron', onClick: () => go('area', area.id) })]));
      host.replaceChildren(el('div', { class: 'grid' }));
      resort = true;
    }
    for (const area of AREAS) {
      const key = area.devices.find((d) => d.id === area.key);
      const { status, text } = areaStatus(area);
      homeCards.get(area.id).update({ ...reading(area, key), status, statusText: text });
    }
    if (resort) {
      const order = AREAS.map((a, i) => ({ a, i, rank: RANK[areaStatus(a).status] })).sort((x, y) => x.rank - y.rank || x.i - y.i);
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
  let areaWasLocked = null;
  function renderArea(rebuild) {
    const area = areaById(sim.route.area);
    if (!area) return;
    const { status, text } = areaStatus(area);
    if (rebuild || !areaCards.size) {
      areaCards = new Map();
      areaWasLocked = null;
      for (const d of area.devices) {
        let card;
        if (d.onoff) {
          card = NN.deviceCard({ icon: d.icon, title: L(d.name), active: deviceOn(area, d), value: '', onToggle: (next) => toggle(next) });
          const toggle = NN.bindOnOff(card, {
            getOutcome: () => (view.connection.phase === 'online' ? sim.outcome : 'timeout'),
            onActive: (on) => { sim.on[`${area.id}.${d.id}`] = on; save(); card.update({ value: onWord(on) }); },
          });
        } else {
          card = NN.deviceCard({ icon: d.icon, title: L(d.name), control: 'none' });
        }
        areaCards.set(d.id, card);
      }
      dom.areaTitle.textContent = L(area.name);
      dom.areaGrid.replaceChildren(...areaCards.values());
    }
    dom.areaDot.replaceWith(dom.areaDot = NN.statusDot({ status, label: text }));
    const isLocked = locked();
    for (const d of area.devices) {
      const card = areaCards.get(d.id);
      if (d.onoff) {
        const on = deviceOn(area, d);
        if (isLocked) card.update({ status: 'offline', statusText: offlineText(), value: onWord(on) });
        else if (areaWasLocked !== false) card.update({ status: 'ok', pending: false, active: on, value: onWord(on), statusText: NN.t(on ? 'running' : 'off') });
        continue;
      }
      const alarm = deviceAlarm(area, d);
      card.update({ ...reading(area, d), ...(isLocked ? { status: 'offline', statusText: offlineText() }
        : alarm ? { status: alarm.level, statusText: alarm.status() } : { status: 'ok', statusText: NN.t('status.ok') }) });
    }
    areaWasLocked = isLocked;
  }
  const onWord = (on) => L(on ? { en: 'On', vi: 'Bật' } : { en: 'Off', vi: 'Tắt' });

  // ------------------------------------------------------------------ Alarms
  function renderAlarms() {
    const levelRank = { critical: 0, warning: 1 };
    const alarms = (view ? view.alarmState.alarms : []).slice()
      .sort((a, b) => levelRank[a.level] - levelRank[b.level] || b.raisedAt - a.raisedAt || b.seq - a.seq);
    const rows = alarms.map((a) => {
      const source = sourceOfAlarm(a.id);
      const state = !a.active ? NN.t('waitingAck') : a.ackedAt ? NN.t('acknowledgedAt', { time: hm(a.ackedAt) }) : null;
      return NN.listItem({
        status: a.level, icon: a.level === 'critical' ? 'error' : 'warning',
        title: `${a.title} · ${a.source}`,
        subtitle: [NN.t(`level.${a.level}`), state].filter(Boolean).join(' · '),
        trailing: hm(a.raisedAt),
        interactive: !!source, onClick: source ? () => go('area', source.area) : undefined,
      });
    });
    dom.activeList.replaceChildren(NN.list({ header: NN.t('alarms.active'), items: rows.length ? rows : [NN.listItem({ icon: 'check_circle', title: NN.t('alarms.none') })] }));
  }

  // ------------------------------------------------------------------ Devices
  function renderDevices() {
    const isLocked = locked();
    dom.views.devices.replaceChildren(el('h3', { class: 'view__title', text: NN.t('nav.devices') }), ...AREAS.map((area) => NN.list({
      header: L(area.name),
      items: area.devices.map((d) => {
        const alarm = deviceAlarm(area, d);
        const r = reading(area, d);
        return NN.listItem({
          icon: d.icon, title: L(d.name), interactive: true, onClick: () => go('area', area.id),
          status: isLocked ? 'offline' : alarm ? alarm.level : undefined,
          subtitle: isLocked ? offlineText() : alarm ? alarm.status() : undefined,
          trailing: d.onoff ? onWord(deviceOn(area, d)) : `${r.value}${r.unit ? ` ${r.unit}` : ''}`,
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
        if (event && event.type === 'acknowledge') sim.log.push({ ...event, at: +event.at });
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
    view = shell.replay(sim.log.map(build));
    go(sim.route.screen, sim.route.area);
  }

  DS.onChange(render);
  render();
})();
