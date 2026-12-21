# Screen • YouTube

ISA-101 level 2. The Apps launcher opens the home feed. A search Input opens the existing Keyboard. Submitting replaces the home feed, and Clear restores it. Back returns to Apps. A VideoCard opens Player with the on-screen thumbnail rectangle.

The [panel contract](../contracts/panel-data.spec.md#f21-media) supplies image handles, titles, channel names and duration. The screen lays out three columns at both panel sizes. Thumbnails use 16:9, titles use up to two lines, and channel names use one. Show a duration badge or localized LIVE. Use Skeleton while loading and EmptyState for empty, offline and error. Retry repeats the current request.

English is the default. Vietnamese includes Tìm video, TRỰC TIẾP, Không tải được and Thử lại. Use localized numbers and m:ss or h:mm:ss. Verify the keyboard, clear flow, long titles and the four catalog states at both panel sizes.
