/* TV parts of the media screen: filters, tiles, player bars, banner, channel drawer and popovers. Every function
 * reads a context that the media screen owns: { channels, device, tv, filter, send(intent), show(overlay), ... }. */
(function () {
  'use strict';

  const el = DS.el;
  const t = (key, values) => NN.t('media.' + key, values);
  const box = (part, ...children) => el('div', { class: 'nn-media__' + part }, ...children);
  const SLEEP_MINUTES = [0, 15, 30, 60];
  const SCHEDULE_ACTION = 'schedule';

  const groupLabel = (group) => {
    const key = NNTvGuide.groupKey(group);
    return key ? t('group.' + key) : group;
  };

  const sameFilter = (a, b) => a === b || (a?.group !== undefined && a.group === b?.group);

  function chips(ctx, onChange) {
    const options = [{ value: 'all', label: t('all') }, { value: 'favorites', label: t('favorites'), icon: 'star' },
      ...NNTvGuide.groups(ctx.channels).map((group) => ({ value: { group }, label: groupLabel(group) }))];
    return NN.chips({ label: t('channels'), options, onChange,
      value: options.find(({ value }) => sameFilter(value, ctx.filter))?.value ?? 'all' });
  }

  function content(ctx, channel, currentId) {
    return { number: channel.number, name: channel.name, meta: channel.now ?? groupLabel(channel.group),
      progress: NNTvGuide.progress(channel, ctx.device?.now_s), favorite: ctx.tv.favorites.includes(channel.id),
      current: channel.id === currentId };
  }

  /** Tiles for every channel. update() works in place, so scrolling, focus and pictures stay. */
  function channels(ctx, { layout, className, current, onOpen }) {
    const tiles = ctx.channels.map((channel) => [channel, NN.channelTile({ layout, ...content(ctx, channel, current()),
      onOpen: (image) => onOpen(channel, image) })]);
    const empty = box('empty', NN.emptyState({ icon: 'star', title: t('no_favorites'), body: t('no_favorites_hint') }));
    const root = el('div', { class: className }, ...tiles.map(([, tile]) => tile), empty);
    root.update = () => {
      let shown = 0;
      tiles.forEach(([channel], i) => {
        const fresh = ctx.channels.find(({ id }) => id === channel.id) ?? channel;
        const tile = tiles[i][1];
        tile.update(content(ctx, fresh, current()));
        tile.hidden = !NNTvGuide.matches(fresh, ctx.filter, ctx.tv.favorites);
        shown += !tile.hidden;
      });
      empty.hidden = shown > 0;
    };
    root.current = () => tiles.find(([{ id }]) => id === current())?.[1];
    root.update();
    return root;
  }

  // ------------------------------------------------------------- Player bars

  const steps = (ctx, direction) => () => ctx.dispatch({ type: 'step', direction });

  function star(ctx, id) {
    return NN.mediaAction({ glyph: 'star', ariaLabel: t('favorite'), favorite: ctx.tv.favorites.includes(id),
      onClick: () => ctx.send({ type: 'MEDIA_FAVORITE', id, favorite: !ctx.tv.favorites.includes(id) }) });
  }

  /** Programme and minutes left, in one line. */
  function programme(ctx, channel) {
    const left = NNTvGuide.minutesLeft(channel, ctx.device?.now_s);
    const now = channel.now ?? groupLabel(channel.group);
    return left === null ? now : now + ' \u00b7 ' + t('minutes_left', { n: NN.num(left) });
  }

  function bottom(ctx, view) {
    const last = ctx.tv.last_id;
    const usable = last && last !== view.report.id;
    const panel = (glyph, label, overlay) => NN.mediaAction({ glyph, label: t(label),
      expanded: view.overlay === overlay || (overlay === 'more' && view.overlay === SCHEDULE_ACTION),
      onClick: () => ctx.show(overlay) });
    return box('bottom', panel('list', 'channels', 'channels'),
      NN.mediaAction({ glyph: 'skip_previous', label: t('step_back'), onClick: steps(ctx, -1) }),
      NN.mediaAction({ glyph: 'skip_next', label: t('step'), onClick: steps(ctx, 1) }),
      NN.mediaAction({ glyph: 'swap_horiz', label: t('recent'), state: usable ? 'default' : 'disabled',
        onClick: () => ctx.send({ type: 'MEDIA_LAST_CHANNEL', id: last }) }),
      panel(ctx.device?.muted ? 'volume_off' : 'volume_up', 'volume', 'volume'), panel('more_horiz', 'more', 'more'));
  }

  function banner(ctx, channel) {
    return box('banner', el('strong', { class: 'nn-media__banner-number', text: NN.num(channel.number) }),
      box('labels', el('strong', { text: channel.name }), el('span', { text: channel.now ?? groupLabel(channel.group) })));
  }

  // ------------------------------------------------------------- Channel drawer

  /** paged: buttons and flicks move by a whole page; otherwise the list scrolls. */
  function drawer(screen, { currentId, onClose }) {
    // Its own filter, so the list behind the player keeps the one the viewer chose there.
    const ctx = Object.assign(Object.create(screen), { filter: 'all' });
    const ghost = (icon, ariaLabel, onClick) => NN.button({ icon, ariaLabel, size: 'sm', variant: 'ghost', onClick });
    const list = channels(ctx, { layout: 'row', className: 'nn-media__rows', current: currentId,
      onOpen: ({ id }) => ctx.send({ type: 'MEDIA_TUNE', id }) });
    const page = (direction) => { list.scrollTop += direction * list.clientHeight; };
    const filter = chips(ctx, (value) => {
      ctx.filter = value;
      list.update();
      list.scrollTop = 0;
      reveal();
    });
    const root = box('drawer', box('drawer-head', el('strong', { text: t('choose') }),
      ...(ctx.paged ? [ghost('keyboard_arrow_up', t('page_up'), () => page(-1)),
        ghost('keyboard_arrow_down', t('page_down'), () => page(1))] : []), ghost('close', t('close'), onClose)),
    filter, list);
    const reveal = () => list.current()?.scrollIntoView({ block: 'center' });
    list.dataset.mode = ctx.paged ? 'paged' : 'scroll';
    if (ctx.paged) {
      let from = null;
      list.addEventListener('pointerdown', (event) => { from = event.clientY; });
      list.addEventListener('pointerup', (event) => {
        const travel = parseFloat(getComputedStyle(list).getPropertyValue('--nn-gesture-travel'));
        const moved = event.clientY - from;
        if (Math.abs(moved) >= travel) page(-Math.sign(moved));
      });
    }
    root.update = list.update;
    root.reveal = reveal;
    return root;
  }

  // ------------------------------------------------------------- Popovers

  function level(ctx, key, label, type) {
    const at = () => ctx.device[key];
    const percent = (value) => NN.num(value) + '%';
    const readout = el('span', { class: 'nn-media__readout', text: percent(at().value) });
    const slider = NN.slider({ label, min: at().min, max: at().max, step: at().step, value: at().value,
      state: at().ready ? 'default' : 'disabled', onInput: (value) => { readout.textContent = percent(value); },
      onChange: (value) => ctx.send({ type, value }) });
    const update = () => {
      if (slider.dataset.state === 'pressed') return;
      slider.setValue(at().value);
      readout.textContent = percent(at().value);
    };
    return { nodes: [slider, readout], update };
  }

  function volume(ctx) {
    const mute = NN.button({ icon: 'volume_up', ariaLabel: NN.t('desk.mute'), size: 'sm', variant: 'ghost',
      onClick: () => ctx.send({ type: 'MEDIA_MUTE', muted: !ctx.device.muted }) });
    const { nodes, update } = level(ctx, 'volume', t('volume'), 'MEDIA_VOLUME');
    return { nodes: [box('line', mute, ...nodes)], update: () => {
      mute.firstElementChild.textContent = ctx.device.muted ? 'volume_off' : 'volume_up';
      mute.setAttribute('aria-pressed', String(ctx.device.muted));
      update();
    } };
  }

  function more(ctx) {
    const left = el('span', { class: 'nn-media__caption' });
    const sleep = NN.segmented({ label: t('sleep'), fill: true, value: ctx.tv.sleep_minutes,
      options: SLEEP_MINUTES.map((value) => ({ value, label: value ? NN.num(value) : NN.t('desk.off') })),
      onChange: (minutes) => ctx.send({ type: 'MEDIA_SLEEP', minutes }) });
    const light = level(ctx, 'brightness', NN.t('desk.brightness'), 'MEDIA_BRIGHTNESS');
    const update = () => {
      const { sleep_end_s: end, sleep_minutes: minutes } = ctx.tv;
      const now = ctx.device.now_s;
      left.textContent = end && end > now ? t('sleep_left', { n: NN.num(Math.ceil((end - now) / 60)) }) : t('sleep_unit');
      sleep.setValue(minutes);
      light.update();
    };
    return { update, nodes: [
      box('line', NN.icon('bedtime', 'nn-media__glyph'), el('span', { class: 'nn-media__grow', text: t('sleep') }), left),
      sleep, NN.listItem({ icon: 'calendar_month', title: t('schedule'), interactive: true,
        onClick: () => ctx.show(SCHEDULE_ACTION) }),
      box('line', NN.icon('brightness_6', 'nn-media__glyph'), ...light.nodes)] };
  }

  function schedule(ctx, channel) {
    const head = box('line', NN.button({ icon: 'arrow_back', ariaLabel: t('back'), size: 'sm', variant: 'ghost',
      onClick: () => ctx.show('more') }), el('strong', { text: t('schedule_of', { name: channel.name }) }));
    const body = box('programmes');
    const paint = () => {
      const { state, items } = ctx.schedule;
      const now = ctx.device.now_s;
      if (state !== 'ready') {
        body.replaceChildren(NN.emptyState({ kind: state,
          title: state === 'error' ? t('error') : state === 'loading' ? NN.t('desk.loading') : t('no_schedule'),
          action: state === 'error' ? { label: t('retry'), onClick: () => ctx.send({ type: 'MEDIA_SCHEDULE', id: channel.id }) }
            : undefined }));
        return;
      }
      body.replaceChildren(...items.map(({ title, start_s, end_s }) => {
        const row = box('programme', el('time', { text: NNTvGuide.clock(start_s, ctx.device.utc_offset_minutes) }),
          el('span', { class: 'nn-media__grow', text: title }));
        if (start_s <= now && (end_s === null || now < end_s)) {
          row.setAttribute('aria-current', 'true');
          row.append(NN.icon('equalizer', ''));
        }
        return row;
      }));
    };
    let shown;
    return { nodes: [head, body], update: () => {
      if (shown === ctx.schedule) return;
      shown = ctx.schedule;
      paint();
    } };
  }

  function popover(ctx, overlay, channel) {
    const { nodes, update } = { volume, more, schedule }[overlay](ctx, channel);
    const root = box('popover', ...nodes);
    root.update = update;
    update();
    return root;
  }

  globalThis.NNMediaTv = { chips, channels, star, programme, bottom, banner, drawer, popover };
})();
