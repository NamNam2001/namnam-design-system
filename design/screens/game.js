/* The game screen: keys at both sides of a picture that the UI does not draw. The twin of ui-embedded/app/nn_game_pad.c and
   nn_chat_game.c. On the panel the firmware reads the touches and holds EXIT; here this file plays both parts. */
(function () {
  const HOLD_MS = 1000; // As the firmware does.
  const KEYS = ['up', 'down', 'left', 'right', 'fire', 'soft-left', 'soft-right', 'exit'];
  const SYMBOLS = { up: 'keyboard_arrow_up', down: 'keyboard_arrow_down', left: 'keyboard_arrow_left', right: 'keyboard_arrow_right',
    'soft-left': 'horizontal_rule', 'soft-right': 'horizontal_rule' };
  const FAILURES = { memory: 'gameMemory', busy: 'gameBusy', file: 'gameFile', stopped: 'gameStopped' };
  const t = key => NN.t('desk.' + key);
  const el = DS.el;

  function mount(host, { panel, onLeave }) {
    let caps = {}, hold = 0;
    const fingers = new Map(); // Pointer to the keys that it presses.

    function cap(key) {
      const face = SYMBOLS[key] ? el('span', { class: 'nn-game__symbol material-symbols-rounded', 'aria-hidden': 'true', text: SYMBOLS[key] })
        : el('span', { text: key === 'fire' ? 'OK' : t('gameExit') });
      caps[key] = el('div', { class: 'nn-game__key', 'data-key': key }, face);
      return caps[key];
    }
    /* The direction pad presses two keys in its corners. The other keys take the area around them. */
    function under(x, y) {
      const box = host.getBoundingClientRect(), at = key => caps[key].getBoundingClientRect();
      const exit = at('exit'), soft = at('soft-left').top - (at('soft-left').top - at('down').bottom) * 0.7;
      const side = at('right').right + at('left').left - box.left;
      if (x < side) {
        if (y >= soft) return ['soft-left'];
        return [y < at('left').top && 'up', y >= at('left').bottom && 'down', x < at('up').left && 'left', x >= at('up').right && 'right'].filter(Boolean);
      }
      if (x < box.right - (side - box.left)) return [];
      if (y < exit.bottom + exit.top - box.top) return ['exit'];
      return [y >= soft ? 'soft-right' : 'fire'];
    }
    function paint() {
      const pressed = new Set([...fingers.values()].flat());
      for (const key of KEYS) caps[key].toggleAttribute('data-pressed', pressed.has(key) || (key === 'exit' && 'hint' in caps.exit.dataset));
    }
    function hint(on) {
      caps.exit.toggleAttribute('data-hint', on);
      caps.exit.firstChild.textContent = t(on ? 'gameHold' : 'gameExit');
    }
    function touch(e) {
      const before = (fingers.get(e.pointerId) ?? []).includes('exit');
      const keys = e.type === 'pointerdown' || (e.type === 'pointermove' && fingers.has(e.pointerId)) ? under(e.clientX, e.clientY) : null;
      if (keys) fingers.set(e.pointerId, keys);
      else if (e.type !== 'pointermove') fingers.delete(e.pointerId);
      else return;
      const now = !!keys?.includes('exit');
      if (now && !before) {
        clearTimeout(hold);
        hold = setTimeout(() => { hide(); onLeave(); }, HOLD_MS);
      } else if (before && !now) {
        clearTimeout(hold);
        hint(true);
        hold = setTimeout(() => { hint(false); paint(); }, HOLD_MS);
      }
      paint();
    }
    for (const type of ['pointerdown', 'pointermove', 'pointerup', 'pointercancel']) host.addEventListener(type, touch);

    function show() {
      host.replaceChildren(
        el('div', { class: 'nn-game__side' }, el('div', { class: 'nn-game__pad' }, ...KEYS.slice(0, 4).map(cap)), cap('soft-left')),
        el('div', { class: 'nn-game__picture', role: 'status', text: t('gameOpening') }),
        el('div', { class: 'nn-game__side' }, cap('exit'), cap('fire'), cap('soft-right')));
      host.hidden = false;
    }
    function hide() {
      clearTimeout(hold);
      fingers.clear();
      caps = {};
      host.hidden = true;
      host.replaceChildren();
    }
    function failed(reason) {
      if (!host.hidden) { hide(); onLeave(); }
      NN.toast({ status: 'error', icon: 'warning', text: t(FAILURES[reason]) }).show({ host: panel });
    }
    return { show, hide, failed, get active() { return !host.hidden; } };
  }
  window.NNGameScreen = { mount, FAILURES: Object.keys(FAILURES) };
})();
