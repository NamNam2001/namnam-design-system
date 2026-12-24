/* Pure F21 player. The host delivers ordered reports and executes returned intents. */
(function () {
  'use strict';

  const init = () => ({ report: null, phase: 'closed', controls_visible: false, label: 0, overlay: null, bannerUntil: 0,
    notice: null });

  const OVERLAYS = { tv: ['channels', 'schedule', 'volume', 'more'], yt: ['next', 'volume', 'more'] };
  const DRAWERS = ['channels', 'next'];
  const NOTICES = ['resumed', 'next', 'still_watching'];
  const SKIP_S = 10;
  const STEPPABLE = ['playing', 'switching', 'buffering', 'error'];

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
      state.bannerUntil = 0;
      state.notice = null;
      touch();
    };
    const exit = () => {
      state.phase = 'exiting';
      state.exitAt = now + (event.sourceVisible === false ? times.fade : times.zoom);
      state.controls_visible = false;
      state.overlay = null;
      state.notice = null;
      intent = { type: 'MEDIA_CLOSE' };
    };
    const closeOverlay = () => {
      const drawer = DRAWERS.includes(state.overlay);
      state.overlay = null;
      if (!drawer) return touch();
      state.controls_visible = false;
      state.bannerUntil = 0;
    };
    const show = (overlay) => {
      if (overlay && !OVERLAYS[report.kind].includes(overlay)) return;
      if (!overlay || overlay === state.overlay) {
        if (state.overlay) closeOverlay();
        return;
      }
      state.overlay = overlay;
      touch();
      if (overlay === 'schedule') intent = { type: 'MEDIA_SCHEDULE', id: report.id };
      if (overlay === 'next') intent = { type: 'MEDIA_NEXT_LIST', id: report.id };
    };
    // Another channel makes an open popover meaningless. The drawer stays for the next choice.
    const leavePopover = () => { if (!DRAWERS.includes(state.overlay)) state.overlay = null; };
    // The button of a notice takes it away.
    const answer = (notice) => {
      if (state.notice !== notice) return false;
      state.notice = null;
      return true;
    };
    const request = (wanted) => {
      const channel = report.kind === 'tv' && Boolean(wanted.id);
      const video = report.kind === 'yt';
      switch (wanted.type) {
        case 'MEDIA_TUNE':
        case 'MEDIA_LAST_CHANNEL':
          if (!channel || wanted.id === report.id) return;
          leavePopover();
          break;
        case 'MEDIA_FAVORITE':
        case 'MEDIA_SCHEDULE':
          if (!channel) return;
          break;
        case 'MEDIA_PLAY':
          if (!video || !wanted.id || wanted.id === report.id) return;
          state.overlay = null; // Chosen, so the picture is free again.
          break;
        case 'MEDIA_NEXT_LIST':
          if (!video || !wanted.id) return;
          break;
        case 'MEDIA_AUTOPLAY':
          if (!video || typeof wanted.on !== 'boolean') return;
          break;
        case 'MEDIA_CANCEL_NEXT':
          if (!answer('next')) return;
          break;
        case 'MEDIA_STILL_WATCHING':
          if (!answer('still_watching')) return;
          break;
        case 'MEDIA_VOLUME':
        case 'MEDIA_BRIGHTNESS':
          if (!(wanted.value >= 0)) return;
          break;
        case 'MEDIA_SLEEP':
          if (!(wanted.minutes >= 0)) return;
          break;
        case 'MEDIA_MUTE': break;
        default: return;
      }
      intent = wanted;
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
              (next.id !== report.id && next.state !== 'switching')) break;
          if (next.state === 'ended') {
            state.report = next;
            exit();
            break;
          }
          if (next.state === 'playing' && state.frameAt === null) state.frameAt = now;
          if (next.state !== report.state && (next.state === 'error' || next.state === 'paused' ||
              (next.state === 'playing' && state.controls_visible))) touch();
          if (next.id !== report.id) {
            state.openedAt = now;
            state.bannerUntil = yt ? 0 : now + times.banner;
            state.notice = null; // It spoke about the old video.
            state.label = 0;
            if (state.overlay === 'next') intent = { type: 'MEDIA_NEXT_LIST', id: next.id }; // The old list is gone.
            if (state.overlay === 'schedule') { // It names the old channel.
              state.overlay = null;
              touch();
            }
          } else if (!yt && report.state === 'switching' && next.state !== 'switching') {
            state.bannerUntil = next.state === 'error' ? 0 : now + times.banner;
          }
          state.report = next;
          break;
        }
        case 'toggle-controls':
          if (state.overlay) closeOverlay();
          else if (state.controls_visible) state.controls_visible = false;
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
            // Taps in a row add up. Each one is an intent of its own.
            const row = state.label * event.direction > 0 && now < state.labelUntil ? state.label : 0;
            state.label = row + event.direction * SKIP_S;
            state.labelUntil = now + times.label;
            intent = { type: 'MEDIA_SEEK_REL', delta_ms: event.direction * SKIP_S * 1000 };
          }
          break;
        case 'step':
        case 'swipe':
          if (Math.abs(event.direction) === 1 && (yt ? event.type === 'step' : STEPPABLE.includes(report.state))) {
            leavePopover();
            intent = { type: yt ? 'MEDIA_VIDEO_STEP' : 'MEDIA_CHANNEL_STEP', step: event.direction };
          }
          break;
        case 'retry':
          if (report.state === 'error') {
            open();
            intent = { type: 'MEDIA_RETRY' };
          }
          break;
        case 'show': show(event.overlay); break;
        case 'notice':
          if (yt) state.notice = NOTICES.includes(event.notice) ? event.notice : null;
          break;
        case 'request': request(event.intent); break;
      }
      if (intent && state.phase === 'active') touch();
      if (intent && event.type === 'swipe') state.controls_visible = false;
    }

    if (state.phase === 'exiting' && now >= state.exitAt) state = init();
    if (state.phase === 'active' && state.report.state === 'playing' &&
        !state.report.buffering && state.controls_visible && now >= state.hideAt &&
        (!state.overlay || DRAWERS.includes(state.overlay))) {
      state.controls_visible = false;
      state.bannerUntil = 0; // The bar has named the channel.
    }
    if (state.report?.state !== 'switching' && now >= state.bannerUntil) state.bannerUntil = 0;
    if (state.label && now >= state.labelUntil) state.label = 0;
    return { state, intent };
  }

  function view(model, now, times) {
    // Play has the centre while a paused video loads a new position.
    const play = model.controls_visible && model.report?.kind === 'yt' && model.report.state === 'paused';
    const spinner = model.phase === 'active' && !play && (
      (['opening', 'switching'].includes(model.report.state) && now >= model.openedAt + times.spinner) ||
      model.report.state === 'buffering' || model.report.buffering);
    const bars = model.controls_visible && !DRAWERS.includes(model.overlay);
    return { ...model, spinner, bars,
      // The buttons in the middle give way to a panel, the spinner and a notice that has its own button.
      middle: bars && !model.overlay && model.report?.kind === 'yt' && !spinner &&
        ['playing', 'paused'].includes(model.report.state) && ![NOTICES[1], NOTICES[2]].includes(model.notice),
      banner: model.phase === 'active' && model.bannerUntil > 0 && !model.controls_visible && !model.overlay,
      crossfade: model.frameAt != null && now < model.frameAt + times.fade };
  }

  globalThis.NNPlayer = { init, reduce, view };
})();
