# Screen • TV

ISA-101 level 2. Apps opens the TV catalog. A ChannelTile opens Player and Back returns to Apps. The [panel contract](../contracts/panel-data.spec.md#f21-media) supplies channel order, number, name, programme and logo handle.

Show four columns at 800 × 480 and 1024 × 600. Use 16:9 logos, a single line for the number and channel name, and a single programme line when present. Highlight the last watched channel. A logo that arrives later replaces the glyph in place. Closing Player moves the highlight in place and keeps the scroll position. Show Skeleton while loading and EmptyState for empty, offline and error, with Retry for failures.

English is the default. Vietnamese names the app Truyền hình. Verify that long programme titles truncate and all catalog states remain operable.
