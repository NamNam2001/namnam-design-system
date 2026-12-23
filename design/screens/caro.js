/* The Caro screen. The host owns the game: this file shows its states and reports what the player asks for.
 * The twin of ui-embedded/app/nn_caro_app.c. */
(function () {
  'use strict';

  const t = (key, vars) => NN.t('caro.' + key, vars);
  const el = DS.el;
  const box = (part, ...children) => el('div', { class: 'nn-caro__' + part }, ...children);
  const HINTS = { won: 'again', lost: 'again', draw: 'again', failed: 'retry' };
  const LOADING = { cells: Array(NNCaro.CELLS).fill(null), phase: 'loading', level: null, last: null, line: [], canUndo: false, wins: 0, losses: 0 };

  function mount(host, { onControls = () => {}, onLeave = () => {}, device = { time: '', online: true }, createHost = NNCaroMock.create } = {}) {
    let state = LOADING, aim = NNCaro.clear(), waiting = false, parts, dialog;
    const mock = createHost({ report: receive });
    const active = () => !host.hidden;

    function receive(next) {
      state = next;
      waiting = false;
      // An aim that can still be played stays, for example when only the level is new.
      if (state.phase !== 'yours' || (aim.cell !== null && state.cells[aim.cell])) aim = NNCaro.clear();
      if (aim.before !== null && state.cells[aim.before]) aim = { ...aim, before: null };
      if (!NNCaro.running(state)) dialog?.close(); // Its question is about a running game.
      paint();
    }

    function play() {
      if (aim.cell === null || waiting || state.phase !== 'yours') return;
      waiting = true;
      paint();
      mock.send({ kind: 'place', cell: aim.cell });
    }

    function touch(type, x, y) {
      if (type === 'cancel') aim = NNCaro.cancel(aim);
      else if (type === 'release') {
        const released = NNCaro.release(aim);
        aim = released.aim;
        if (released.play) return play();
      } else {
        if (state.phase !== 'yours' || waiting) return;
        aim = NNCaro.under(NNCaro[type](aim, NNCaro.pick(state.cells, x, y)), NNCaro.cellAt(x, y));
      }
      paint();
    }

    /** The keyboard: from the aim, or from the middle of the board, over taken cells to the next empty one. */
    function step(rows, columns) {
      if (state.phase !== 'yours' || waiting) return;
      const from = aim.cell ?? state.last ?? (NNCaro.CELLS - 1) / 2;
      let row = Math.floor(from / NNCaro.SIZE) + rows, column = from % NNCaro.SIZE + columns;
      while (row >= 0 && column >= 0 && row < NNCaro.SIZE && column < NNCaro.SIZE) {
        const cell = row * NNCaro.SIZE + column;
        if (!state.cells[cell]) {
          aim = { ...NNCaro.clear(), cell };
          return paint();
        }
        row += rows;
        column += columns;
      }
    }

    /** Undo and New game: the aim belongs to the position that goes away. */
    function changeGame(kind) {
      aim = NNCaro.clear();
      paint();
      mock.send({ kind });
    }

    function newGame() {
      if (!NNCaro.running(state)) return changeGame('new');
      dialog = NN.dialog({ title: t('leave'), body: t('leaveBody'), actions: [
        { label: t('keep'), dismiss: true, value: 'keep' }, { label: t('new'), variant: 'primary', value: 'new' }] });
      const open = dialog;
      open.onclose = () => {
        const chosen = open.isConnected && open.returnValue === 'new';
        open.remove();
        if (dialog === open) dialog = null;
        if (chosen) changeGame('new');
      };
      host.append(open);
      open.showModal();
    }

    function build() {
      parts = {
        board: NN.caroBoard({ label: t('board'), onTouch: touch, onStep: step, onPlay: play }),
        spinner: NN.spinner({ size: 'sm', decorative: true }),
        title: el('span', { class: 'nn-caro__title', role: 'status' }), hint: box('hint'),
        play: NN.button({ label: t('play'), onClick: play }),
        undo: NN.button({ label: t('undo'), size: 'sm', variant: 'secondary', onClick: () => changeGame('undo') }),
        fresh: NN.button({ label: t('new'), size: 'sm', variant: 'secondary', onClick: newGame }),
        levels: NN.segmented({ label: t('level'), fill: true, options: NNCaro.LEVELS.map((value) => ({ value, label: t(value) })),
          onChange: (level) => mock.send({ kind: 'level', level }) }),
        wins: el('span'), losses: el('span'),
      };
      const mark = (piece) => el('span', { class: 'nn-caro__mark', 'data-piece': piece, 'aria-hidden': 'true', text: piece.toUpperCase() });
      const status = NNAppHeader.status({ time: device.time, onControls, network: {
        icon: device.online ? 'wifi' : 'wifi_off', name: device.online ? NN.t('desk.wifi') : NN.t('media.offline'),
        status: device.online ? null : 'warning' } });
      host.replaceChildren(NNAppHeader.create({ title: t('title'), onBack: leave, status }),
        box('page', parts.board, box('side',
          el('div', {}, box('line', parts.spinner, parts.title), parts.hint), box('row', parts.play),
          box('levels', box('label', t('level')), parts.levels), box('row', parts.undo, parts.fresh),
          box('row', box('score', mark('x'), parts.wins), box('score', mark('o'), parts.losses)))));
    }

    function paint() {
      if (!parts) return;
      const { phase } = state, loading = phase === 'loading', over = NNCaro.over(state);
      const text = (node, value) => { if (node.textContent !== value) node.textContent = value; };
      parts.board.update({ cells: state.cells, last: state.last, line: over ? state.line : [], aim: aim.cell, disabled: phase !== 'yours' || waiting });
      parts.spinner.hidden = !loading && phase !== 'thinking';
      text(parts.title, t(phase));
      const hint = waiting ? null : aim.cell !== null ? 'confirm' : phase === 'yours' ? 'choose' : HINTS[phase];
      text(parts.hint, hint ? t(hint) : '');
      parts.play.disabled = aim.cell === null || waiting;
      parts.undo.disabled = loading || !state.canUndo;
      parts.fresh.disabled = loading;
      const primary = over || phase === 'failed';
      parts.fresh.classList.toggle('nn-button--primary', primary);
      parts.fresh.classList.toggle('nn-button--secondary', !primary);
      parts.levels.setValue(state.level);
      for (const option of parts.levels.children) option.disabled = loading;
      text(parts.wins, t('wins', { n: state.wins }));
      text(parts.losses, t('losses', { n: state.losses }));
    }

    function open() {
      if (active()) return;
      host.hidden = false;
      build();
      paint();
      cover(false);
      mock.send({ kind: 'opened' });
    }

    /** Takes the screen away without going back, for a conversation. */
    function close() {
      if (!active()) return;
      host.hidden = true;
      dialog?.close();
      host.replaceChildren();
      parts = dialog = null;
      aim = NNCaro.clear();
      waiting = false;
      mock.send({ kind: 'closed' });
    }

    function leave() {
      close();
      onLeave();
    }

    /** What is behind the game is out of reach, and so is the game under the quick controls. */
    function cover(controls) {
      host.inert = controls;
      for (const node of host.parentElement.children) if (node !== host && node.id !== 'controls') node.inert = true;
    }

    return { open, close, leave, cover, mock, get active() { return active(); }, get aim() { return aim.cell; } };
  }

  globalThis.NNCaroScreen = { mount };
})();
