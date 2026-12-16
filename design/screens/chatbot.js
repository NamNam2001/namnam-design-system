/* Composition only. The reducer owns validity, command state and routing. */
(function () {
  const M = window.Chatbot;
  const t = (k) => NN.t('bot.' + k);
  const box = (cls, ...nodes) => DS.el('div', { class: cls }, ...nodes.filter(Boolean));
  const text = (value, cls = '') => DS.el('div', { class: cls, text: value });
  const title = (v) => text(v, 'bot-title');
  const caption = (v) => text(v, 'bot-caption');
  const button = (key, click, icon, disabled = false, variant = 'secondary') =>
    NN.button({
      size: 'sm',
      variant,
      label: t(key),
      onClick: click,
      icon,
      state: disabled ? 'disabled' : 'default',
    });
  function indicator(s) {
    const k = M.voice(s);
    return NN.statusDot({
      status: k === 'fatal' ? 'critical' : k === 'unreachable' ? 'offline' : k === 'retryVoice' ? 'warning' : 'ok',
      label: t(k),
    });
  }
  const temperature = (n) => (n == null ? '—' : NN.num(n, 1) + ' °C');
  function home(s) {
    const c = M.home(s),
      w = s.weather,
      l = c.lunar;
    const lunar = l
      ? [
          t('lunar'),
          NN.t('bot.lunar_format', {
            day: NN.num(l.day, 0),
            month: NN.num(l.month, 0),
            year: new Intl.NumberFormat(s.locale, { useGrouping: false }).format(l.year),
          }),
          l.leap ? t('leap') : '',
        ]
          .filter(Boolean)
          .join(' · ')
      : t('noLunar');
    const left = box(
      'bot-stack bot-leading',
      c.time ? text(c.time, 'bot-time') : title(t(s.clock.state)),
      c.date && text(c.date),
      caption(lunar),
    );
    const icons = {
      clear: 'sunny',
      partly: 'partly_cloudy_day',
      cloudy: 'cloud',
      rain: 'rainy',
      storm: 'thunderstorm',
      fog: 'foggy',
      snow: 'weather_snowy',
      unknown: 'help',
    };
    const right = box('bot-stack bot-forecast');
    if (w.state === 'fresh' || w.state === 'stale') {
      right.append(
        box('bot-row', NN.icon(icons[w.sky], 'bot-weather'), text(t(w.sky))),
        text(temperature(w.current), 'bot-weather'),
      );
      for (const key of ['low', 'high'])
        right.append(box('bot-row bot-between', caption(t(key)), text(temperature(c[key]))));
      if (w.state === 'stale')
        right.append(
          NN.statusDot({ status: 'warning', label: t('stale') }),
          caption(t('updated') + ' ' + w.updated),
        );
    } else right.append(text(t(w.state)));
    return box('bot-page', box('bot-row bot-leading', left, right), indicator(s));
  }
  function chat(s, dispatch, history) {
    const stream = history || box('bot-scroll');
    stream.id = 'history';
    stream.setAttribute('role', 'log');
    const old = new Map([...stream.children].map((n) => [n.dataset.message, n]));
    const keep = new Set();
    for (const l of s.lines) {
      const key = s.session + '-' + l.id;
      const props = {
        speaker: t(l.role),
        text: l.text,
        partial: !l.final && !l.incomplete,
        suffix: l.incomplete ? t('incomplete') : l.final ? '' : '…',
      };
      let node = old.get(key);
      if (!node) {
        node = NN.bubble(props);
        node.dataset.message = key;
        stream.append(node);
      } else node.setMessage(props);
      keep.add(node);
    }
    for (const child of old.values()) if (!keep.has(child)) child.remove();
    if (!s.lines.length)
      stream.replaceChildren(
        box('bot-row bot-center bot-leading', NN.emptyState({ icon: 'chat', title: t('empty') })),
      );
    const stop =
      M.canStop(s) &&
      box(
        'bot-row bot-between',
        s.stopError ? NN.statusDot({ status: 'critical', label: t('stopError') }) : text(''),
        button(s.stop ? 'stopping' : 'interrupt', () => dispatch('interrupt'), 'stop', !!s.stop),
      );
    return box(
      'bot-page',
      box('bot-row', s.phase === 'listening' && !s.operation && NN.icon('mic', 'bot-title'), indicator(s)),
      stream,
      stop,
    );
  }
  function settings(s, dispatch) {
    const p = s.pending,
      lock = M.locked(s);
    const connected = s.wifi === 'connected';
    const id = connected ? s.ssid : s.saved;
    const inline = connected && id && new TextEncoder().encode(id).length <= 16;
    const row = NN.listItem({
      title: inline ? id : t('setup'),
      trailing: inline ? t('setup') : null,
      icon: 'wifi',
      subtitle: t(s.wifi),
      interactive: true,
      disabled: lock,
      onClick: () => dispatch('ask'),
    });
    const percent = (v) => new Intl.NumberFormat(s.locale, { style: 'percent' }).format(v / 100);
    const readout = text(s.volume == null ? t('loading') : percent(s.volume));
    const save = (key) => (value) => dispatch('save', { key, value });
    const volume = NN.slider({
      label: t('volume'),
      value: p.volume?.value ?? s.volume ?? s.min,
      min: s.min,
      max: s.max,
      step: s.step,
      state: lock || p.volume || s.volume == null ? 'disabled' : 'default',
      onInput: (v) => (readout.textContent = percent(v)),
      onChange: save('volume'),
    });
    const languages = NN.segmented({
      label: t('language'),
      options: [
        { label: t('english'), value: 'en' },
        { label: t('vietnamese'), value: 'vi' },
      ],
      value: s.locale,
      fill: true,
      disabled: lock || p.locale || !s.languageReady,
      onChange: save('locale'),
    });
    if (p.locale) languages.setPending(p.locale.value);
    const list = box(
      'bot-scroll',
      NN.list({ items: [row] }),
      !inline && caption(id ? (connected ? '' : t('saved') + ' · ') + id : t('noNetwork')),
      box('bot-row bot-between', text(t('volume')), p.volume && caption(t('saving')), readout),
      volume,
      box(
        'bot-row bot-between',
        text(t('language')),
        p.locale && caption(t('saving')),
        !s.languageReady && caption(t('loading')),
      ),
      languages,
      title(t('about')),
      text(s.metadata ? s.model || '—' : t('loading')),
      caption(t('version')),
      text(s.metadata ? s.version || t('noVersion') : t('loading')),
    );
    list.id = 'preferences';
    return box(
      'bot-page',
      box(
        'bot-row bot-between',
        title(t('settings')),
        s.saveError && NN.statusDot({ status: 'critical', label: t('saveError') }),
      ),
      list,
    );
  }
  function setup(s, dispatch) {
    const a = s.setup,
      ble = a.method === 'ble',
      phase = a.phase;
    const method = a.switchable && button(ble ? 'useQr' : 'useBle', () => dispatch('method'));
    const back = M.canCancel(s) && button('back', () => dispatch('cancel'), 'arrow_back', false, 'ghost');
    if (s.operation) return box('bot-page', NN.progress({ label: t(s.operation) }));
    if (phase === 'waiting') {
      const qr = !ble && box('bot-qr', NN.qrCode({ data: a.data, caption: t('scan') }));
      const instructions = ble
        ? [text(t('enable') + ' ' + a.app + '. ' + t('select') + ' ' + a.device + '.'), text(t('send'))]
        : [caption(t('network')), title(a.ssid), text(t('visit')), text(a.url)];
      return box(
        'bot-page',
        box(
          'bot-row bot-leading',
          qr,
          box('bot-stack bot-leading bot-instructions', box('bot-scroll', ...instructions), method),
        ),
        box('bot-row bot-between', NN.statusDot({ status: 'info', label: t('waiting') }), back),
      );
    }
    if (phase === 'success' || phase === 'failed') {
      const ok = phase === 'success';
      return box(
        'bot-page bot-center',
        NN.emptyState({
          kind: ok ? 'empty' : 'error',
          icon: ok ? 'check_circle' : 'error',
          title: ok ? t('success') + ' ' + s.ssid : t(a.reason || 'failure'),
        }),
        box(
          'bot-row',
          back,
          !ok && method,
          button(ok ? 'continue' : 'retry', () => dispatch(ok ? 'continue' : 'retry'), null, false, 'primary'),
        ),
      );
    }
    return box('bot-page', NN.progress({ label: t(phase), value: a.progress ?? null }));
  }
  function render(root, s, dispatch) {
    const prev = root.querySelector('#history');
    const tail = !prev || prev.scrollHeight - prev.clientHeight - prev.scrollTop <= 1;
    const y = prev?.scrollTop || 0,
      sy = root.querySelector('#preferences')?.scrollTop || 0;
    document.documentElement.lang = s.locale;
    const items = [
      {
        id: 'wifi',
        icon: { connected: 'wifi', offline: 'wifi_off', reconnecting: 'sync' }[s.wifi],
        label: t(s.wifi),
        status: s.wifi === 'connected' ? null : 'warning',
      },
    ];
    if (s.route === 'setup' || s.operation)
      items.unshift({
        id: 'op',
        icon: s.operation ? 'sync' : 'settings',
        label: t(s.route === 'setup' ? 'setup' : s.operation),
      });
    const bar = NN.statusBar({ time: s.route === 'home' ? '' : M.home(s).time, items });
    const nav = (route) => dispatch('nav', { route });
    const rail = NN.navRail({
      items: ['home', 'chat', 'settings'].map((id) => ({
        id,
        label: t(id),
        icon: id,
        disabled: M.locked(s) && !(id === 'settings' && M.canCancel(s)),
      })),
      current: s.route === 'setup' ? 'settings' : s.route,
      onSelect: nav,
      onReselect: nav,
    });
    const view = { home, chat, settings, setup }[s.route](s, dispatch, prev);
    view.dataset.screen = s.route;
    root.replaceChildren(bar, box('bot-layout', rail, view));
    const history = root.querySelector('#history');
    if (history) {
      history.scrollTop = tail ? history.scrollHeight : y;
      history.onscroll = () => dispatch('interact');
      history.onpointerdown = history.onscroll;
    }
    const prefs = root.querySelector('#preferences');
    if (prefs) prefs.scrollTop = sy;
    if (s.confirm) {
      const dialog = NN.dialog({
        status: 'warning',
        icon: 'warning',
        title: t('confirm'),
        body: t('warning'),
        actions: [
          { label: t('cancel'), dismiss: true, value: 'decline' },
          { label: t('setup'), variant: 'primary', value: 'confirm' },
        ],
      });
      dialog.onclose = () => {
        if (dialog.isConnected) dispatch(dialog.returnValue === 'confirm' ? 'confirm' : 'decline');
      };
      root.append(dialog);
      dialog.showModal();
    }
  }
  window.renderChatbot = render;
})();
