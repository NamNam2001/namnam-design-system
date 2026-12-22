/* Pure F21 player. The host delivers ordered reports and executes returned intents. */
(function () {
  'use strict';

  const init = () => ({ report: null, phase: 'closed', controls_visible: false, label: 0 });

  function reduce(model, event, now, times) {
    let state = { ...model };
    let intent = null;
    const report = state.report;
    const touch = () => {
      state.controls_visible = true;
      state.hideAt = now + times.controls;
    };
    const open = () => {
      state.phase = 'active';
      state.openedAt = now;
      state.frameAt = null;
      state.label = 0;
      touch();
    };
    const exit = () => {
      state.phase = 'exiting';
      state.exitAt = now + (event.sourceVisible === false ? times.fade : times.zoom);
      state.controls_visible = false;
      intent = { type: 'MEDIA_CLOSE' };
    };

    if (event.type === 'open' && state.phase === 'closed') {
      const { kind, id, source_rect } = event;
      open();
      state.source = { kind, id, source_rect };
      state.report = { kind, id, state: 'opening', position_ms: 0, duration_ms: null,
        buffering: false, error_code: null };
      intent = { type: 'MEDIA_OPEN', kind, id, source_rect };
    } else if (state.phase === 'active') {
      const yt = report.kind === 'yt';
      const stable = ['playing', 'paused'].includes(report.state);
      switch (event.type) {
        case 'report': {
          const next = event.report;
          if (!next || next.kind !== report.kind ||
              (next.id !== report.id && (yt || next.state !== 'switching'))) break;
          if (next.state === 'ended') {
            state.report = next;
            exit();
            break;
          }
          if (next.state === 'playing' && state.frameAt === null) state.frameAt = now;
          if (next.state !== report.state && (next.state === 'error' || next.state === 'paused' ||
              (next.state === 'playing' && state.controls_visible))) touch();
          state.report = next;
          break;
        }
        case 'toggle-controls':
          if (state.controls_visible) state.controls_visible = false;
          else touch();
          break;
        case 'interact': touch(); break;
        case 'close': exit(); break;
        case 'pause':
          if (yt && stable) intent = { type: 'MEDIA_TOGGLE_PAUSE' };
          break;
        case 'seek':
          if (yt && stable && report.duration_ms !== null && Number.isFinite(event.position_ms)) {
            const position_ms = Math.round(Math.max(0, Math.min(event.position_ms, report.duration_ms)));
            intent = { type: 'MEDIA_SEEK', position_ms };
          }
          break;
        case 'skip':
          if (yt && stable && report.duration_ms !== null && Math.abs(event.direction) === 1) {
            state.label = event.direction * 10;
            state.labelUntil = now + times.label;
            intent = { type: 'MEDIA_SEEK_REL', delta_ms: state.label * 1000 };
          }
          break;
        case 'step':
          if (!yt && ['playing', 'switching', 'buffering'].includes(report.state) &&
              Math.abs(event.direction) === 1) {
            intent = { type: 'MEDIA_CHANNEL_STEP', step: event.direction };
          }
          break;
        case 'retry':
          if (report.state === 'error') {
            open();
            intent = { type: 'MEDIA_RETRY' };
          }
          break;
      }
      if (intent && state.phase === 'active') touch();
    }

    if (state.phase === 'exiting' && now >= state.exitAt) state = init();
    if (state.phase === 'active' && state.report.state === 'playing' &&
        !state.report.buffering && now >= state.hideAt) state.controls_visible = false;
    if (state.label && now >= state.labelUntil) state.label = 0;
    return { state, intent };
  }

  function view(model, now, times) {
    // Play has the centre while a paused video loads a new position.
    const play = model.controls_visible && model.report?.kind === 'yt' && model.report.state === 'paused';
    return { ...model, spinner: model.phase === 'active' && !play && (
      (model.report.state === 'opening' && now >= model.openedAt + times.spinner) ||
      model.report.state === 'buffering' || model.report.buffering),
    crossfade: model.frameAt != null && now < model.frameAt + times.fade };
  }

  globalThis.NNPlayer = { init, reduce, view };
})();
