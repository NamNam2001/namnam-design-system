# Screen • TV

ISA-101 level 2. Apps opens the TV catalog. A ChannelTile opens Player and Back returns to Apps. The [panel contract](../contracts/panel-data.spec.md#f21-media) supplies channel order, number, name, programme with its times, logo handle, favourites and the last channel.

The header is the one of every app page: Back, title, clock, network and [quick controls](quick-controls.spec.md). Below it a Chips row filters by All, Favourites and the groups in the data, in their order. A group with a known name is translated; any other shows as supplied.

Show three columns at 800 × 480 and 1024 × 600. A tile has a square logo, number and name, the programme on air (or the group without one) and a progress track when both times and the clock are known. A star marks a favourite. An outline marks the last watched channel. A logo that arrives later replaces the glyph in place. Programme, clock and favourite reports change the tiles in place and keep the scroll position, as does closing Player. Favourites without a channel shows how to add one. Show Skeleton while loading and EmptyState for empty, offline and error, with Retry for failures.

English is the default. Vietnamese names the app Truyền hình. Verify that long names and programme titles truncate and all catalog states remain operable.
