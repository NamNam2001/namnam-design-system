# Screen: Alarms
Status: composed (step 5) in [`panel.html`](panel.html), 2026-12-15: Nam asked to build everything ("làm hết cho tôi
đi"), taken as the Gate 1 go-ahead; the open points below stay open for review.
Brief: [2026-12-15 screen templates](../requests/2026-12-15-screen-templates.md)
ISA-101 level: alarm summary (a support display beside levels 1 to 3)     Platform: embedded-7in (web later)

**Purpose.** List what is wrong now, most severe first, and what happened before, so the operator can go to the
cause.

**Structure.** AppShell (RFC 005) › StatusBar › NavRail (Alarms is a top-level destination: a title, no back) › one
scrolling column:
1. **Active**: a List of the alarms in the AlarmCenter's list, sorted by level, then the newest first (the
   banner's order, RFC 003). A row: the level's icon in its status color, title · source, subtitle with the level
   and the state in words ("Critical · Acknowledged 14:33", "Critical · Back to normal, waiting for acknowledgment",
   "Warning"), the raise time at the end, and a chevron: the whole row opens the source's area (§8.3: one target).
   When the list is empty: one row "No active alarms".
2. **History**: the AlarmCenter's event history (the last 50, newest first, neutral icons), as in the alarm
   specimen. Read-only rows.

No banner on this screen: the list says more than the banner would. The alarm dialog still comes over it, and
acknowledging stays in the dialog only, so there is one place and one way to do it.

**Navigation.**
- Entered from: the status bar's alarm count (any screen), the banner's action ("View", "n alarms").
- Exits to: back (the screen it came from), an area (tap on an active row), Home.

**Data.**

| Field | Source | Notes |
|---|---|---|
| alarms (id, level, title, body, source, raised, acknowledged, cleared, active) | AlarmCenter state (RFC 003) | local |
| history (kind, level, title, source, time) | AlarmCenter state | local, last 50 |
| area of an alarm's source | controller configuration | needed for the row's target |

**Screen states.**
- empty: "No active alarms" and the history below it (or "No events yet").
- offline: the list as it was when the link dropped; the panel's own warning is the first warning row; the
  AppShell says "Offline" (RFC 005).
- loading, error: none (local data).
- long-running operation: none.

**Long-flow statechart.** None on the screen; the alarm states are RFC 003's.

**Safety rules.** No acknowledge, shelve or silence on the list (they stay in the dialog, or are out of scope).

**Widgets used (have / missing).**

| Part | Widget / pattern | State |
|---|---|---|
| Frame, alarm count, connection | AppShell, StatusBar | have (Gate 2 pending) |
| Critical alarm over the screen | Dialog via AlarmCenter | have (Gate 2 pending) |
| History rows | List, ListItem (read-only) | have |
| Active rows | ListItem `--interactive` with a chevron | have |
| The level's color on an active row's icon | ListItem `status` (c864c44) | have |
| Navigation | NavRail in the AppShell (RFC 010) | have (Gate 2 pending) |

**As composed.** Equal raise times are ordered by the raise sequence. The panel's own offline warning is a row with
no area to open (not interactive).

**Content.** Existing catalog strings: `level.*`, `event.*`, `acknowledgedAt`, `backToNormalAt`, `eventHistory`,
`noEvents`. New for step 5: "Alarms" (screen title), "Active", "No active alarms", "Waiting for acknowledgment".
Longest row (Vietnamese): "Đã bình thường lại, chờ xác nhận" in the subtitle, one line on the 7" row.

**Platform notes.** 7": one column, full width (976 px). 4.3": the same column, 752 px wide; rows are 80 px
(`control.row-height`), so about four rows show under the status bar. Web: the same list, max width as a dialog-wide column.

**Done criteria.** Gate 1 approved; ListItem status (D) and the AppShell navigation (F) through Gate 2; then step 5:
`design/screens/alarms.html` with the AlarmCenter's simulation, `npm run verify` passing.

**Open for review.**
1. Acknowledging only in the dialog (not from the list).
2. Shelving and silencing alarms (ISA-18.2) are out of scope for now.
3. History filters (by level, by area) left out.
