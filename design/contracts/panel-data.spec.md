# Feature: Panel data contract

**Type H · P1 · Gate 1 review pending.** Operators need the same readings, command feedback, and alarm history when the panel is fed by a controller instead of fixtures. The existing Home, Area, Devices, and Alarms screens define the fields the first revision must preserve. Settings continues to show panel-local state.

## Scenarios

1. Given a snapshot, when Home opens, then each area shows its named primary device and the latest reported reading. Area and Devices keep device names, icons, values, and units.
2. Given an available device, when the operator changes a supported control, then the desired value is shown as pending. Acknowledgment applies the confirmed value. Refusal, timeout, or loss of availability restores the last reported value.
3. Given an active alarm, when the operator opens its row, then it opens the source area when one is provided. An unacknowledged critical alarm remains latched after clear. Acknowledging an active alarm retains it until clear.
4. Given a controller outage, when the link grace period expires, then the existing ConnectionState locks control while leaving readings and navigation visible. Recovery restores control from reported values.

Acceptance requires schema and C declarations to agree, reference IDs to resolve in the fixture, and the composed panel and module tests to pass. **Flow**: Home → Area → device intent → pending → outcome. The status bar and rail open Alarms, where an alarm can open its area. Settings shows connection status. The controller and panel exchange typed values and events across the data boundary.

## Contract

[panel-data.schema.json](panel-data.schema.json) is the shape contract. The firmware and backend leads own approval of the contract. The provisional domain covers HVAC, lights, relays/switches, and sensors grouped by area. JSON time is UTC epoch milliseconds. IDs are stable and unique within their entity class across the snapshot. A device belongs to its enclosing area. An area's `primaryDeviceId` names a readable device in that area. Area and device order is display order. Names and screen-facing alarm text contain precomposed English and Vietnamese.

| Model | Fields and meaning |
|---|---|
| Snapshot | Schema version and ordered areas. Each area has identity, name, icon, primary device and ordered devices. |
| Device | Stable ID, kind, name, icon, availability, and last confirmed report. A report has its source time and any supported controls and measurement. Presence of a control property advertises support. |
| Controls | Boolean power, HVAC mode and fan setting, Celsius setpoint, and dimmer level in percent. Legal device-specific ranges and supported modes constrain these at the owner. The schema bounds percentages to 0–100. |
| Reading | Celsius temperature, relative humidity percent, CO₂ ppm, or localized text. Exactly one reading per device report. A controller can model multiple sensor channels as separate IDs. Units are fixed by field. |
| Availability | A time-stamped controller or device availability update. Controller availability feeds ConnectionState. Device availability locks only that device. Keep the last report while unavailable. |
| Command | Request ID, device ID, time, and exactly one desired control field. The controller confirms actual values in a result or device report. |
| Command result | Request ID, device ID, time, state, and latest reported values. Only a matching pending request can settle. Acknowledgment may confirm a value different from the desired one. |
| Alarm event | Raise, clear, acknowledge, or informational event. Raise carries stable alarm ID, priority, title, body, source, status text, and an optional area ID. A device ID requires its parent area ID. Clear and acknowledgment reference the alarm ID. Informational events carry title and optionally an icon. |

Device identity, availability and reported values come from the controller. The operator originates command and acknowledgment intent. AlarmCenter owns the visible alarm list, latching, first-out priority and history derived from events. A controller-wide warning may omit the source area. The panel's derived connection warning is local. Numeric readings remain independent of the alarm lifecycle. The mock emits a report when its simulated condition changes so a cleared but latched alarm shows the recovered measurement.

A controller can also publish a device report independently. Apply newer reports by device and keep them visible under pending state as the rollback value. A stale command result cannot settle a later request or overwrite a newer report. Serialize requests per device, reject unsupported controls, and lock the affected control while pending. A transport adapter must correlate results to requests and surface timeout and availability events in order. This revision assumes a coherent snapshot followed by an ordered update stream. Reconnection must refresh state before accepting new commands in production.

The generated embedded model maps JSON numbers to single-precision `float` for readings, setpoints and dimmer levels. IDs, timestamps and schema integers retain their existing representation. An adapter validates incoming numbers before narrowing them to finite C values.

## Statechart

```text
available / reported → intent → pending / desired
pending → ack     → available / confirmed report
pending → error   → available / last report + rejection message
pending → timeout → available / last report + timeout message
pending → offline → unavailable / last report, control locked
unavailable → refreshed report + available → available

critical raise → active + unacknowledged → acknowledge → active + acknowledged
active + unacknowledged → clear → cleared + unacknowledged → acknowledge → removed
active + acknowledged → clear → removed
warning raise → active → clear → removed
info → toast and history
```

The mock preserves the panel's existing 900 ms response and 2700 ms timeout. Link loss defers the visible controller state to ConnectionState's grace period. When controls lock, any pending command completes as offline. A restored link cannot commit a canceled command. Only confirmed control values and the simulated history survive a reload. Existing power overrides and history entries are accepted by the mock.

## Decomposition and batch plan

