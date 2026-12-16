/*
 * AppShell module (RFC 005): the frame every screen sits in. It puts the clock, the alarm count and the connection
 * on the StatusBar (RFC 004), runs the AlarmCenter (RFC 003) and ConnectionState (RFC 005), and raises the panel's
 * own warning while it is offline. With a nav slot it also runs the NavRail (RFC 010): the current screen and the
 * alarm count on the Alarms item, kept in step with the status bar. It owns no layout values: the screen lays out the
 * slots it is given.
 * Requires widgets.js, modules/alarm-center.js and modules/connection.js. Exposed as NN.appShell(options).
 */
(function () {
  'use strict';

  const CONNECTION_ALARM = 'panel.connection';

  /**
   * statusBar: the element the StatusBar goes into. bannerSlot, overlay, toastHost, history: as for the AlarmCenter.
   * now(): the panel's clock. onOpenAlarms: the alarm count's tap (and the banner's action).
   * nav (optional): { slot, items: [{ id, icon, label }], current, alarmsId = 'alarms', onSelect(id), onReselect(id) }: the NavRail
   * goes into slot; the item alarmsId carries the alarm count. Navigation is local: it stays usable while offline.
   * onChange(view, event): after every event, also an acknowledgment made on the dialog.
   * Returns { dispatch(event), replay(events), tick(at), view(), locked(), navigate(id) }. Events: link { up, at }, tick { at },
   * and the AlarmCenter's raise / clear / acknowledge / info.
   */
  function appShell({ statusBar: barSlot, bannerSlot, overlay, toastHost, history, now = () => new Date(), onOpenAlarms, nav = null, onChange } = {}) {
    const C = NN.connection;
    let conn = C.initial();
    let inner = true; // true while the shell itself is feeding the AlarmCenter (and while it is being built)
    const bar = NN.statusBar();
    barSlot.replaceChildren(bar);
    const alarmsId = (nav && nav.alarmsId) || 'alarms';
    let screen = nav ? nav.current : null;
    const rail = nav ? NN.navRail({ items: nav.items, current: screen, onSelect: (id) => navigate(id, true), onReselect: nav.onReselect }) : null;
    if (rail) nav.slot.replaceChildren(rail);

    /** Shows id as the current screen; fromRail: the tap came from the rail, so the screen is told. */
    function navigate(id, fromRail = false) {
      if (!rail || id === screen) return screen;
      screen = id;
      rail.setCurrent(id);
      if (fromRail && nav.onSelect) nav.onSelect(id);
      return screen;
    }

    const hm = (at) => new Intl.DateTimeFormat(NN.locale(), { hour: '2-digit', minute: '2-digit', hourCycle: 'h23' }).format(at);
    const day = (at) => new Intl.DateTimeFormat(NN.locale(), { weekday: 'short', day: 'numeric', month: 'short' }).format(at);

    const center = NN.alarmCenter({
      bannerSlot, overlay, toastHost, history, now,
      onOpenList: onOpenAlarms,
      onChange: (state, v, event) => {
        if (inner) return;
        renderBar(); // an acknowledgment made on the dialog
        if (onChange) onChange(view(), event);
      },
    });
    inner = false;

    /** The warning the panel raises about itself when it goes offline, and clears when it is back. */
    function connectionAlarm(before, after) {
      if (after.phase === 'offline' && before.phase !== 'offline') {
        return { type: 'raise', id: CONNECTION_ALARM, level: 'warning', title: NN.t('connection.alarmTitle'),
          body: NN.t('connection.alarmBody', { time: hm(after.downAt) }), source: NN.t('connection.source'), at: after.downAt + C.OFFLINE_AFTER };
      }
      if (before.phase === 'offline' && after.phase !== 'offline') return { type: 'clear', id: CONNECTION_ALARM };
      return null;
    }

    function renderBar(at = now()) {
      const alarms = center.state().alarms;
      const items = [];
      if (alarms.length) {
        const level = alarms.some((a) => a.level === 'critical') ? 'critical' : 'warning';
        items.push({
          id: 'alarms', icon: level === 'critical' ? 'error' : 'warning', status: level, label: NN.num(alarms.length, 0),
          name: NN.t('alarmIndicator', { n: NN.num(alarms.length, 0), level: NN.t(`level.${level}`).toLocaleLowerCase(NN.locale()) }),
          onClick: onOpenAlarms,
        });
      }
      if (conn.phase === 'reconnecting') items.push({ id: 'connection', icon: 'wifi_find', label: NN.t('connection.reconnecting') });
      else if (conn.phase === 'offline') items.push({ id: 'connection', icon: 'wifi_off', status: 'warning', label: NN.t('connection.offline') });
      else items.push({ id: 'connection', icon: 'wifi', name: NN.t('connection.online') }); // lost looks like online
      bar.update({ time: `${hm(at)} · ${day(at)}`, items });
      if (rail) {
        // The same count as the status bar; a Badge has no warning tone (RFC 007): critical, else neutral.
        const alarmItem = items.find((i) => i.id === 'alarms');
        rail.setBadge(alarmsId, alarmItem ? { count: alarms.length, tone: alarmItem.status === 'critical' ? 'critical' : 'neutral', label: alarmItem.name } : null);
      }
    }

    function view() {
      return { connection: C.view(conn), alarms: center.view(), alarmState: center.state(), time: hm(now()), screen };
    }

    /** Feeds one event through both modules; returns the events the AlarmCenter must also get. */
    function step(e) {
      if (e.type === 'link' || e.type === 'tick') {
        const before = conn;
        conn = C.reduce(conn, e);
        const derived = connectionAlarm(before, conn);
        return derived ? [{ ...derived, at: derived.at || e.at }] : [];
      }
      return [e];
    }

    function dispatch(e) {
      inner = true;
      for (const a of step(e)) center.dispatch(a);
      inner = false;
      renderBar(e.type === 'tick' ? e.at : now());
      const v = view();
      if (onChange) onChange(v, e);
      return v;
    }

    /** Rebuilds both modules from a list of events (a language switch, a restart): no toasts for past events. */
    function replay(events) {
      conn = C.initial();
      const alarmEvents = events.flatMap(step);
      inner = true;
      center.replay(alarmEvents);
      inner = false;
      renderBar();
      const v = view();
      if (onChange) onChange(v, null);
      return v;
    }

    renderBar();
    return {
      dispatch,
      replay,
      tick: (at = now()) => dispatch({ type: 'tick', at }),
      view,
      locked: () => C.view(conn).locked,
      navigate: (id) => navigate(id, false),
    };
  }

  window.NN.appShell = appShell;
})();
