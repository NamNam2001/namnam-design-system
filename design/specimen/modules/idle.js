/* RFC 022. The statechart takes clock and alarm input from the panel. */
(function () {
  'use strict';

  const SECOND = 1000;
  const MINUTES_PER_HOUR = 60;
  const DEFAULTS = {
    idleAfter: 60,
    night: { enabled: true, start: 22 * MINUTES_PER_HOUR, end: 6 * MINUTES_PER_HOUR + 30 },
    offAtNight: true,
  };
  const NO_ALARMS = { count: 0, highest: null, blocking: false };
  const OUTPUT = {
    active: { face: 'none', backlight: 'full', theme: null },
    idle: { face: 'clock', backlight: 'dim', theme: null },
    night: { face: 'night', backlight: 'night', theme: 'dark' },
    off: { face: 'off', backlight: 'off', theme: 'dark' },
  };

  function mergeSettings(settings, change) {
    return { ...settings, ...change, night: { ...settings.night, ...change.night } };
  }

  function initial({ now, settings = {}, offAfter = 10 * 60 }) {
    return {
      phase: 'active', now, lastActivity: now, settings: mergeSettings(DEFAULTS, settings),
      offAfter, alarms: { ...NO_ALARMS },
    };
  }

  function nightStart(now, { enabled, start, end }) {
    if (!enabled || start === end) return null;
    const date = new Date(now);
    const minute = date.getHours() * MINUTES_PER_HOUR + date.getMinutes();
    const overnight = start > end;
    if (overnight ? minute < start && minute >= end : minute < start || minute >= end) return null;
    if (overnight && minute < end) date.setDate(date.getDate() - 1);
    return date.setHours(Math.floor(start / MINUTES_PER_HOUR), start % MINUTES_PER_HOUR, 0, 0);
  }

  function evaluate(state) {
    const { settings, alarms, now, lastActivity, offAfter } = state;
    const idleAt = lastActivity + settings.idleAfter * SECOND;
    if (alarms.blocking || now < idleAt) return { ...state, phase: 'active' };
    const start = nightStart(now, settings.night);
    if (start === null) return { ...state, phase: 'idle' };
    const offAt = Math.max(start, idleAt) + offAfter * SECOND;
    return { ...state, phase: settings.offAtNight && now >= offAt ? 'off' : 'night' };
  }

  function activate(state) {
    return { ...state, phase: 'active', lastActivity: state.now };
  }

  function reduce(state, event) {
    switch (event.type) {
      case 'touch':
      case 'wake':
        return activate(state);
      case 'tick': {
        const next = { ...state, now: event.now };
        return event.now < state.now ? activate(next) : evaluate(next);
      }
      case 'alarms': {
        const next = { ...state, alarms: { ...event.summary } };
        return next.alarms.blocking || state.alarms.blocking ? activate(next) : evaluate(next);
      }
      case 'settings':
        return evaluate({ ...state, settings: mergeSettings(state.settings, event.change) });
      default:
        return state;
    }
  }

  function view(state) {
    return { ...OUTPUT[state.phase] };
  }

  function summarizeAlarms(alarms) {
    const active = alarms.filter((alarm) => alarm.active);
    const highest = active.some((alarm) => alarm.level === 'critical') ? 'critical' : active[0]?.level ?? null;
    const blocking = alarms.some((alarm) => alarm.unacked && (alarm.active || alarm.level === 'critical'));
    return { count: active.length, highest, blocking };
  }

  window.NNIdle = { initial, reduce, view, summarizeAlarms };
})();

(function () {
  'use strict';

  function renderIdle({ frame, active, onTouch }) {
    const locale = NN.locale();
    const timeFormat = new Intl.DateTimeFormat(locale, { hour: 'numeric', minute: '2-digit' });
    const dateFormat = new Intl.DateTimeFormat(locale, { dateStyle: 'full' });
    const plurals = new Intl.PluralRules(locale);
    const face = NN.idleFace({ onWake: active ? onTouch : null });
    frame.append(face);
    if (active) active.addEventListener('pointerdown', onTouch);

    return function render(state) {
      const output = NNIdle.view(state);
      const showActive = output.face === 'none';
      frame.dataset.face = output.face;
      face.hidden = showActive;
      if (active) active.hidden = active.inert = !showActive;
      if (output.face === 'off') face.setContent();
      if (output.face === 'clock' || output.face === 'night') {
        const at = new Date(state.now);
        const { count, highest } = state.alarms;
        const status = count ? NN.statusDot({
          status: highest,
          label: NN.t('idle.alarmSummary', {
            count: NN.t(`idle.activeAlarms.${plurals.select(count)}`, { n: NN.num(count) }),
            level: NN.t(`level.${highest}`),
          }),
          wrap: true,
        }) : null;
        face.setContent({
          time: timeFormat.format(at), date: dateFormat.format(at), dateTime: at.toISOString(),
          status, night: output.face === 'night',
        });
      }
      return output;
    };
  }

  window.NNIdle.render = renderIdle;
})();
