# Screen • YouTube

ISA-101 level 2. The Apps launcher opens the home feed. The header is the one of every app page: Back, title, the search Input, clock, network and quick controls. It opens the on-screen Keyboard. Enter submits a search, and Clear appears only while the field contains text and restores the home feed. Back returns to Apps. A VideoCard opens Player with the on-screen thumbnail rectangle.

Topic chips stand below the header: Suggested, Recent, then the topics of the host. One topic is on screen at a time and each has its own loading, empty and error state. A search selects no chip, and a chip clears the search. Recent without videos says "Videos you watch appear here". It is asked for again after a video closes, while the old list stays on screen. A bar on the picture shows how much of a video was watched.

The [panel contract](../contracts/panel-data.spec.md#f21-media) supplies image handles, titles, channel names and duration. The screen lays out three columns at both panel sizes. Thumbnails use 16:9, titles use up to two lines, and channel names use one. Show a duration badge or localized LIVE. Use Skeleton while loading and EmptyState for empty, offline and error. Retry repeats the current request. A thumbnail that arrives later replaces the play glyph in place. Closing Player returns to the same scroll position.

English is the default. Vietnamese includes Tìm video, Trực tiếp, Không tải được and Thử lại. Use localized numbers and m:ss or h:mm:ss. Verify the keyboard, clear flow, long titles and the four catalog states at both panel sizes.
