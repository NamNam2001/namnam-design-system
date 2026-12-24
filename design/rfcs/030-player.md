# RFC 030 • Player

Draft for Gate 2. Type F. YouTube and TV share a transparent overlay and a transport-neutral statechart. The existing Slider covers VOD seeking. Controls compose Button, Badge, Spinner and EmptyState.

```text
closed → open → opening → playing ↔ paused (YouTube)
                   ↘ error ↗ retry (opening)
playing ↔ buffering → playing
playing → switching → playing (TV)
any active state → back / END → exiting → closed
```

The owner supplies ordered reports scoped to the current playback session. Desired actions come from the user, and pause, seek and channel changes settle from reports. A TV switching report names the incoming channel. END closes once. Position reports update in place. A visible source rectangle drives the exit animation and a missing source uses a fade. Controls auto-hide after 3 s of playing, with interaction resetting the timer. Paused and error controls stay visible. Buffering shows a spinner. Paused with `buffering` set means that playback stays paused once the picture is loaded; TOGGLE_PAUSE then asks to play when ready. Seek and skip require a known duration. TV has neither a pause control nor a seek control.

Use token-backed timings and scrims. The overlay mounts over video and the simulator supplies a still underlay. Web semantics use labelled native controls and keyboard slider support. On LVGL the HAL owns the image descriptor lifetime and the renderer owns the overlay objects. The contract is additive.

T32 adds panels over the picture, one at a time.

```text
bars → Channels → drawer (bars hidden; choosing a channel keeps it) → tap on the picture → nothing on the picture
bars → Volume | More → popover (bars stay) → tap on the picture → bars
More → Schedule (asks MEDIA_SCHEDULE) → back → More
swipe ↕ → channel step without bars → banner while switching and 2.5 s after → nothing
```

A channel chosen in the player closes a popover and keeps the drawer. A channel changed from outside, by voice or a button, closes only the schedule, because that one names the old channel. An open panel lives on when the bars are painted again, so a drag, a scroll position and focus survive a stall. Bars do not hide while a popover is open. The banner names the channel only when no bar does. A switching channel shows the spinner after the usual delay instead of a dimmed logo card, which repainted the whole panel. Channel steps and choices also work from the error state. YouTube opens Volume and More but not the channel panels.

The second round of T32 gives videos their own controls.

```text
bars → Up next → drawer (asks MEDIA_NEXT_LIST; bars hidden) → choosing a video → MEDIA_PLAY, bars
Previous | Next → MEDIA_VIDEO_STEP → switching (new id) → playing
notice: none → resumed | next | still watching → its button, another video, the host or closing → none
```

A video chosen in the drawer closes it, because the choice is made; a channel is often one of several tries. Previous, Next and Autoplay follow what the host reports, in place. The three buttons in the middle give way to a panel, to the spinner and to a notice that has a button of its own. Taps on the 10 second steps add up in one label, and each is its own intent. A notice is one box above the bar, and its seconds are written in place, so a countdown redraws one line per second. The host owns every timer. After a change of video, closing fades instead of zooming, because the card that opened the player shows another video.

The drawer is one opaque block at the right edge, so the host blends one rectangle. On LVGL it creates rows for one view only and reuses them. It scrolls with the finger. On the board that kept live TV at 25 fps with no dropped frame, so the page mode that was the fallback is gone.

On hardware the root moves between the panel and a transparent plane over the video. It rebuilds its controls on the move and keeps its state. The host asks for the painted blocks after each render of the plane and blends only those. A session started outside the catalog is adopted without an OPEN intent, and leaving the app aborts a session at once.
