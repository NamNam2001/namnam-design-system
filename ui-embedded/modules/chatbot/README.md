# Chatbot display adapter

Use one serialized UI task. T4/T6/T7 call the reducer through the screen adapter. Recompile the host and size queue slots to sizeof(nn_chat_request_t) and sizeof(nn_chat_event_t). Copy the entire request synchronously without blocking. The existing building-control P1 transport and schema stay unchanged.

## Appearance in v4

- v4 adds `nn_chat_theme_t` (Dark, Light, Auto), the `NN_CHAT_SET_THEME`
  request and a `NN_CHAT_THEME_REPORT` event. Existing v3 event and request IDs
  and behavior are retained. A v3 caller can omit theme reports and retain its
  existing token setup. The new controls remain unavailable until the first
  report. The default mode is Dark.
- `NN_CHAT_SET_THEME` carries the requested enum in `request.value`. When
  accepted, report both `event.data.theme.mode` and `event.data.theme.dark`
  using `NN_CHAT_THEME_REPORT`. The matching mode clears the pending request.
  A successful `NN_CHAT_RESULT` alone does not update the selection or complete
  the request. Send a failed result with its ID to indicate refusal. Report the
  saved mode at boot and publish the same event for console/AI changes and Auto
  appearance changes. A report never switches tokens by itself.
- `nn_chat_theme_effective(mode, hour, minute)` is pure and returns true for
  dark. Auto uses local wall time (dark from 18:00, light from 06:00).
  Invalid local time falls back to Dark for Auto. The host owns the clock,
  persistence and scheduling.
- Initialize `nn_ui` with the correct generated panel token table. On the LVGL
  task (or with the same LVGL lock used by the screen adapter), call
  `nn_chat_apply_appearance(dark)` and dispatch the report. The helper keeps the
  active panel size and restyles in place. Keep the software dimmer on the
  system layer so it covers both appearances and the Quick controls panel.

- T4 supplies wall time and offset through the generic HAL. CLOCK supplies validity and last sync. The v2 lunar fields remain accepted. The v3 renderer computes the lunar date locally from HAL time when CLOCK is fresh. Weather supplies last update, source day, freshness, condition and independent tenths-of-degree fields. A stale record retains the last observation. Use INT_MIN for a missing temperature.
- T6 reports ordered phases. Accepted wake or PLAY sends a new positive session/turn pair. Send THINKING at the reply-pending boundary. A matching IDLE, RETRY, FATAL or service loss closes the turn. Send IDLE after error recovery. Message IDs increase across a session, revisions increase per message. Send complete UTF-8 replacement strings. Both user and Assistant message bodies use the Vietnamese Montserrat subset. The UI retains twelve snapshots of up to 384 bytes plus NUL each (4608 text bytes plus terminators and metadata). Oversize messages end in three dots. Keep accepted final text within this bound. Confirm the bound on hardware.
- A STOP, VOLUME or LANGUAGE request has a nonzero ID. Answer RESULT with that ID, acceptance and the applied value. REPORT is an authoritative unsolicited update (including hardware keys), with a percentage range and step for volume. A matching report settles a pending setting. A differing report updates the rollback value. Locale changes are for design previews. The ESP build fixes chrome to English and omits the selector. Idle and request deadlines use monotonic milliseconds, independent of wall time.

## Navigation and controls in v3

Call nn_chat_app_event and nn_chat_app_poll on the UI task under the same LVGL lock as v2. Other tasks post snapshots to that task. Rebuild both sides together. The v2 event and intent numbers and payloads remain valid. The UI retains the configured assistant name up to 32 UTF-8 bytes excluding NUL, with Assistant as fallback.

