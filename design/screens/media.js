/* Media screen composition for the Assistant Apps launcher. */
(function () {
  'use strict';

  const t = (key) => NN.t('media.' + key);
  const el = DS.el;
  const box = (part, ...children) => el('div', { class: 'nn-media__' + part }, ...children);
  const action = (icon, ariaLabel, onClick) => NN.button({ icon, ariaLabel, onClick, variant: 'secondary' });

  function mount(host, { videoBrightness = false, onControls = () => {} } = {}) {
    const panel = host.parentElement;
    let kind, query = '', previous, results, keys, activeImage, activeItem;
    let player = NNPlayer.init();
    let drawer, popover, popoverKey;
    let preview, frame, overlay, slider, elapsed, seekLabel, controlsKey;
    let pointer, singleTap, lastTap, zoom;
    let announcement, status, tv, tiles;
    const mock = NNMediaMock.create({ receive });
    const tvContext = () => ({ channels: [], filter: 'all', schedule: { state: 'loading', items: [] }, videoBrightness,
      ...mock.state(), dispatch,
      send: (intent) => (player.phase === 'active' ? dispatch({ type: 'request', intent }) : mock.send(intent)),
      show: (overlay) => dispatch({ type: 'show', overlay }) });
    const mediaToken = (name) => parseFloat(getComputedStyle(host).getPropertyValue('--nn-' + name));
    const timing = () => ({
      controls: mediaToken('motion-duration-video-controls'), spinner: mediaToken('motion-duration-video-spinner'),
      zoom: mediaToken('motion-duration-zoom'), fade: mediaToken('motion-duration-exit'),
      label: mediaToken('motion-duration-video-label'), banner: mediaToken('motion-duration-video-banner'),
    });

    function art(className, type) {
      return el('div', { class: className, 'aria-hidden': 'true' }, NN.icon(type === 'tv' ? 'tv' : 'play_circle'));
    }

    function search(value) {
      query = value.trim();
      keys.hidden = true;
      mock.send({ type: 'MEDIA_SEARCH', q: query });
    }

    /* Everything behind the media screen is out of reach; under the quick controls the media screen is too. */
    function cover(controls) {
      host.inert = controls;
      for (const node of panel.children) if (node !== host && node.id !== 'controls') node.inert = true;
    }

    function browse(next, back) {
      kind = next;
      query = '';
      previous = back;
      host.hidden = false;
      cover(false);
      tv = tvContext();
      tiles = null;
      status = NNAppHeader.status({ onControls });
      const slot = [];
      keys = box('keyboard');
      keys.hidden = true;
      if (kind === 'yt') {
        const field = NN.input({ placeholder: t('search'), maxLength: 100, virtualKeyboard: true, onSubmit: search,
          onInput: (value) => { clear.hidden = !value; } });
        field.control.setAttribute('aria-label', t('search'));
        field.control.addEventListener('focus', () => { keys.hidden = false; });
        const clear = action('close', NN.t('clearText'), () => {
          field.setValue('');
          clear.hidden = true;
          search('');
        });
        clear.hidden = true;
        keys.append(NN.keyboard({ target: field.control, doneLabel: 'Enter' }));
        slot.push(field, clear);
      }
      results = box('results');
      announcement = box('announcement');
      announcement.setAttribute('role', 'status');
      const catalog = el('section', { class: 'nn-media__catalog', 'data-kind': kind },
        NNAppHeader.create({ title: kind === 'yt' ? 'YouTube' : t('tv'), onBack: leave, slot, status }), results);
      host.replaceChildren(catalog, keys, announcement);
      showDevice();
      mock.list(kind);
    }

    function leave() {
      if (player.phase === 'active') return dispatch({ type: 'close' });
      if (player.phase === 'exiting') return;
      if (keys && !keys.hidden) { keys.hidden = true; return; }
      host.hidden = true;
      host.replaceChildren();
      previous?.();
    }

    function showDevice() {
      const { now_s, utc_offset_minutes, online } = tv.device;
      status.update({ time: now_s === null ? '' : NNTvGuide.clock(now_s, utc_offset_minutes), items: [
        { id: 'link', icon: online ? 'wifi' : 'wifi_off', name: online ? NN.t('desk.wifi') : t('offline'),
          status: online ? null : 'warning' },
        { id: 'controls', icon: 'tune', name: NN.t('desk.controls'), onClick: onControls }] });
    }

    /* Device and TV reports work in place: no tile, scroll position or open popover is rebuilt. */
    function receiveState({ device, tv: state }) {
      if (!tv) return;
      Object.assign(tv, { device, tv: state });
      showDevice();
      tiles?.update();
      drawer?.update();
      popover?.update();
      controlsKey = null;
      if (player.phase === 'active') dispatch({ type: 'tick' });
    }

    function showChannels(event) {
      const same = tiles && event.items.length === tv.channels.length &&
        event.items.every(({ id }, i) => id === tv.channels[i].id);
      tv.channels = event.items;
      if (same) return tiles.update();
      tiles = NNMediaTv.channels(tv, { className: 'nn-media__grid', current: () => tv.tv.last_id, onOpen: open });
      tiles.dataset.kind = 'tv';
      const filters = box('chips', NNMediaTv.chips(tv, (filter) => {
        tv.filter = filter;
        tiles.update();
        results.scrollTop = 0;
      }));
      host.querySelector('.nn-media__chips')?.remove();
      results.before(filters);
      results.replaceChildren(tiles);
    }

    function open(item, image) {
      if (player.phase !== 'closed') return;
      activeImage = image;
      activeItem = { ...item };
      const r = image.getBoundingClientRect();
      const clip = results.getBoundingClientRect();
      const p = host.getBoundingClientRect();
      const top = Math.max(r.top, clip.top);
      const bottom = Math.min(r.bottom, clip.bottom);
      announcement.textContent = '';
      dispatch({ type: 'open', kind, id: item.id, source_rect: {
        x: Math.round(r.x - p.x), y: Math.round(top - p.y),
        width: Math.round(r.width), height: Math.max(1, Math.round(bottom - top)),
      } });
    }

    function receive(event) {
      if (event.type === 'state') return receiveState(event);
      if (event.type === 'schedule') {
        if (event.id === player.report?.id) tv.schedule = { state: event.state, items: event.items };
        return popover?.update();
      }
      if (event.type === 'player') {
        if (event.report) dispatch({ type: 'report', report: event.report });
        return;
      }
      if (event.kind !== kind || host.hidden || player.phase !== 'closed') return;
      if (tiles && event.state === 'loading') return;
      if (kind === 'tv' && event.state === 'ready') return showChannels(event);
      tiles = null;
      host.querySelector('.nn-media__chips')?.remove();
      const grid = box('grid');
      grid.dataset.kind = kind;
      if (event.state === 'loading') {
        grid.setAttribute('aria-busy', 'true');
        for (let i = 0; i < (kind === 'yt' ? 6 : 12); i++) {
          grid.append(box('skeleton', NN.skeleton({ shape: 'block' }), NN.skeleton()));
        }
      } else if (event.state === 'ready') {
        grid.append(...event.items.map((item) => NN.videoCard({ ...item, onOpen: (image) => open(item, image) })));
      } else {
        results.replaceChildren(box('empty', NN.emptyState({
          kind: event.state === 'offline' ? 'error' : event.state === 'error' ? 'error' : 'empty',
          title: t(event.state),
          action: event.state === 'empty' ? undefined : { label: t('retry'), onClick: () => mock.send({ type: 'MEDIA_RETRY' }) },
        })));
        return;
      }
      results.replaceChildren(grid);
    }

    function sourceVisible() {
      if (!activeImage?.isConnected) return false;
      const r = activeImage.getBoundingClientRect();
      const clip = results.getBoundingClientRect();
      return r.y >= clip.y && r.bottom <= clip.bottom;
    }

    function motion(reverse, visible, times) {
      if (!visible) {
        if (reverse) preview.animate([{ opacity: 1 }, { opacity: 0 }], { duration: times.fade, fill: 'forwards' });
        return;
      }
      const image = activeImage.getBoundingClientRect();
      const viewport = frame.getBoundingClientRect();
      const move = 'translate(' + (image.x - viewport.x) + 'px,' + (image.y - viewport.y) + 'px) ' +
        'scale(' + image.width / viewport.width + ',' + image.height / viewport.height + ')';
      const neutral = 'translate(0,0) scale(1)';
      zoom?.remove();
      zoom = art('nn-media__zoom', kind);
      Object.assign(zoom.style, { top: frame.offsetTop - frame.offsetHeight / 2 + 'px',
        transformOrigin: 'top left', transform: 'none' });
      preview.append(zoom);
      zoom.animate(reverse ? [{ transform: neutral }, { transform: move }] :
        [{ transform: move }, { transform: neutral }], { duration: times.zoom, fill: 'forwards',
        easing: getComputedStyle(host).getPropertyValue('--nn-motion-easing-standard').trim() || 'ease-out' });
    }

    function mountPlayer(times) {
      controlsKey = null;
      frame = art('nn-media__frame', kind);
      overlay = box('overlay');
      preview = box('player', box('surface', frame), overlay);
      preview.setAttribute('role', 'region');
      preview.setAttribute('aria-label', kind === 'yt' ? 'YouTube' : t('tv'));
      host.append(preview);
      host.firstElementChild.inert = true;
      motion(false, sourceVisible(), times);
      preview.addEventListener('pointerdown', (event) => {
        if (!event.isPrimary || event.target.closest('button,[role=slider],.nn-media__drawer,.nn-media__popover')) return;
        pointer = { x: event.clientX, y: event.clientY, id: event.pointerId };
        preview.setPointerCapture(event.pointerId);
      });
      preview.addEventListener('pointercancel', () => { pointer = null; });
      preview.addEventListener('pointerup', (event) => {
        if (pointer?.id !== event.pointerId) return;
        const dy = event.clientY - pointer.y, dx = event.clientX - pointer.x;
        pointer = null;
        if (Math.abs(dy) >= mediaToken('gesture-travel') && Math.abs(dx) <= mediaToken('gesture-cross')) {
          if (kind === 'tv') dispatch({ type: 'swipe', direction: -Math.sign(dy) });
          else if (dy > 0) dispatch({ type: 'close' });
          return;
        }
        if (Math.max(Math.abs(dx), Math.abs(dy)) > mediaToken('gesture-cross')) return;
        const r = preview.getBoundingClientRect();
        const fraction = (event.clientX - r.x) / r.width;
        const side = fraction < 1 / 3 ? -1 : fraction > 2 / 3 ? 1 : 0;
        if (kind === 'yt' && side && lastTap === side && singleTap) {
          clearTimeout(singleTap);
          singleTap = null;
          lastTap = null;
          dispatch({ type: 'skip', direction: side });
        } else {
          clearTimeout(singleTap);
          lastTap = side;
          singleTap = setTimeout(() => {
            singleTap = null;
            dispatch({ type: 'toggle-controls' });
          }, kind === 'yt' && side ? times.zoom : 0);
        }
      });
    }

    /* The drawer and the popover live on across repaints of the bars. */
    function panels(view, row) {
      const wanted = view.overlay && view.overlay !== 'channels' ? view.overlay + (view.overlay === 'schedule' ? row.id : '') : null;
      if (view.overlay !== 'channels') drawer = null;
      else if (drawer) drawer.update();
      else {
        drawer = NNMediaTv.drawer(tv, { currentId: () => player.report?.id,
          onClose: () => dispatch({ type: 'show', overlay: 'channels' }) });
      }
      if (wanted !== popoverKey) popover = wanted && NNMediaTv.popover(tv, view.overlay, row);
      popoverKey = wanted;
      return [drawer, popover].filter(Boolean);
    }

    function paint(now, times) {
      const view = NNPlayer.view(player, now, times);
      if (view.phase === 'closed') {
        if (preview) {
          preview.remove();
          preview = zoom = drawer = popover = popoverKey = null;
          host.firstElementChild.inert = false;
          if (kind === 'tv') mock.list('tv');
        }
        return;
      }
      if (view.phase === 'exiting') return;
      const { report } = view;
      const row = report.kind === 'tv' ? tv.channels.find(({ id }) => id === report.id) ?? activeItem : activeItem;
      overlay.dataset.playerState = report.state;
      overlay.dataset.overlay = view.overlay ?? '';
      const key = [report.id, report.state, report.duration_ms, view.bars, view.banner, view.overlay, view.spinner].join();
      if (key !== controlsKey) {
        controlsKey = key;
        slider = elapsed = null;
        const parts = [];
        if (view.bars) {
          const live = kind === 'tv' || row.live;
          const labels = box('labels', el('strong', { text: row.title ?? NN.num(row.number) + '. ' + row.name }));
          if (kind === 'tv') labels.append(el('span', { text: NNMediaTv.programme(tv, row) }));
          parts.push(box('top', NN.mediaAction({ glyph: 'arrow_back', ariaLabel: NN.t('back'),
            onClick: () => dispatch({ type: 'close' }) }), labels,
          ...(live ? [NN.badge({ text: t('live'), tone: 'critical' })] : []),
          ...(kind === 'tv' ? [NNMediaTv.star(tv, report.id)] : [])));
          const usable = ['playing', 'paused'].includes(report.state);
          if (kind === 'yt' && usable) {
            const paused = report.state === 'paused';
            parts.push(box('center', action(paused ? 'play_arrow' : 'pause', t(paused ? 'play' : 'pause'),
              () => dispatch({ type: 'pause' }))));
          }
          if (kind === 'yt' && report.duration_ms > 0) {
            elapsed = el('span');
            slider = NN.slider({ label: t('seek'), max: report.duration_ms, value: report.position_ms,
              state: usable ? 'default' : 'disabled',
              onInput: () => dispatch({ type: 'interact' }),
              onChange: (position_ms) => dispatch({ type: 'seek', position_ms }) });
            parts.push(box('bottom', elapsed, slider, el('span', { text: NN.duration(report.duration_ms) })));
          }
          if (kind === 'tv') parts.push(NNMediaTv.bottom(tv, view));
        }
        if (view.banner) parts.push(NNMediaTv.banner(tv, row));
        if (view.spinner) parts.push(box('center', NN.spinner()));
        if (report.state === 'error') {
          parts.push(box('center', NN.emptyState({ kind: 'error', title: t('error'),
            action: { label: t('retry'), onClick: () => dispatch({ type: 'retry' }) } })));
        }
        seekLabel = box('label');
        // An open panel stays in the document, or it would lose its scroll position, focus and a drag.
        const open = panels(view, row);
        for (const node of [...overlay.children]) if (!open.includes(node)) node.remove();
        overlay.prepend(...parts, seekLabel);
        overlay.append(...open.filter((node) => !node.isConnected));
        if (drawer && !drawer.dataset.shown) {
          drawer.dataset.shown = 'true';
          drawer.reveal();
        }
      }
      if (slider && slider.dataset.state !== 'pressed') slider.setValue(report.position_ms);
      if (elapsed) elapsed.textContent = NN.duration(slider.getValue());
      seekLabel.hidden = !view.label;
      seekLabel.dataset.side = view.label > 0 ? 'right' : 'left';
      if (seekLabel.dataset.value === String(view.label)) return;
      seekLabel.dataset.value = String(view.label);
      seekLabel.replaceChildren(...(view.label ? [NN.badge({
        text: (view.label > 0 ? '+' : '') + NN.num(view.label) + ' s',
      })] : []));
    }

    function dispatch(event) {
      const now = performance.now();
      const times = timing();
      const old = player;
      const visible = sourceVisible();
      const result = NNPlayer.reduce(player, { sourceVisible: visible, ...event }, now, times);
      player = result.state;
      if (old.phase === 'closed' && player.phase === 'active') mountPlayer(times);
      if (old.phase === 'active' && player.phase === 'exiting') {
        clearTimeout(singleTap);
        singleTap = null;
        overlay.replaceChildren();
        if (event.report?.state === 'ended') announcement.textContent = t('end');
        motion(true, visible, times);
        if (visible) preview.firstElementChild.style.visibility = 'hidden';
      }
      if (player.frameAt != null && old.frameAt == null && zoom) {
        const image = zoom;
        image.animate([{ opacity: 1 }, { opacity: 0 }], { duration: times.fade, fill: 'forwards' })
          .finished.then(() => { image.remove(); if (zoom === image) zoom = null; });
      }
      paint(now, times);
      if (result.intent) mock.send(result.intent);
    }

    let lastProgress = performance.now();
    setInterval(() => {
      if (player.phase !== 'closed') dispatch({ type: 'tick' });
      const now = performance.now();
      if (now - lastProgress >= 1000) {
        mock.advance(Math.floor(now - lastProgress));
        lastProgress = now;
      }
    }, 50);

    function simulate(state) {
      mock.setOnline(state !== 'offline');
      mock.setFailure(state === 'error');
      if (!kind || host.hidden) return;
      if (player.phase === 'active') {
        mock.simulate(state === 'offline' ? 'error' : state);
      } else if (['offline', 'error', 'playing'].includes(state)) {
        mock.list(kind, query);
      }
    }

    return { browse, leave, cover, mock, simulate, get active() { return !host.hidden; }, get model() { return player; } };
  }

  globalThis.NNMediaScreen = { mount };
})();