Define the contract from the existing screen fixtures and statecharts, then project the same fields from the mock onto the existing widgets and modules. Run `node tools/contracts/check.mjs --write-header` after a reviewed schema change. `npm run test:contract` checks the generated C header and exercises the mock and its schema records. Firmware transport binding and LVGL consumers follow in their own tasks.

## Risks and review

Confirm the provisional device kinds, firmware limits for setpoints and fan modes, and command timeout with Nam and the firmware lead. Also confirm ownership of cross-panel acknowledgment, source clocks and reconnection replay. The built-in embedded font and other provisional production decisions are tracked in [the production checklist](../../docs/PRODUCTION.md).

## F21 media

The coordinator owns media-stream v1.1. YouTube reads /yt/home or /yt/search. TV reads /tv/channels. The app adapter resolves wire thumbnail and logo paths to opaque handles before delivery to NamNam. The UI requests no image URLs. The adapter handles image alignment, including the v1.1 width multiple of 16 and even height.

| Record | Fields |
| --- | --- |
| VideoItem | id, title, channel, duration_s (null for live), live, thumb handle |
| Channel | id, name, group, one-based number, logo handle, now (null without EPG), optional now_start_s and now_end_s (UTC seconds; null when unknown and always null when now is null) |
| TvSchedule | channel id, up to 12 programmes (title, start_s, end_s) from the one on air. Only the last end_s may be null. No items means that the channel has no schedule |
| TvState | favorites (channel ids), last_id (the channel before the current one, null without one), sleep_minutes (0 is off), sleep_end_s (UTC seconds, null without a timer) |
| MediaDevice | now_s (UTC seconds, null while the clock is not set), utc_offset_minutes, online, volume, muted, brightness. A level has ready, value, min, max, step and pending |
| VideoTopics | up to 8 topics (id, title in the language of the panel). Suggested and Recent are always there and are not in this list |
| VideoState | autoplay, previous and next: whether autoplay is on and whether there is a video on either side |
| MediaNotice | kind (none, resumed, next, still_watching), title (of the next video), position_ms (of resumed), seconds (left; 0 shows no countdown) |
| PlayerReport | kind (yt or tv), id, state, position_ms, duration_ms (null for live or unknown), buffering, error_code (null without an error) |

Catalog order is supplied by the owner. The adapter publishes ordered reports for the current playback session and drops reports from superseded connections. Strings are NFC. C nullable fields have a has_* flag. An unset nullable string can also be represented by a null pointer. The HAL owns borrowed records and image storage.

Desired intents are MEDIA_SEARCH(q), MEDIA_OPEN(kind,id,source_rect), MEDIA_TOGGLE_PAUSE, MEDIA_SEEK(position_ms), MEDIA_SEEK_REL(delta_ms), MEDIA_CHANNEL_STEP(step), MEDIA_CLOSE and MEDIA_RETRY. An empty search query means load the home feed. The source rectangle is display-relative and encloses the visible image. Seek reopens YouTube at the new position, and stepping reopens TV at the next channel. Relative seek is ±10000 ms and channel step is ±1. The host clamps the target position of MEDIA_SEEK_REL to [0, duration_ms]. The UI handles loading, empty, offline and error, and uses the reported player state for playback.

TV adds MEDIA_TUNE(id), MEDIA_LAST_CHANNEL(id), MEDIA_FAVORITE(id, favorite), MEDIA_VOLUME(value), MEDIA_MUTE(muted), MEDIA_BRIGHTNESS(value), MEDIA_SLEEP(minutes), MEDIA_SCHEDULE(id) and MEDIA_QUICK_CONTROLS. All of them are desired values. The panel keeps the favourites, the last channel, the levels and the timer, and reports them in TvState and MediaDevice; the UI paints only what is reported. MEDIA_TUNE and MEDIA_LAST_CHANNEL settle like MEDIA_CHANNEL_STEP: a switching report with the new id, then playing or error. They and MEDIA_CHANNEL_STEP are also sent from the error state, so that a dead channel does not trap the viewer. The answer to MEDIA_SCHEDULE names its channel, and the UI ignores it when another channel is on screen by then.

YouTube adds MEDIA_TOPIC(topic), MEDIA_VIDEO_STEP(step), MEDIA_PLAY(id), MEDIA_NEXT_LIST(id), MEDIA_AUTOPLAY(on), MEDIA_CANCEL_NEXT and MEDIA_STILL_WATCHING. An empty topic means the suggestions and `@recent` the videos watched last. The host owns the queue, the watched percentages, every timer and every countdown. A video change settles like a channel change: a switching report with the new id, then playing or error. MEDIA_NEXT_LIST comes when the drawer opens, from its Retry and when the video changes under it; the answer names its video. While the next video counts down the host reports the old one as paused at its end, because ended closes the player. Row pictures are 128 × 72.

A channel catalog may be published while TV plays. The same ids in the same order update the tiles, the bars and the open drawer in place.

See [the mock](media-mock.js) for simulated catalog, player and failure reports.
