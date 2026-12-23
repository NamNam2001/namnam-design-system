/* A stand-in for the host of the Caro screen: fixed positions, and a machine that answers with any free cell nearby.
 * It exists to drive the screen. The real rules and the real opponent live in the firmware. */
(function () {
  'use strict';

  const SIZE = 15;
  const THINK_MS = 900;
  // The same game as ui-embedded/sim/sim_caro.c.
  const MIDDLE = ['', '', '', '....o', '.....x.o', '.....oxx', '....oxxxo', '.....oox', '......xoo', '.....x.o', '....o...x'];
  const at = (row, column) => row * SIZE + column;
  const WON = [4, 5, 6, 7, 8].map((row) => at(row, row + 1));
  const LOST = [5, 6, 7, 8, 9].map((row) => at(row, row));

  /** name: new | yours | thinking | won | lost | failed | loading. */
  function position(name) {
    const state = { cells: Array(SIZE * SIZE).fill(null), phase: 'yours', level: 'medium', last: null, line: [], canUndo: false,
      wins: 3, losses: 2 };
    if (name === 'loading') return { ...state, phase: 'loading', wins: 0, losses: 0 };
    if (name === 'new') return state;
    MIDDLE.forEach((row, r) => [...row].forEach((c, i) => { if (c !== '.') state.cells[at(r, i)] = c; }));
    Object.assign(state, { last: at(10, 4), canUndo: true, phase: name });
    if (name === 'thinking') Object.assign(state, { last: at(10, 8), canUndo: false });
    if (name !== 'won' && name !== 'lost') return state;
    state.line = name === 'won' ? WON : LOST;
    for (const cell of state.line) state.cells[cell] = name === 'won' ? 'x' : 'o';
    state.last = state.line[3];
    state[name === 'won' ? 'wins' : 'losses'] += 1;
    return state;
  }

  /** The five or more in a row through a cell, else []. */
  function lineThrough(cells, cell) {
    const row = Math.floor(cell / SIZE), column = cell % SIZE;
    const same = (r, c) => r >= 0 && c >= 0 && r < SIZE && c < SIZE && cells[at(r, c)] === cells[cell];
    for (const [dr, dc] of [[0, 1], [1, 0], [1, 1], [1, -1]]) {
      const line = [cell];
      for (const way of [-1, 1]) {
        for (let r = row + way * dr, c = column + way * dc; same(r, c); r += way * dr, c += way * dc) line.push(at(r, c));
      }
      if (line.length >= SIZE / 3) return line;
    }
    return [];
  }

  function answer(cells, near) {
    const distance = (cell) => Math.max(Math.abs(Math.floor(cell / SIZE) - Math.floor(near / SIZE)), Math.abs(cell % SIZE - near % SIZE));
    return cells.map((piece, cell) => (piece ? null : cell)).filter((cell) => cell !== null)
      .sort((a, b) => distance(a) - distance(b) || a - b)[0] ?? null;
  }

  function create({ report }) {
    let state = position('new'), moves = [], timer, log = [];
    const set = (next) => { state = { ...state, ...next }; report(state); };
    const put = (cell, piece) => {
      moves.push(cell);
      const cells = state.cells.map((old, i) => (i === cell ? piece : old));
      const line = lineThrough(cells, cell), won = piece === 'x';
      const next = { cells, last: cell, line, canUndo: !won || line.length > 0 };
      if (line.length) Object.assign(next, won ? { phase: 'won', wins: state.wins + 1 } : { phase: 'lost', losses: state.losses + 1 });
      else if (cells.every(Boolean)) next.phase = 'draw';
      else next.phase = won ? 'thinking' : 'yours';
      set(next);
    };
    const think = () => {
      timer = null;
      put(answer(state.cells, state.last), 'o');
    };
    function send(intent) {
      log.push(intent);
      if (intent.kind === 'opened') report(state);
      if (intent.kind === 'level') set({ level: intent.level });
      if (intent.kind === 'place') {
        if (state.phase !== 'yours' || state.cells[intent.cell]) return report(state);
        put(intent.cell, 'x');
        if (state.phase === 'thinking') timer = setTimeout(think, THINK_MS);
      }
      if (intent.kind === 'new') {
        clearTimeout(timer);
        moves = [];
        set({ ...position('new'), level: state.level, wins: state.wins, losses: state.losses });
      }
      if (intent.kind === 'undo') {
        const cells = [...state.cells];
        let piece = null;
        while (moves.length && piece !== 'x') {
          piece = cells[moves.at(-1)];
          cells[moves.pop()] = null;
        }
        set({ cells, last: moves.at(-1) ?? null, line: [], phase: 'yours', canUndo: moves.length > 0 });
      }
    }
    /** Shows a fixed position. */
    function scene(name) {
      clearTimeout(timer);
      const next = position(name);
      moves = next.cells.flatMap((piece, cell) => (piece && cell !== next.last ? [cell] : [])).concat(next.last ?? []);
      set(next);
    }
    return { send, scene, log, get state() { return state; } };
  }

  globalThis.NNCaroMock = { position, create };
})();
