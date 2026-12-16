# RFC 005: ConnectionState and AppShell

Status: draft (Gate 2: specimen review)      Type: F (two modules: `connection`, `app-shell`)

**Problem.** The panel reaches its controller over Wi-Fi (ESP-Hosted), and the link can drop. PLAYBOOK §9 makes the
connection state "its own pattern: an indicator in the status bar, and the affected modules switch to disabled";
§6.2 disables a control whose device is offline. Nothing yet decides when the panel counts as offline, what the
screen shows meanwhile, or who puts the clock, the connection and the alarms on the status bar (RFC 004).

**Scope.** The panel's own link to its controller. A single device that stops answering while the link is up is
already covered: its card shows `offline` (§6.2). Not here: setting up Wi-Fi (the Settings screen), firmware
updates (a feature, §16.14), navigation (screen templates).

## ConnectionState statechart

```
 online ──link down──► lost ──link up──► online                       (a blip: nothing shown)
                        │
                        │ GRACE (3 s) after the link went down
                        ▼
                  reconnecting ──link up──► online                     (controls unlock, values refresh)
                        │
                        │ OFFLINE_AFTER (30 s) after the link went down
                        ▼
                     offline ──link up──► online                      (the warning clears)
```

| Phase | Status bar | Device controls | Cards | Alarm |
|---|---|---|---|---|
| online | `wifi` icon alone | enabled | the device's own state | - |
| lost | as online | enabled: a tap goes pending and ends by its own timeout (§6.2) | as online | - |
| reconnecting | `wifi_find` + "Reconnecting…" (neutral) | disabled | status `offline`, "Reconnecting…", last value kept | - |
| offline | `wifi_off` + "Offline" (warning icon) | disabled | status `offline`, "Offline since HH:MM", last value kept | warning `panel.connection` raised in the AlarmCenter (RFC 003): banner and history |

- The times are counted from the moment the link went down, so a link that keeps dropping does not reset them.
- Going back online clears the warning (its "Back to normal" line goes into the history); nothing else is
  announced: the banner leaving and the icon changing say it.
- While the panel is offline, it hears no alarm from the controller: the warning's body says that the values and
  alarms on screen are from the time the link went down.
- No timeout inside a phase other than the two above; the network layer keeps retrying on its own.

## AppShell

The frame every screen sits in: the StatusBar, the banner slot, the screen's content, the overlay for the alarm
dialog and the toast layer. It owns no layout values (the screen lays it out) and wires the modules together:

- The clock: `HH:MM · short date` in the panel's language, from the panel's clock.
- The alarm indicator: a button with the number of alarms in the AlarmCenter's list and the icon of the most severe
  level among them; hidden when the list is empty; a tap opens the alarm list (`onOpenAlarms`).
- The connection indicator from ConnectionState, and its warning into the AlarmCenter.
- `locked()`: true while reconnecting or offline; device modules read it to disable their controls.
- `tick(at)`: the app calls it every second (an `lv_timer` on the panel); it moves the clock and the connection
  timers. The modules hold no timers of their own, so a test drives them with a fake clock.

## Data

| Event | Fields | From |
|---|---|---|
| `link` | `up` (true / false), `at` | the network layer (Wi-Fi association and the controller session together) |
| `tick` | `at` | the app's one-second timer |

The source of truth for "connected" is the network layer; the panel shows it and never guesses. GRACE and
OFFLINE_AFTER are module constants, provisional (see Open for review).

## Widgets used

StatusBar (RFC 004), Banner, Dialog, Toast (through the AlarmCenter), DeviceCard (its existing `offline` status).
No new widget, no new token.

**Platform notes.** LVGL (after Gate 2): `ui-embedded/modules/connection/` and `app-shell/`, the statechart in
the [ConnectionState spec](../../ui-embedded/modules/connection/connection.spec.md) and
[AppShell spec](../../ui-embedded/modules/app-shell/app-shell.spec.md). The P4 reducers have no UI or timers.

**Code and test.** `design/specimen/modules/connection.js` (pure `initial`, `reduce`, `view`) and
`modules/app-shell.js` (the renderer that wires StatusBar, AlarmCenter and ConnectionState).
`tools/patterns/app-shell.test.mjs` (part of `npm run test:patterns` and `verify`) drives every branch on the
specimen's fake clock.

**Breaking change.** No.

**Open for review.**
1. GRACE 3 s and OFFLINE_AFTER 30 s are guesses: they depend on how fast the Wi-Fi link recovers on the board.
2. Locking the controls while reconnecting (before "offline"): a tap then could not be delivered anyway, but the
   cards say "Reconnecting…" for up to 30 s after a short drop.
3. A toast "Connected again" when the link comes back after a long drop: left out (the banner leaving says it).
4. Wi-Fi signal strength in the icon: left out (only connected or not).

**References.** ISA-101 (state always visible, abnormal in words, not by color alone); PLAYBOOK §6.2 (desired vs
reported, offline disables), §9 (connection as its own pattern).
