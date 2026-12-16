/*
 * ConnectionState module (RFC 005): whether the panel counts as connected to its controller (PLAYBOOK §9).
 * Pure: no DOM, no timers. The app feeds it the network layer's link events and a tick every second; the AppShell
 * (modules/app-shell.js) shows the result. Exposed as NN.connection = { GRACE, OFFLINE_AFTER, initial, reduce, view }.
 */
(function () {
  'use strict';

  // Provisional (RFC 005, open for review): they depend on how fast the Wi-Fi link recovers on the board.
  const GRACE = 3000; // a drop shorter than this shows nothing
  const OFFLINE_AFTER = 30000; // counted from the moment the link went down

  /** phase: online | lost | reconnecting | offline. downAt: when the link went down (null while online). */
  const initial = () => ({ phase: 'online', downAt: null });

  /**
   * One event in, the next state out; the state passed in is never changed.
   *   link { up: boolean, at }   tick { at }   (at: a time value in ms, or a Date)
   */
  function reduce(state, e) {
    const at = +e.at;
    switch (e.type) {
      case 'link':
        if (e.up) return state.phase === 'online' ? state : { phase: 'online', downAt: null };
        // Down again while already down: the times keep counting from the first drop.
        return state.phase === 'online' ? { phase: 'lost', downAt: at } : state;
      case 'tick': {
        if (state.phase === 'online' || state.phase === 'offline') return state;
        const down = at - state.downAt;
        const phase = down >= OFFLINE_AFTER ? 'offline' : down >= GRACE ? 'reconnecting' : 'lost';
        return phase === state.phase ? state : { ...state, phase };
      }
      default:
        return state;
    }
  }

  /** What the rest of the screen does with it. locked: device controls are disabled. */
  function view(state) {
    return {
      phase: state.phase,
      downAt: state.downAt,
      locked: state.phase === 'reconnecting' || state.phase === 'offline',
      shown: state.phase === 'reconnecting' || state.phase === 'offline', // lost looks like online
    };
  }

  window.NN.connection = { GRACE, OFFLINE_AFTER, initial, reduce, view };
})();
