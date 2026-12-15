/*
 * AlarmCenter module (RFC 003): which alarm shows where, in which order, and what is kept (PLAYBOOK §9).
 * A pure part (reduce, view: no DOM) holds the statechart and the priority rules; the renderer composes Dialog,
 * Banner, Toast and List from widgets.js. Modules own data and statecharts; they set no colors or sizes (§3.2).
 * Requires widgets.js (window.NN). Exposed as NN.alarmCenter(options), with .initial, .reduce and .view.
 */
(function () {
  'use strict';

  const HISTORY_MAX = 50; // lines the panel keeps (RFC 003: a ring in RAM on the MCU)
  const RANK = { critical: 2, warning: 1 };

  // ------------------------------------------------------------- State (pure)
  /** alarms: in the order they were first raised (the oldest first); history: the newest first. */
  const initial = () => ({ alarms: [], history: [], seq: 0 });

  /**
   * One event in, the next state out; the state passed in is never changed.
   *   raise { id, level: 'critical' | 'warning', title, body, source, at }   clear { id, at }
   *   acknowledge { id, at }   info { title, icon, at }   (at: a Date or a time value)
   * A critical alarm latches: it waits for its acknowledgment even after it clears (ISA-18.2).
   */
  function reduce(state, e) {
    const alarms = state.alarms.slice();
    let { history, seq } = state;
    const log = (kind, a) => {
      history = [{ kind, level: a.level, title: a.title, source: a.source, at: e.at }, ...history].slice(0, HISTORY_MAX);
    };
    const i = alarms.findIndex((a) => a.id === e.id);
    const found = i >= 0 ? alarms[i] : null;
    switch (e.type) {
      case 'raise': {
        const details = { title: e.title, body: e.body, source: e.source };
        if (e.areaId !== undefined) details.areaId = e.areaId;
        if (e.deviceId !== undefined) details.deviceId = e.deviceId;
        if (e.statusText !== undefined) details.statusText = e.statusText;
        if (!found) {
          seq += 1;
          const a = { id: e.id, level: e.level, ...details, raisedAt: e.at, seq,
            active: true, unacked: e.level === 'critical', ackedAt: null, clearedAt: null };
          alarms.push(a);
          log('raised', a);
        } else {
          // The same condition again: new words and values; a line only when it brings a cleared alarm back.
          alarms[i] = { ...found, ...details, active: true, clearedAt: null };
          if (!found.active) log('raised', alarms[i]);
        }
        break;
      }
      case 'clear':
        if (!found || !found.active) return state;
        log('cleared', found);
        if (found.unacked) alarms[i] = { ...found, active: false, clearedAt: e.at };
        else alarms.splice(i, 1);
        break;
      case 'acknowledge':
        if (!found || !found.unacked) return state;
        log('acknowledged', found);
        if (found.active) alarms[i] = { ...found, unacked: false, ackedAt: e.at };
        else alarms.splice(i, 1);
        break;
      case 'info':
        log('info', { level: 'info', title: e.title });
        break;
      default:
        return state;
    }
    return { alarms, history, seq };
  }

  /** What the screen shows for a state (§9). Never stored: one state always gives one screen. */
  function view(state) {
    const waiting = state.alarms.filter((a) => a.unacked); // the oldest first: first out
    const shown = state.alarms
      .filter((a) => a.active && !a.unacked)
      .sort((a, b) => RANK[b.level] - RANK[a.level] || b.seq - a.seq); // most severe, then the newest
    return {
      dialog: waiting[0] || null,
      waiting: waiting.length,
      banner: shown[0] || null,
      count: state.alarms.length,
      buzzer: waiting.length > 0,
    };
  }

  // ------------------------------------------------------------- Renderer
  const RAISED_ICON = { critical: 'error', warning: 'warning' };
  const EVENT_ICON = { acknowledged: 'done', cleared: 'check_circle', info: 'info' };

  /**
   * Shows the state on a screen. bannerSlot: where the banner goes (in the screen's flow). overlay: when given, the
   * dialog is shown in place inside it (a specimen's screen; the element is hidden while no dialog waits), else as a
   * modal. toastHost: when given, toasts appear in it, else over the page. history: where the event list goes
   * (optional). onOpenList: the banner's action. onChange(state, view, event): after every event. now(): the
   * panel's clock, for the time of an acknowledgment.
   * Returns { dispatch(event), replay(events), state(), view() }.
   */
  function alarmCenter({ bannerSlot, overlay = null, toastHost = null, history = null, onOpenList, onChange, now = () => new Date() } = {}) {
    let state = initial();
    let dialogKey = null;
    let dialogEl = null;
    let bannerKey = null;
    let toastEl = null;

    const time = (at) => new Intl.DateTimeFormat(NN.locale(), { hour: '2-digit', minute: '2-digit', hourCycle: 'h23' }).format(at);

    function renderDialog(v) {
      const a = v.dialog;
      const key = a ? [a.id, a.title, a.body, a.active, v.waiting, NN.locale()].join('|') : '';
      if (key === dialogKey) return;
      dialogKey = key;
      const old = dialogEl;
      dialogEl = null;
      if (a) {
        const meta = [time(a.raisedAt), a.source];
        if (!a.active) meta.push(NN.t('backToNormalAt', { time: time(a.clearedAt) }));
        if (v.waiting > 1) meta.push(NN.t('ofTotal', { i: NN.num(1, 0), n: NN.num(v.waiting, 0) }));
        const d = NN.dialog({
          status: 'critical',
          icon: 'error',
          title: a.title,
          body: a.body,
          meta: meta.join(' · '),
          actions: [{ label: NN.t('acknowledge'), variant: 'primary', value: 'ack' }],
        });
        // Only this dialog's own Acknowledge counts: a dialog replaced by a newer one is no longer listened to.
        d.addEventListener('close', () => {
          if (d === dialogEl && d.returnValue === 'ack') dispatch({ type: 'acknowledge', id: a.id, at: now() });
        });
        dialogEl = d;
        if (overlay) {
          overlay.replaceChildren(d);
          d.setAttribute('open', '');
        } else {
          document.body.append(d);
          d.showModal();
        }
      } else if (overlay) {
        overlay.replaceChildren();
      }
      if (old) old.remove();
      if (overlay) overlay.hidden = !a;
    }

    function renderBanner(v) {
      const a = v.banner;
      const meta = a && (a.level === 'critical' ? NN.t('acknowledgedAt', { time: time(a.ackedAt) }) : time(a.raisedAt));
      const label = v.count > 1 ? NN.t('alarmCount', { n: NN.num(v.count, 0) }) : NN.t('view');
      const key = a ? [a.id, a.title, meta, label, NN.locale()].join('|') : '';
      if (key === bannerKey) return; // unchanged: no new fade
      bannerKey = key;
      bannerSlot.replaceChildren(a ? NN.banner({
        status: a.level,
        title: `${a.title} · ${a.source}`,
        meta,
        action: { label, onClick: onOpenList },
      }) : '');
    }

    function renderHistory() {
      if (!history) return;
      const rows = state.history.map((h) => NN.listItem({
        icon: h.kind === 'raised' ? RAISED_ICON[h.level] : EVENT_ICON[h.kind],
        title: h.source ? `${h.title} · ${h.source}` : h.title,
        subtitle: h.kind === 'info' ? NN.t('level.info') : `${NN.t(`level.${h.level}`)} · ${NN.t(`event.${h.kind}`)}`,
        trailing: time(h.at),
      }));
      history.replaceChildren(NN.list({ header: NN.t('eventHistory'), items: rows.length ? rows : [NN.listItem({ title: NN.t('noEvents') })] }));
    }

    function render(event) {
      const v = view(state);
      renderDialog(v);
      renderBanner(v);
      renderHistory();
      // A dialog takes over the screen: the toast on it goes at once, and info waits in the history instead.
      if (v.dialog && toastEl) {
        toastEl.hide(true);
        toastEl = null;
      }
      if (event && event.type === 'info' && !v.dialog) {
        toastEl = NN.toast({ status: 'info', icon: event.icon, text: event.title });
        toastEl.show({ host: toastHost });
      }
      if (onChange) onChange(state, v, event);
      return v;
    }

    function dispatch(event) {
      state = reduce(state, event);
      return render(event);
    }

    /** Rebuilds the state from a list of events (a language switch, a restart): no toasts for past events. */
    function replay(events) {
      state = events.reduce(reduce, initial());
      dialogKey = null;
      bannerKey = null;
      return render(null);
    }

    render(null);
    return { dispatch, replay, state: () => state, view: () => view(state) };
  }

  window.NN.alarmCenter = Object.assign(alarmCenter, { initial, reduce, view });
})();
