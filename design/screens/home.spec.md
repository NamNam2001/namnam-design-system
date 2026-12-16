# Screen: Home
Status: composed (step 5) in [`panel.html`](panel.html), 2026-12-15: Nam asked to build everything ("làm hết cho tôi
đi"), taken as the Gate 1 go-ahead; the open points below stay open for review.
Brief: [2026-12-15 screen templates](../requests/2026-12-15-screen-templates.md)
ISA-101 level: 1 overview     Platform: embedded-7in (web later)

**Purpose.** Show at a glance whether every area is normal, and take the operator to the one that is not in one tap.

**Structure.** AppShell (RFC 005) › StatusBar › banner slot › area grid.
- Area grid: one DeviceCard `--interactive` per area (the whole card is the touch target, §8.3): icon of the area's
  kind, area name, its key reading (value + unit), and the area's worst status in the status line ("2 warnings",
  "Normal", "Offline since 14:30"). Three columns on the 7" panel (976 px of content: cards 315 px wide; four columns
  cut "Air handling unit 2" short).
- Measured on the 7" frames so far: StatusBar 48 px, Banner 72 px, DeviceCard 193 px, gaps 16 px, bottom padding
  24 px: with a banner two rows of cards fit (514 of 552 px); more areas scroll vertically, the status bar stays.
- Sort: by status (critical, warning, offline, normal), then by the order the installer set; an area that turns
  abnormal moves up only when the screen is opened again, never under the operator's finger.

**Navigation.**
- Entered from: power-on, the home action from any screen, 5 minutes without a touch on another screen (proposal).
- Exits to: Area (level 2, not specified yet) by tapping a card; Alarms by the status bar's alarm count or the
  banner's action; the alarm dialog may cover it at any time (RFC 003).

**Data.**

| Field | Source | Notes |
|---|---|---|
| area id, name, kind, order | controller configuration | set by the installer |
| key reading (value, unit, decimals) | controller, reported | which reading is "key" is per area kind |
| worst status, alarm count per area | derived on the panel from the AlarmCenter and device states | |
| online | ConnectionState (RFC 005) | |

No desired state: the overview sends no command. The area summary needs the data contract (§16.14, H) before
step 5.

**Screen states.**
- loading: after power-on until the first configuration arrives: the AppShell with the grid's place empty and a
  progress indicator (missing: Progress / Spinner / Skeleton).
- empty: no area configured: one message with what to do ("No areas yet. Add them in the controller's setup.")
  (missing: EmptyState).
- error: the configuration could not be read: message and the time of the last try; the panel keeps retrying
  (missing: ErrorState).
- offline: the cards keep their last reading and say "Offline since HH:MM"; the panel's own warning in the banner
  (exists: ConnectionState, RFC 005).
- long-running operation: none on this screen.

**Long-flow statechart.** None.

**Safety rules.** No device control on the overview: a mis-tap only opens an area.

**Widgets used (have / missing).**

| Part | Widget / pattern | State |
|---|---|---|
| Frame, clock, alarm count, connection | AppShell, StatusBar | have (Gate 2 pending) |
| Warnings and the panel's offline warning | Banner via AlarmCenter | have (Gate 2 pending) |
| Critical alarm over the screen | Dialog via AlarmCenter | have (Gate 2 pending) |
| Area card | DeviceCard `--interactive` | have |
| Area card's status with a count ("2 warnings") | DeviceCard status text | have (new catalog string only) |
| Home action / back on other screens | NavRail in the AppShell (RFC 010); Home again from an Area | have (Gate 2 pending) |
| Loading | Skeleton placeholder cards (RFC 006) | have (Gate 2 pending) |
| Empty, error | EmptyState (RFC 008), error with "Try again" | have (Gate 2 pending) |

**As composed.** The rail takes about 120 px of the width, so the grid is three columns of about 270 px on the 7"
(six areas and a banner fit without scrolling) and of about 200 px on the 4.3". Data is mock (six areas). The area
status text uses plural rules (`area.warning.one/other`, `area.critical.one/other`).

**Content.** Area names come from the installer (in the panel's language). Existing catalog strings: `status.ok`
("Normal", in Vietnamese the longest status, already fits the 7" card), `connection.offlineSince`. New ones for
step 5: the area status with a count ("{n} warnings", "{n} alarms"), the empty and error messages. Numbers through
`NN.num`; times 24 h `HH:MM`.

**Platform notes.** 7": three columns, vertical scroll. At 800×480 the composed panel's three columns are about
200 px wide. Cards are 206 px tall with a one-line status, and grow by 24 px for each additional status line.
The grid scrolls beneath the status bar. Web: the same cards in an auto-fill grid; the AppShell's
status bar becomes the app header.

**LVGL implementation (P5).** [nn_panel_app.c](../../ui-embedded/app/nn_panel_app.c) places Home inside
AppShell. [nn_home.c](../../ui-embedded/app/nn_home.c) renders the area grid, loading placeholders, and the
empty and retry views from P1 snapshots and events delivered through the [HAL](../../ui-embedded/app/README.md).
The status bar stays in place when the grid scrolls. Area and Alarms actions report navigation intent to
the host. Home continues to show last reported readings while a separate device command is pending.
The simulator compares all three columns, card geometry and visible status text with this web panel at
1024×600 and 800×480 in dark and light. The comparison accounts for whole status lines when the provisional
LVGL font and the browser font wrap the same text differently.

**Done criteria.** Gate 1 approved; the missing parts through their own gates; then step 5: `design/screens/home.html`
in the 7" frame with mock data and a button for every screen state, `npm run verify` passing.

**Open for review.**
1. No quick toggles on the overview (ISA-101 level 1 shows state; control lives one level down). A favorite-devices
   row could come later.
2. The return to Home after 5 minutes without a touch.
3. Three columns: six areas without scrolling when a banner is shown.