- Set preferences with NN_CHAT_REPORT and data.preference.key/value. The panel sends NN_CHAT_SAVE through the reducer. NN_CHAT_VOLUME reuses the Settings value and pending ID. Report integer percent in 0–100 and optionally min, max, step in that range. NN_CHAT_SET_BRIGHTNESS uses integer percent 0–100, with zero mapped to a readable floor in firmware. NN_CHAT_SET_MUTE uses 0 or 1 and preserves volume. Unknown values leave controls disabled. Omit brightness reports for fixed backlights.
- Each preference has one pending ID. Respond with NN_CHAT_RESULT and the applied value or a matching report. Dismissal keeps pending requests alive. Dispatch failure, refusal and request_ms timeout restore the latest report. Ignore late IDs. Operation locks block changes. Local preferences work offline.
- NN_CHAT_NETWORK appends bars (0 unknown or 1–4), alongside the borrowed session-lived SSID (32 bytes maximum), saved SSID, link enum and assistant reachability. Wi-Fi routes through NN_CHAT_ASK and the existing confirmation flow.
- Send NN_CHAT_FORECAST with a by-value data.forecast snapshot. Supply freshness, wall update time in milliseconds, local Gregorian base YYYYMMDD and count 0–4. Days use unique local dates one to four days after base, a NUL-terminated weekday label up to 12 UTF-8 bytes (empty derives the label), sky enum, min and max in tenths Celsius, INT_MIN for missing. Invalid snapshots leave the previous forecast intact. Loading or unavailable reports have count zero.
- NN_CHAT_CONTROLS and NN_CHAT_APPS open overlays. NN_CHAT_BACK dismisses the topmost layer. NN_CHAT_CALENDAR opens Home page two. NN_CHAT_MONTH takes YYYYMM in data.index or zero to follow today. NN_CHAT_APP_PAGE takes a zero-based index. No transport request is generated by these events.
- Leave config.apps NULL for Chat, Settings, Wi-Fi and Calendar. Otherwise the adapter copies config.app_count unique built-in IDs from config.apps at creation. A non-NULL pointer with count zero gives an empty grid. Maximum count is NN_CHAT_APP_COUNT, with eight per page. The Game entry is hidden until the host makes it available. Duplicate and unknown IDs fail creation. Volume, brightness and mute shortcuts open the same panel.
- Register a primary LVGL pointer on the screen display. Poll attaches to the first pointer and unload detaches it. The driver supplies one active contact in normalized landscape coordinates. Reject additional contacts in the driver. Sliders, switches, scrollable lists, the transcript, keyboard and confirmation keep their own input. Page and edge gestures commit at release. Keep polling on the UI task to apply pending results and deadlines.
- nn_chat_month(YYYYMM, out) returns a Monday-first weekday and 28–31 dated records. nn_chat_lunar(YYYYMMDD, out) converts a single day. The pure C routine adapts the project's T4 lunar component (9650eb6), with Vietnam civil time UTC+7 and Gregorian years 2006–2049. nn_chat_next_day advances a valid Gregorian date or returns zero. These functions do no I/O. The month path computes only at lunar boundaries. CLOCK remains the time-validity signal. No network or host month table is needed.

## Provisioning contract v2 (retained)

Use [nn_chatbot.h](nn_chatbot.h) and [nn_chat_app.h](../../app/nn_chat_app.h). Firmware owns the radio, timeouts, credential storage and endpoint validation.

Set **no_saved_wifi** from the boot credential check. True dispatches SCAN during creation, so initialize the queue first. If the check is asynchronous, leave it false and send FIRST once when required. SET maps to ASK. The Settings Wi-Fi row uses the same confirmation. Supply **server_url** from storage or the product factory default. The simulator uses a reserved example endpoint.

Every command has a fresh positive ID. Reply with NN_CHAT_PROVISION and the matching data.setup.id. A false send return is an immediate failure. For any accepted command, send the indicated terminal report or FAILURE with FAILED, PASSWORD, TIMEOUT or STORAGE. Invalid and stale results are ignored. Only send SUCCESS after a committed join.

| Request | Payload | Accepted reports |
|---|---|---|
| NN_CHAT_SCAN | None | NETWORKS with count and networks, optionally current server_url. Empty scans are valid. |
| NN_CHAT_CONNECT | data.connect.ssid and data.connect.password | Optional JOIN and WRITE progress (percent from 0 to 100, or -1), then SUCCESS with matching ssid, joined and saved. Send NETWORK separately for assistant reachability. |
| NN_CHAT_SET_SERVER_URL | data.server_url | URL_SAVED with the applied server_url. Rejection retains the previous address. |
| NN_CHAT_CANCEL | None | CANCELED after teardown. Report current connectivity separately. |

Pass at most 16 visible networks, strongest first, with 1 to 4 bars, secured flag and nonempty NUL-terminated UTF-8 SSID. Scan records and endpoint reports are copied on dispatch. Keep other borrowed strings including SUCCESS.ssid immutable for the session. Provide printable ASCII for editable endpoints. Limits exclude NUL and count bytes (SSID 32, password 64, endpoint 255). The keyboard emits printable ASCII. Open networks use an empty password.

Treat request memory as sensitive. Never log it. Erase queue copies after consumption. The editor masks credentials by default and destroys the field on exit. The adapter clears the outgoing password after the callback. No password is kept in the reducer state or returned by firmware. The static scan array occupies 560 bytes and the confirmed URL buffer 256 bytes per instance.
