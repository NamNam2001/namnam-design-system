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

On hardware the root moves between the panel and a transparent plane over the video. It rebuilds its controls on the move and keeps its state. The host asks for the painted blocks after each render of the plane and blends only those. A session started outside the catalog is adopted without an OPEN intent, and leaving the app aborts a session at once.
