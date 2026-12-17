# Chatbot display adapter

Use one serialized UI task. T4/T6/T7 call the reducer through the screen adapter. Recompile the host and resize queue slots to sizeof(nn_chat_request_t) for contract v2. Copy the entire request synchronously without blocking. The existing building-control P1 transport and schema stay unchanged.

- T4 supplies wall time and offset through the generic HAL. CLOCK supplies validity, last sync and the lunar record keyed by local YYYYMMDD. A missing lunar record uses date zero. Weather supplies last update, source day, freshness, condition and independent tenths-of-degree fields. A stale record retains the last observation. Use INT_MIN for a missing temperature.
- T6 reports ordered phases. Accepted wake or PLAY sends a new positive session/turn pair. Send THINKING at the reply-pending boundary. A matching IDLE, RETRY, FATAL or service loss closes the turn. Send IDLE after error recovery. Message IDs increase across a session, revisions increase per message. Send complete UTF-8 replacement strings. Both user and Nube message bodies use the Vietnamese Montserrat subset. The UI retains twelve snapshots of up to 384 bytes plus NUL each (4608 text bytes plus terminators and metadata). Oversize messages end in three dots. Keep accepted final text within this bound. Confirm the bound on hardware.
- A STOP, VOLUME or LANGUAGE request has a nonzero ID. Answer RESULT with that ID, acceptance and the applied value. REPORT is an authoritative unsolicited update (including hardware keys), with a percentage range and step for volume. A matching report settles a pending setting. A differing report updates the rollback value. Locale changes are for design previews. The ESP build fixes chrome to English and omits the selector. Idle and request deadlines use monotonic milliseconds, independent of wall time.

## Provisioning contract v2

Use [nn_chatbot.h](nn_chatbot.h) and [nn_chat_app.h](../../app/nn_chat_app.h). This replaces BEGIN, METHOD and the access-point and Bluetooth fields. Firmware owns the radio, timeouts, credential storage and endpoint validation. The UI never starts a portal.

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
