# RFC 034 • CaroBoard

Draft for Gate 2. Type E, F23a. The [Caro screen](../screens/caro.spec.md) needs a 15 × 15 board. No widget comes close: Calendar is a grid of buttons with numbers, and 225 LVGL objects would take memory that the panel does not have.

`nn-caro-board` shows the pieces, the newest move, the winning line and the cell that would be played. It knows no rules and does not decide what a touch means. The cell pitch is `layout.board-cell`, the largest whole pixel that fits under the app header: 27 px at 800 × 480 and 36 px at 1024 × 600.

| Look | How | Why |
|---|---|---|
| X, the player | `accent.text` | the colour of the player's own actions |
| O, the machine | `text.primary` | neutral, and a different shape, so colour is never the only sign |
| Newest move | grey cell with an outline | visible at a glance beside twenty other pieces |
| Winning line | `accent.default` fill with light pieces | also when the machine wins: red is for abnormal states (ISA-101) |
| Aim | ring, pale X, lines through the row and the column | a finger covers the cell, not the lines |

The pixels of the 4.3-inch panel are not square. The board is square in pixels anyway: correcting its width would make the cells narrower, and their size is the scarce thing here.

Web: `NN.caroBoard({ cells, last, line, aim, disabled, onTouch, onStep, onPlay })` with `update()`. Cells with something in them are elements, empty ones are not. Arrow keys move the aim and Enter plays.

LVGL: `nn_caro_board_create`, `_set`, `_aim` and `_pick`. One object draws itself from one byte per cell. A new state repaints the cells that look different, and a moving aim two cells and four thin lines. It has no focused or disabled look: the panel has no keys, and a board that takes no touch must stay readable.
