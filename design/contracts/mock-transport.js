/* Transport-neutral mock for the specimen. The panel owns rendering and navigation. */
(function () {
  'use strict';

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

  const SOURCES = {
    temperature: { id: 'server-room.temp-high', level: 'critical', areaId: 'server-room', deviceId: 'server-room.temp',
      title: { en: 'High temperature', vi: 'Nhiệt độ cao' },
      body: { en: 'Server room is at {value} °C, above its {limit} °C limit. Check the precision AC.', vi: 'Phòng máy chủ đang ở {value} °C, vượt ngưỡng {limit} °C. Kiểm tra điều hoà chính xác.' },
      status: { en: 'Above the {limit} °C limit', vi: 'Vượt ngưỡng {limit} °C' }, limit: 35 },
    humidity: { id: 'meeting-a.humidity-high', level: 'warning', areaId: 'meeting-a', deviceId: 'meeting-a.humidity',
      title: { en: 'High humidity', vi: 'Độ ẩm cao' },
      body: { en: 'Meeting room A is at {value}%.', vi: 'Phòng họp A đang ở {value}%.' },
      status: { en: 'Above the {limit}% limit', vi: 'Vượt ngưỡng {limit}%' }, limit: 65 },
    filter: { id: 'ahu-2.filter-clogged', level: 'warning', areaId: 'ahu-2', deviceId: 'ahu-2.filter',
      title: { en: 'Filter clogged', vi: 'Bộ lọc bị tắc' },
      body: { en: 'The supply air filter of air handling unit 2 needs cleaning.', vi: 'Bộ lọc gió cấp của máy xử lý không khí 2 cần vệ sinh.' },
      status: { en: 'Needs cleaning', vi: 'Cần vệ sinh' } },
  };

  const RESPONSE_MS = 900;
  const TIMEOUT_FACTOR = 3;
  const validControl = {
    power: (value) => typeof value === 'boolean',
    mode: (value) => ['auto', 'cool', 'heat', 'dry', 'fan'].includes(value),
    fan: (value) => ['auto', 'low', 'medium', 'high'].includes(value),
    setpoint: (value) => Number.isFinite(value) && value >= -273.15,
    level: (value) => Number.isFinite(value) && value >= 0 && value <= 100,
  };

  function kindOf(seed) {
    if (!seed.onoff) return 'sensor';
    if (seed.icon === 'ac_unit') return 'hvac';
    if (seed.icon === 'lightbulb') return 'light';
    return 'relay';
  }

  function readingOf(seed, abnormal = false) {
    if (seed.text) return { text: abnormal ? seed.alarmText : seed.text };
    const field = seed.unit === '%' ? 'humidity' : 'temperature';
    return { [field]: abnormal ? seed.alarmValue : seed.value };
  }

  function formatCopy(copy, values) {
    const format = (text, locale) => text.replace(/\{(\w+)\}/g, (_, key) =>
      new Intl.NumberFormat(locale).format(values[key]));
    return { en: format(copy.en, 'en'), vi: format(copy.vi, 'vi') };
  }

  function create({ now, log = [], on = {}, confirmed = {}, receive = () => {},
    schedule = setTimeout, cancel = clearTimeout } = {}) {
    const devices = new Map();
    const seeds = new Map();
    const commands = new Map();
    const results = new Map();
    let controllerAvailable = true;
    let controllerLocked = false;
    let sequence = 0;
    const startedAt = Number(now());
    const snapshot = { version: 1, areas: AREAS.map((area) => ({
      id: area.id, name: area.name, icon: area.icon, primaryDeviceId: `${area.id}.${area.key}`,
      devices: area.devices.map((seed) => {
        const id = `${area.id}.${seed.id}`;
        const kind = kindOf(seed);
        const power = on[id] ?? seed.on;
        const controls = { power };
        if (kind === 'hvac') Object.assign(controls, { mode: 'auto', fan: 'auto', setpoint: 24 });
        if (kind === 'light') controls.level = 100;
        const reported = seed.onoff ? { at: startedAt, controls } : { at: startedAt, reading: readingOf(seed) };
        const device = { id, name: seed.name, icon: seed.icon, kind, available: true, reported: confirmed[id] ?? reported };
        devices.set(id, device);
        seeds.set(id, seed);
        return device;
      }),
    })) };

    function eventOf(entry) {
      const { type, at } = entry;
      if (type === 'link') return { type: 'availability', available: entry.up, at };
      if (type === 'acknowledge') return { type: 'alarm', kind: type, id: entry.id, at };
      if (type === 'info') return { type: 'alarm', kind: type, title: entry.title, at,
        ...(entry.icon ? { icon: entry.icon } : {}) };
      if (type !== 'raise' && type !== 'clear') return entry;
      const source = SOURCES[entry.key];
      const event = { type: 'alarm', kind: type, id: source.id, at };
      if (type === 'clear') return event;
      const values = { ...source, value: seeds.get(source.deviceId).alarmValue };
      return { ...event, level: source.level, title: source.title, body: formatCopy(source.body, values),
        status: formatCopy(source.status, source), source: snapshot.areas.find((area) => area.id === source.areaId).name,
        areaId: source.areaId, deviceId: source.deviceId };
    }

    function applyEntry(entry, notify) {
      if (entry.type === 'link') controllerAvailable = entry.up;
      if (entry.type === 'raise' || entry.type === 'clear') {
        const { deviceId } = SOURCES[entry.key];
        const reported = { at: entry.at, reading: readingOf(seeds.get(deviceId), entry.type === 'raise') };
        devices.get(deviceId).reported = reported;
        if (notify) receive({ type: 'report', deviceId, reported });
      }
    }

    for (const entry of log) applyEntry(entry, false);

    function simulate(entry) {
      log.push(entry);
      applyEntry(entry, true);
      receive(eventOf(entry));
    }

    function publishResult(request, state) {
      const reported = devices.get(request.deviceId).reported;
      const result = { type: 'commandResult', commandId: request.id, deviceId: request.deviceId,
        at: Number(now()), state, reported };
      results.set(request.deviceId, result);
      receive(result);
    }

    function finish(deviceId, id, state) {
      const pending = commands.get(deviceId);
      if (!pending || pending.request.id !== id) return;
      cancel(pending.timer);
      commands.delete(deviceId);
      if (state === 'ack') {
        const device = devices.get(deviceId);
        const reported = { ...device.reported, at: Number(now()),
          controls: { ...device.reported.controls, ...pending.request.desired } };
        device.reported = confirmed[deviceId] = reported;
      }
      publishResult(pending.request, state);
    }

    function command(deviceId, desired, outcome = 'ack') {
      const device = devices.get(deviceId);
      if (!device || commands.has(deviceId)) return null;
      const fields = Object.keys(desired);
      const [field] = fields;
      if (fields.length !== 1 || !Object.hasOwn(validControl, field) || !validControl[field](desired[field])) return null;
      const request = { id: `command-${++sequence}`, deviceId, at: Number(now()), desired: { ...desired } };
      if (controllerLocked || !device.available) publishResult(request, 'offline');
      else if (!Object.hasOwn(device.reported.controls ?? {}, field)) publishResult(request, 'error');
      else {
        const result = controllerAvailable ? outcome : 'timeout';
        const wait = result === 'timeout' ? RESPONSE_MS * TIMEOUT_FACTOR : RESPONSE_MS;
        const pending = { request, timer: null };
        pending.timer = schedule(() => {
          if (!controllerAvailable && result !== 'timeout') {
            if (commands.get(deviceId) === pending) {
              pending.timer = schedule(() => finish(deviceId, request.id, 'timeout'), RESPONSE_MS * (TIMEOUT_FACTOR - 1));
            }
          } else finish(deviceId, request.id, result);
        }, wait);
        commands.set(deviceId, pending);
        publishResult(request, 'pending');
      }
      return request;
    }

    function setControllerLocked(locked) {
      if (controllerLocked === locked) return;
      controllerLocked = locked;
      if (locked) {
        for (const [deviceId, pending] of commands) finish(deviceId, pending.request.id, 'offline');
      }
    }

    function setDeviceAvailable(deviceId, available) {
      const device = devices.get(deviceId);
      device.available = available;
      const pending = commands.get(deviceId);
      if (!available && pending) finish(deviceId, pending.request.id, 'offline');
      receive({ type: 'availability', at: Number(now()), available, deviceId });
    }

    function report(deviceId, reported) {
      const device = devices.get(deviceId);
      if (reported.at < device.reported.at) return;
      device.reported = reported;
      if (reported.controls) confirmed[deviceId] = reported;
      receive({ type: 'report', deviceId, reported });
    }

    return {
      snapshot, simulate, command, report, setControllerLocked, setDeviceAvailable,
      history: () => log.map(eventOf),
      noteAcknowledgment: (id, at) => log.push({ type: 'acknowledge', id, at }),
      commandView: (deviceId) => ({ desired: commands.get(deviceId)?.request.desired, state: results.get(deviceId)?.state }),
    };
  }

  globalThis.NNMockTransport = { create };
})();
