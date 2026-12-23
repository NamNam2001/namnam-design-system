# Screen • Caro

ISA-101 level 2 · embedded-4in3 and embedded-7in · Gate 2 pending · [Preview](assistant-nav.html?scene=Apps), then Games

Five in a row against the machine. Games (Trò chơi) in the [launcher](assistant-launcher.spec.md) opens it directly, since there is only one game. Back returns to Apps. The design system has no rules, opponent or storage: the host sends the [complete state](../../ui-embedded/modules/caro/nn_caro.h) and answers intents.

## Layout

The header is the one of every app page: Back, title, clock, network and [quick controls](quick-controls.spec.md). The [CaroBoard](../rfcs/034-caro-board.md) fills the height below it. Beside it, from the top: whose turn it is with a hint, Play, the level, Undo and New game, and the score. The marks in the score also say who plays X and who plays O. The page stands on `bg.surface-1`, because a disabled Button has the colour of the canvas in the light theme.

## One move takes two taps

A cell is 27 px wide at 800 × 480. The smallest comfortable target in this system is 64 px, and a finger covers about six cells. So a touch on the board never plays.

1. A touch aims. The cell gets a ring and a pale X, and thin lines run through its row and column, which show the place beside the finger.
2. While the finger stays down, the aim follows it.
3. A second tap on the same cell plays it, and so does Play, which is large and always in the same place.

| Case | Result |
|---|---|
| Tap on another cell | the aim moves there; nothing is played, however near it is |
| Tap on a taken cell | aims at the nearest empty neighbour, if its middle is at most one cell away; never plays, also when that neighbour is aimed already |
| Finger leaves the aimed cell, also when it comes back | aims only |
| Touch is cancelled | the aim from before the touch returns |
| Report while the finger is down | the aim stays unless its cell was taken |
| Undo, or New game once it is confirmed | the aim goes away |

Rejected: playing at the first tap (a wrong move ends games), a magnifier (it hides the board, and dragging it needs large repaints), and a tolerance around the aimed cell for the second tap (a tap on the neighbour is more often a correction). Play and New game never swap places, so a double tap on Play at the winning move cannot start a new game.

## States

| State | Title | Hint | Notes |
|---|---|---|---|
| Loading | Opening the game | | everything but Back and quick controls is disabled |
| Your turn | Your turn | Tap a cell to choose it, then: Tap it again or press Play | Play is enabled with an aim |
| Move sent | Your turn | | the aim stays and nothing can be aimed at until a state comes |
| Machine's turn | Machine is thinking, with a spinner | | the board takes no touch |
| Won, lost, draw | You won, The machine won, Draw | New game to play again | New game is primary; the line is highlighted |
| Failed | Machine cannot play | New game to try again | New game is primary |

The result stands in the side panel, so nothing covers the winning line. New game asks first, with a Dialog, only when the player has a piece on the board of a running game. The Dialog closes by itself if a report ends that game. The level changes when a report says so. Undo is enabled when the host allows it, also after the end.

A conversation or a system operation takes the display and closes the screen. The host keeps the game, and Games shows it again.

English and Vietnamese, dark and light. Check that the longest title fits in both languages.
