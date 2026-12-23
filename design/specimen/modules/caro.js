/* Pure helpers of the Caro screen, the twin of ui-embedded/modules/caro/nn_caro_aim.c. No game rules.
 * A cell is smaller than a fingertip, so touching the board only aims. The aim follows the finger, stays when it lifts,
 * and is played by a second tap on the same cell or by the Play button. */
(function () {
  'use strict';

  const SIZE = 15;
  const CELLS = SIZE * SIZE;
  const LEVELS = ['easy', 'medium', 'hard'];

  /** The cell under a touch, taken or not. null outside the board. */
  const cellAt = (x, y) => (x >= 0 && y >= 0 && x < SIZE && y < SIZE ? Math.floor(y) * SIZE + Math.floor(x) : null);

  /** The empty cell for a touch at x, y (in cells from the top left): the cell itself, or the nearest empty neighbour
   *  if it is taken and the middle of that neighbour is at most one cell away. null otherwise. */
  function pick(cells, x, y) {
    const at = cellAt(x, y);
    if (at === null || !cells[at]) return at;
    const row = Math.floor(y), column = Math.floor(x);
    let best = null, nearest = 1;
    for (let r = row - 1; r <= row + 1; r++) for (let c = column - 1; c <= column + 1; c++) {
      if (r < 0 || c < 0 || r >= SIZE || c >= SIZE || cells[r * SIZE + c]) continue;
      const distance = Math.hypot(x - c - 0.5, y - r - 0.5);
      if (distance > nearest || (best !== null && distance === nearest)) continue;
      nearest = distance;
      best = r * SIZE + c;
    }
    return best;
  }

  const clear = () => ({ cell: null, before: null, down: false, moved: false });
  const press = (aim, cell) => ({ cell: cell ?? aim.cell, before: aim.cell, down: true, moved: cell === null || cell !== aim.cell });
  const move = (aim, cell) => (!aim.down || cell === null || cell === aim.cell ? aim : { ...aim, cell, moved: true });
  /** The cell really under the finger, after each press and move. A touch that was ever outside the aimed cell, such as
   *  one on a piece beside it, does not play. */
  const under = (aim, cell) => (cell === aim.cell ? aim : { ...aim, moved: true });
  /** play: this touch was a second tap inside the aimed cell. */
  const release = (aim) => ({ aim: { ...aim, down: false }, play: aim.down && !aim.moved });
  const cancel = (aim) => (aim.down ? { ...aim, cell: aim.before, down: false } : aim);

  const over = (state) => ['won', 'lost', 'draw'].includes(state.phase);
  /** A game that New game would throw away. */
  const running = (state) => ['yours', 'thinking'].includes(state.phase) && state.cells.includes('x');

  globalThis.NNCaro = { SIZE, CELLS, LEVELS, cellAt, pick, clear, press, move, under, release, cancel, over, running };
})();
