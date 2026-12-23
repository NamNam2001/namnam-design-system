/* YouTube parts of the media screen: topics, cards, the middle and the bar of the player, notices and the drawer with the
 * next videos. They read the context that the media screen owns, like media-tv.js. */
(function () {
  'use strict';

  const el = DS.el;
  const t = (key, values) => NN.t('media.' + key, values);
  const box = (part, ...children) => el('div', { class: 'nn-media__' + part }, ...children);
  const SUGGESTED = '', RECENT = '@recent';

  // ------------------------------------------------------------- Page

  function chips(ctx, onChange) {
    return NN.chips({ label: t('topics'), value: ctx.topic, onChange, options: [
      { value: SUGGESTED, label: t('suggested') }, { value: RECENT, label: t('recent_videos'), icon: 'history' },
      ...ctx.topics.map(({ id, title }) => ({ value: id, label: title }))] });
  }

  /** Cards of the feed. update() repaints only how much was watched. */
  function cards(ctx, items, onOpen) {
    const nodes = items.map((item) => [item.id, NN.videoCard({ ...item, watched: ctx.watched(item.id),
      onOpen: (image) => onOpen(item, image) })]);
    const root = el('div', { class: 'nn-media__grid', 'data-kind': 'yt' }, ...nodes.map(([, node]) => node));
    root.shows = (other) => other.length === items.length &&
      other.every((item, i) => ['id', 'title', 'channel', 'live', 'duration_s'].every((key) => item[key] === items[i][key]));
    root.update = () => nodes.forEach(([id, node]) => node.update({ watched: ctx.watched(id) }));
    return root;
  }

  function status(ctx, state, retry) {
    const recent = state === 'empty' && ctx.topic === RECENT;
    return box('empty', NN.emptyState({ kind: state === 'empty' ? 'empty' : 'error', title: t(recent ? 'no_recent' : state),
      body: recent ? t('no_recent_hint') : undefined,
      action: state === 'empty' ? undefined : { label: t('retry'), onClick: retry } }));
  }

  // ------------------------------------------------------------- Player

  function middle(ctx, report) {
    const paused = report.state === 'paused';
    const skip = (glyph, label, direction) => NN.mediaAction({ glyph, ariaLabel: t(label), shape: 'round',
      onClick: () => ctx.dispatch({ type: 'skip', direction }) });
    const timed = report.duration_ms !== null;
    return box('center', box('middle', ...(timed ? [skip('replay_10', 'rewind', -1)] : []),
      NN.mediaAction({ glyph: paused ? 'play_arrow' : 'pause', ariaLabel: t(paused ? 'play' : 'pause'), shape: 'round-lg',
        onClick: () => ctx.dispatch({ type: 'pause' }) }), ...(timed ? [skip('forward_10', 'forward', 1)] : [])));
  }

  /** The bar. seek is the row with the position, which the screen owns, or null. update() follows the reported state. */
  function bottom(ctx, view, seek) {
    const step = (glyph, label, direction) => NN.mediaAction({ glyph, label: t(label),
      onClick: () => ctx.dispatch({ type: 'step', direction }) });
    const previous = step('skip_previous', 'previous_video', -1);
    const next = step('skip_next', 'next_video', 1);
    const autoplay = NN.mediaAction({ glyph: 'autoplay', label: t('autoplay'), on: ctx.video.autoplay,
      onClick: () => ctx.send({ type: 'MEDIA_AUTOPLAY', on: !ctx.video.autoplay }) });
    const root = box('bottom', ...(seek ? [seek] : []), box('actions', previous, next,
      NNMediaTv.panelAction(ctx, view, 'playlist_play', 'up_next', 'next'), autoplay, ...NNMediaTv.panelActions(ctx, view)));
    root.update = () => {
      previous.update({ disabled: !ctx.video.previous });
      next.update({ disabled: !ctx.video.next });
      autoplay.update({ on: ctx.video.autoplay });
    };
    root.update();
    return root;
  }

  /** One notice over the picture. update() writes the seconds in place. */
  function notice(ctx) {
    const { kind, title } = ctx.notice;
    const line = el('span', { class: 'nn-media__notice-line' });
    const words = box('notice-words');
    const root = box('notice', words);
    if (kind !== 'resumed') {
      const next = kind === 'next';
      words.append(el('strong', { text: next ? title : t('still_watching') }));
      root.append(NN.button({ label: t(next ? 'cancel' : 'continue'), size: 'sm', variant: 'secondary',
        onClick: () => ctx.send({ type: next ? 'MEDIA_CANCEL_NEXT' : 'MEDIA_STILL_WATCHING' }) }));
    }
    root.dataset.kind = kind;
    words.append(line);
    const slot = box('notice-slot', root);
    slot.setAttribute('role', 'status');
    slot.update = () => {
      const { position_ms = 0, seconds = 0 } = ctx.notice;
      line.textContent = kind === 'resumed' ? t('resumed', { time: NN.duration(position_ms) })
        : t(kind === 'next' ? 'plays_in' : 'stops_in', { n: NN.num(seconds) });
      line.hidden = kind === 'still_watching' && !seconds;
    };
    slot.update();
    return slot;
  }

  // ------------------------------------------------------------- Next videos

  function drawer(ctx, { currentId, onClose }) {
    const rows = box('rows');
    const root = box('drawer', box('drawer-head', el('strong', { text: t('up_next') }),
      NN.button({ icon: 'close', ariaLabel: t('close'), size: 'sm', variant: 'ghost', onClick: onClose })), rows);
    let shown;
    root.update = () => {
      const { nextVideos: list } = ctx;
      if (list === shown) return;
      shown = list;
      const { state, items } = list;
      rows.scrollTop = 0;
      if (state === 'ready') {
        rows.replaceChildren(...items.map((item) => NN.videoCard({ ...item, layout: 'row',
          onOpen: () => ctx.send({ type: 'MEDIA_PLAY', id: item.id }) })));
        return;
      }
      rows.replaceChildren(box('empty', NN.emptyState({ kind: state,
        title: state === 'error' ? t('error') : state === 'loading' ? NN.t('desk.loading') : t('no_next'),
        action: state === 'error' ? { label: t('retry'), onClick: () => ctx.send({ type: 'MEDIA_NEXT_LIST', id: currentId() }) }
          : undefined })));
    };
    root.reveal = () => {};
    root.update();
    return root;
  }

  globalThis.NNMediaVideo = { SUGGESTED, RECENT, chips, cards, status, middle, bottom, notice, drawer };
})();
