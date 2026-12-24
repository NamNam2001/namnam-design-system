# Game screen

ISA-101 level 2 · embedded-4in3 · Gate 2 pending · [Preview](assistant-nav.html?scene=Game), then Game

A game that the firmware runs. Its picture is in the middle, and the UI only gives the keys beside it. LVGL draws the screen once. Then the firmware takes the draw memory, reads the touches and copies pictures of the keys into the frame, so nothing here moves or can go stale: no clock, no network, no battery.

## Layout, 800 × 480

| Key | Side | Draw area (x, y, width, height) | Touch area |
|---|---|---|---|
| Up, Down, Left, Right | left | 68 × 68 each, a cross around (110, 240) | Everything above, below, left and right of the middle cell, down to y 365. The corners press two keys |
| Soft left | left | 54, 424, 112, 48 | y 366 to 479, full width of the side |
| Exit | right | 610, 8, 160, 48 | y 0 to 63, full width of the side |
| OK (fire) | right | 622, 172, 136, 136 | y 76 to 365, full width of the side |
| Soft right | right | 634, 424, 112, 48 | y 366 to 479, full width of the side |

The picture covers x 220 to 579 over the full height, dark in both themes. The sizes come from control-height, space and radius tokens. Exit is at the top, away from both thumbs, with 12 px to its neighbour. The soft keys are beside the bottom corners of the picture, where a game writes what they do, so they carry only a bar.

## States

| State | What the user sees |
|---|---|
| Opening | The screen at once, with "Opening…" where the picture will be |
| Playing | The picture. A pressed key is filled with the accent. A thumb covers a light state layer, so this is stronger than on other controls |
| Exit tapped | The key says HOLD TO EXIT for a moment. Held for a second it leaves to Home |
| Cannot open, or stopped | One error Toast with the reason: not enough memory, device busy, file missing or damaged, stopped unexpectedly |

There is no question before opening and no waiting screen. Colours: [assistant-nav.html](assistant-nav.html) in both themes. Code: `game.js` and `game.css`, `ui-embedded/app/nn_game_pad.c` for the screen and `ui-embedded/app/nn_chat_game.c` for the assistant.
