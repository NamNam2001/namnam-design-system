# RFC 004: StatusBar

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** PLAYBOOK §9 puts the connection state in "an indicator in the status bar", and §8.4 lists the AppShell's
status bar (time, Wi-Fi, alarms). The specimens draw a stand-in row (`ds-frame__bar`) that is not a widget: it has no
tokens, no states, nothing to tap, and nothing to port to LVGL.

**Why not use an existing one.** A Banner is a message about one condition and takes a whole row of content; a
ListItem is a row in a list. Neither holds a clock and a few small indicators on one line at the top edge, some of
them tappable.

**Where it is used (≥ 2 places).** Every screen of the panel (the AppShell, RFC 005): the time, the connection
indicator (ConnectionState, RFC 005) and the alarm indicator (AlarmCenter, RFC 003); later the web app's header.

**Anatomy (BEM).** `nn-status-bar` (a `<header>`), `__time` (the clock and date, one line), `__items` (the
indicators, at the end), `__item` (one indicator: a `<span>`, or a `<button>` when it can be tapped), `__icon`,
`__label` (optional short words: "Offline", "3").

**Modifiers.** None.

**States.**
- `__item[data-status]` = info | warning | critical colors the icon only (ISA-101); an item without it is neutral.
  An item with a status shows its label in the primary text color, a neutral one in the secondary color.
- A tappable item: default / pressed / focused / disabled (+ hover on the web), as a state layer behind the icon and
  label (§6).

**Behavior.**
- One line, the height of a small control (`control.height.sm`: 48 px on the panel, the touch minimum; 32 px on the
  web), so a tappable item meets the touch minimum without growing the bar.
- The status bar never decides anything: the AppShell passes the time and the items; `update()` changes them in
  place (no new fade, nothing moves but the changed item).
- An abnormal state always says it in words or a count next to its icon (never color alone, ISA-101). A normal
  connection is only an icon.
- No animation of its own (§10): the clock and the items change in place.

**New tokens.** Component `status-bar.*` from semantic, mode and base tokens: height `{control.height.sm}`,
background `{bg.canvas}` (the bar is part of the canvas, no border), text `{type.caption}`, icons `{icon.size.md}`,
statuses from `status.*`. Contrast pairs: the time and both label colors on the canvas, plain and pressed, and the
three status colors.

**A11y.** A `<header>` landmark. A tappable item is a `<button>` with its words as its name (the alarm count reads
"3 alarms, critical", not "3"). A read-only item with a status is `role="img"` with its words as its name; a neutral
icon is hidden from screen readers.

**Platform notes.** LVGL (after Gate 2): a flex row at the top of the screen, outside the scrolling content; a
tappable item is a `lv_button`-like object with the same state layer as the ListItem.

**Breaking change.** No. The specimens' stand-in `ds-frame__bar` stays until their frames move to the AppShell.

**Open for review.**
- 48 px is 8 % of the panel height. The indicators could be smaller with only their hit area at 48 px, but the hit
  area would then spill out of the bar.
- Clock format: 24 h `HH:MM` and a short date in the panel's language ("Mon 16 Nov"); 12 h is a setting for later.

**References.** ISA-101 (status always visible, color only for what is abnormal); Apple HIG status bar; Material
Design top app bar (Material 3).
