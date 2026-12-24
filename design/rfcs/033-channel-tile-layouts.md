# RFC 033 • ChannelTile layouts

Draft for Gate 2. Type D, T32. Replaces the 16:9 anatomy of [RFC 029](029-channel-tile.md). Channel logos are square, and a list of 36 to 60 channels needs more than eight tiles on screen.

The card puts a square logo beside the number and name, the programme on air and, when its times are known, a progress track. A star in the corner marks a favourite and an accent outline marks the channel on air or last watched. The outline takes its extra width from the padding, so nothing moves. `--row` is the flat row of the channel drawer: number, smaller logo, name and programme, with a star or, on the running channel, an equalizer mark on an accent plate.

The "Last watched" badge is gone. `aria-current` and the outline replace it, and the player has a Last action. `nn_channel_tile_set` updates every part in place, because programme reports arrive while the list scrolls. Breaking for direct users of the widget: `nn_channel_tile_create` takes a layout and content comes from `nn_channel_tile_set`.
