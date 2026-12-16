# Panel app HAL

Firmware supplies an [nn_hal_t](nn_hal.h) before it creates the panel app. The interface has no driver or protocol dependencies.

| Operation | Contract |
|---|---|
| Display flush | Submit a native-coordinate RGB565 rectangle with its byte stride. Consume or copy the pixels before returning. The LVGL adapter acknowledges the flush after the call. |
| Touch input | Poll a single touch sample in display coordinates. A false result releases the pointer. The adapter bounds coordinates before sending them to LVGL. |
| Backlight | Set a normalized integer percentage. The adapter caps requests above 100. |
| Wall clock | Supply UTC epoch milliseconds and the offset at that instant. The app formats the clock and alarm times in local time. |
| Transport send | Submit a typed configuration request, P1 device command or P1 alarm acknowledgment. Return false when the request was refused. |
| Transport receive | Poll a single ordered configuration, alarm, availability, report or command-result event. Match configuration results to their request ID and validate P1 records before delivery. |

See [nn_hal_lvgl.h](nn_hal_lvgl.h) for binding RGB565 buffers and touch. The host owns the LVGL display, buffers, input and clock. After initializing the token table, create the app on a screen with [nn_panel_app_create](nn_panel_app.h). Call the poll function with the host's monotonic millisecond counter on the LVGL thread. The app releases its layout and state with the screen. Keep HAL storage, alarm backing storage and borrowed model text alive for the session. Snapshot arrays only have to survive the receive call and its consumer, since Home copies its primary-device summaries before polling again.

Home requests configuration on boot, shows the most recent failure, and retries after five seconds. A request with no response times out after three seconds. Manual retry shows loading again. The host can handle area and rail navigation intents. Home has no device controls, and a pending command elsewhere does not replace a reported Home reading. AppShell sends acknowledgment through the HAL and retains the critical modal if the host refuses it.

Give the app enough AlarmCenter storage for the configured alarm sources and a reserved link warning. Poll returns false when alarm storage is exhausted so the host can report the capacity problem and arrange a resync. Accepted latches remain visible.

The simulator mock supplies a framebuffer sink, pointer, backlight, clock, six Home areas and a fan command fixture. Native Home cases cover loaded, loading, empty, configuration error, offline, an active warning, a pending command and Vietnamese layout. The simulator has no panel-specific driver.
