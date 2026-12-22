/* Gate 1 screen compositions. All reports and routing come from the local study. */
(function () {
  const { el } = DS;
  const t = key => NN.t('desk.' + key);
  const bot = key => NN.t('bot.' + key);
  const box = (part, ...nodes) => el('div', { class: 'nn-desk__' + part }, ...nodes.filter(Boolean));
  const text = (value, cls = '') => el('div', { class: cls, text: value });
  const caption = value => text(value, 'bot-caption');
  const title = value => text(value, 'bot-title');
  const btn = (icon, label, onClick, disabled = false, variant = 'ghost') =>
    NN.button({ icon, label, onClick, size: 'sm', variant, state: disabled ? 'disabled' : 'default' });
  const action = (icon, ariaLabel, onClick, disabled = false) =>
    NN.button({ icon, ariaLabel, onClick, size: 'sm', variant: 'ghost', state: disabled ? 'disabled' : 'default' });
  const dateLabel = (date, options) =>
    new Intl.DateTimeFormat(DS.locale(), { timeZone: 'UTC', ...options }).format(date);
  const degree = (value, decimals = 0) => value == null ? '—' : NN.num(value, decimals) + '°';
  const skyIcons = {
    partly: 'partly_cloudy_day', clear: 'sunny', cloudy: 'cloud', rain: 'rainy',
    fog: 'foggy', storm: 'thunderstorm', snow: 'weather_snowy', unknown: 'help',
  };
  function voice(s) {
    const key = Chatbot.voice(s);
    return NN.statusDot({ label: bot(key), status: key === 'fatal' ? 'critical' :
      key === 'unreachable' ? 'offline' : key === 'idle' ? 'ok' : 'warning' });
  }
  function signal(s) {
    if (s.wifi !== 'connected') return s.wifi === 'offline' ? 'wifi_off' : 'sync';
    return !s.bars ? 'wifi' : s.bars === 4 ? 'network_wifi' : 'network_wifi_' + s.bars + '_bar';
  }
  function status(s, send, time = '', compact = false) {
    return box('status', NN.statusBar({ time, items: [
      { id: 'link', icon: signal(s), name: bot(s.wifi), label: compact ? null : bot(s.wifi),
        status: s.wifi === 'connected' ? null : 'warning' },
      { id: 'controls', icon: 'expand_more', name: t('controls'), onClick: () => send('controls') },
    ] }));
  }
  function clock(s, c) {
    const l = c.lunar, w = s.weather;
    const lunar = l ? t('lunar') + ' · ' + NN.t('bot.lunar_format', {
      day: NN.num(l.day), month: NN.num(l.month),
      year: new Intl.NumberFormat(s.locale, { useGrouping: false }).format(l.year),
    }) + (l.leap ? ' · ' + bot('leap') : '') : bot('noLunar');
    const time = box('time', c.time ? text(c.time, 'bot-time') : title(bot(s.clock.state)),
      c.date && text(c.date), caption(lunar));
    const weather = box('weather');
    if (['fresh', 'stale'].includes(w.state)) {
      weather.append(box('row', NN.icon(skyIcons[w.sky], 'nn-desk__sky'),
        text(degree(w.current, 1) + 'C', 'nn-desk__temp')), text(bot(w.sky)),
        caption([bot('low'), degree(c.low), ' · ', bot('high'), degree(c.high)].join(' ')));
      if (w.state === 'stale')
        weather.append(NN.statusDot({ status: 'warning', label: bot('stale') + ' · ' + w.updated }));
    } else weather.append(text(bot(w.state)));
    const days = box('forecast');
    days.setAttribute('aria-label', t('forecast'));
    for (let i = 1; i <= 4; i++) {
      const date = c.date && new Date(s.clock.local + 'T00:00:00Z');
      if (date) date.setUTCDate(date.getUTCDate() + i);
      const item = date && s.forecast.find(f => f.date === date.toISOString().slice(0, 10));
      const label = date ? dateLabel(date, { weekday: 'short' }) : '—';
      const day = box('day', box('row', item && NN.icon(skyIcons[item.sky], 'nn-desk__symbol'),
        caption(label)), text(item ? degree(item.min) + ' – ' + degree(item.max) : '—'));
      if (item) day.setAttribute('aria-label', label + ' · ' + bot(item.sky) + ' · ' + day.lastChild.textContent);
      days.append(day);
    }
    return box('clock', box('now', time, weather), days);
  }

  function calendar(s, send, c) {
    const { start, days, source } = s.months[s.month];
    const name = s.locale === 'vi'
      ? t('month') + ' ' + NN.num(start.getUTCMonth() + 1) + ' / ' + new Intl.NumberFormat(s.locale, { useGrouping: false }).format(start.getUTCFullYear())
      : dateLabel(start, { month: 'long', year: 'numeric' });
    const bar = box('bar',
      action('chevron_left', NN.t('calendar.prev'), () => send('month', -1), !s.month),
      title(name),
      action('chevron_right', NN.t('calendar.next'), () => send('month', 1), s.month === s.months.length - 1),
      btn(null, t('today'), () => send('today'), false, 'secondary'),
      box('grow'), source ? caption(source) : status(s, send, c.time, true));
    const table = el('table', { class: 'nn-desk__days', 'aria-label': name });
    const labels = el('tr');
    for (let d = 0; d < 7; d++) {
      labels.append(el('th', { scope: 'col', class: 'bot-caption',
        text: dateLabel(new Date(Date.UTC(2026, 0, 5 + d)), { weekday: 'short' }) }));
    }
    const body = el('tbody');
    table.append(el('thead', {}, labels), body);
    const offset = (start.getUTCDay() + 6) % 7;
    for (let index = 0; index < Math.ceil((offset + days.length) / 7) * 7; index++) {
      if (index % 7 === 0) body.append(el('tr'));
      const cell = el('td');
      body.lastChild.append(cell);
      const record = days[index - offset];
      if (!record) continue;
      const { date, lunar } = record;
      const today = date === s.clock.local;
      const number = box('date', NN.num(index - offset + 1));
      if (today) number.setAttribute('aria-current', 'date');
      if (lunar && !source) {
        const first = lunar.day === 1;
        const value = NN.num(lunar.day) + (first ? '/' + NN.num(lunar.month) : '');
        number.append(el('small', { class: 'bot-caption', 'data-first': first,
          'aria-label': t('lunar') + ' ' + value, text: value }));
      }
      cell.append(number);
    }
    return [bar, table];
  }

  function home(s, send) {
    const c = Chatbot.home(s);
    const [bar, main] = s.calendar && c.date ? calendar(s, send, c) :
      [box('bar', voice(s), box('grow'), status(s, send)),
        s.calendar ? box('center', title(bot(s.clock.state))) : clock(s, c)];
    const view = box('home', bar, main, footer(s, send));
    view.dataset.screen = 'home';
    return view;
  }

  function footer(s, send) {
    const lock = Chatbot.locked(s);
    const home = s.route === 'home';
    const first = s.route === 'chat' ? 'home' : 'chat';
    const second = s.route === 'settings' ? 'home' : 'settings';
    const clock = home && s.calendar;
    const marks = home && box('marks', ...[false, true].map(second => el('span', {
      class: 'nn-desk__mark', 'aria-current': s.calendar === second ? 'page' : null,
      'aria-label': t(second ? 'calendar' : 'clock'),
    })));
    return box('footer',
      box('row', btn(first, bot(first), () => send('open', first), lock),
        action(second, bot(second), () => send('open', second), lock)),
      marks,
      box('row', btn(clock ? 'schedule' : 'calendar_month', t(clock ? 'clock' : 'calendar'),
        () => send('open', clock ? 'clock' : 'calendar'), lock),
        btn('apps', t('apps'), () => send('apps'), lock, 'secondary')));
  }

  function launcher(s, send) {
    const page = s.appPage;
    const body = box('grid', ...s.apps.slice(page * 8, page * 8 + 8).map(({ icon, label, id }) =>
      NN.button({ icon, label, size: 'lg', variant: 'secondary', onClick: () => send('open', id) })));
    const pages = Math.ceil(s.apps.length / 8);
    const connected = s.wifi === 'connected';
    return box('apps', NNAppHeader.create({ title: t('apps'), onBack: () => send('back'),
      status: NNAppHeader.status({ time: Chatbot.home(s).time, onControls: () => send('controls'),
        network: { icon: signal(s), name: bot(s.wifi), label: connected ? null : bot(s.wifi),
          status: connected ? null : 'warning' } }) }),
      pages ? body : box('center', NN.emptyState({ icon: 'apps', title: t('empty') })),
      pages > 1 && box('row nn-desk__pager',
        action('chevron_left', t('previous'), () => send('more', -1), !page),
        caption(NN.num(page + 1) + ' / ' + NN.num(pages)),
        action('chevron_right', t('next'), () => send('more', 1), page === pages - 1)));
  }

  function controls(s, send) {
    const save = key => value => send('adjust', { key, value });
    const range = (key, icon, label) => {
      const pending = s.pending[key], value = pending?.value ?? s[key];
      const percent = v => v == null ? '—' : NN.num(v) + '%';
      const readout = text(percent(value));
      const slider = NN.slider({ label, unit: '%', value: value ?? 0, step: key === 'volume' ? s.step : 1,
        min: key === 'volume' ? s.min : 0, max: key === 'volume' ? s.max : 100,
        state: pending || value == null || s.operation ? 'disabled' : 'default',
        onInput: v => { readout.textContent = percent(v); }, onChange: save(key) });
      return box('range', box('row', NN.icon(icon, 'bot-title'), box('grow', label),
        pending && caption(bot('saving')), value == null && caption(t('unavailable')), readout), slider);
    };
    const mute = NN.toggle({ label: t('mute'), checked: s.pending.muted?.value ?? s.muted,
      state: s.muted == null || s.operation ? 'disabled' : s.pending.muted ? 'pending' : 'default',
      onToggle: save('muted') });
    const tile = props => NN.list({ items: [NN.listItem(props)] });
    const header = box('bar', title(Chatbot.home(s).time || '—'), box('grow', t('controls')),
      s.saveError ? NN.statusDot({ status: 'critical', label: bot('saveError') }) : voice(s),
      action('close', NN.t('close'), () => send('back')));
    const panel = box('panel', header,
      box('controls', range('volume', s.muted ? 'volume_off' : 'volume_up', bot('volume')),
        range('brightness', 'brightness_6', t('brightness'))),
      box('tiles',
        tile({ title: t('mute'), subtitle: s.pending.muted ? bot('saving') : s.muted == null ?
          t('unavailable') : t(s.muted ? 'on' : 'off'), trailing: mute }),
        tile({ icon: signal(s), title: bot(s.wifi), subtitle: s.ssid || bot('setup'),
          status: s.wifi !== 'connected' ? 'warning' : null, interactive: true,
          disabled: !!s.operation, onClick: () => send('open', 'wifi') }),
        tile({ title: t('screen'), icon: 'bedtime', subtitle: t('unavailable'), disabled: true })),
      box('handle'));
    panel.setAttribute('role', 'dialog');
    panel.setAttribute('aria-label', t('controls'));
    return [box('shade'), panel];
  }

  const route = document.getElementById('route');
  const apps = document.getElementById('launcher');
  const panel = document.getElementById('controls');
  window.renderNavigation = (s, send) => {
    route.inert = s.appsOpen || s.panel;
    route.setAttribute('aria-hidden', String(route.inert));
    route.classList.toggle('bot', s.route !== 'home');
    if (s.route === 'home') {
      route.replaceChildren(home(s, send));
      renderChatbot.confirmWifi(route, s, send);
    } else renderChatbot(route, s, send);
    apps.inert = s.panel;
    apps.setAttribute('aria-hidden', String(apps.inert));
    apps.hidden = !s.appsOpen;
    apps.replaceChildren(...(s.appsOpen ? [launcher(s, send)] : []));
    panel.hidden = !s.panel;
    panel.replaceChildren(...(s.panel ? controls(s, send) : []));
  };
  renderNavigation.footer = footer;
})();
