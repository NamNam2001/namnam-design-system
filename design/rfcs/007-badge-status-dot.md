# RFC 007: Badge and StatusDot

Status: draft (Gate 2: specimen review)      Type: E (two small new widgets)

**Problem.** Screens need to mark a count or a short tag on something else (an alarm count on a navigation tab,
"New" on a setting), and to show a device's health in a row or a detail screen without a whole DeviceCard. Today the
DeviceCard draws its own status dot and the StatusBar its own count; nothing else can.

**Why not use an existing one.** The DeviceCard's status row belongs to the card. The StatusBar item is a control in
the bar. A Button is a tap target; a badge is not.

**Where they are used (≥ 2 places).**
- Badge: the alarm count on the navigation's Alarms tab (navigation RFC, next); "New" next to a setting; the number
  of devices in an area header.
- StatusDot: a device detail screen's header (health next to the name); rows of a device table on the web; the
  Alarms screen's history (the level of a past event).

**Anatomy (BEM).**
- `nn-badge`: one element, a pill with a number or a short word.
- `nn-status-dot`: `__dot` (the colored dot) and `__label` (the words; always there: the state is never color alone).

**Modifiers.**
- Badge `tone`: neutral | accent | critical, default neutral. Neutral for counts that are not alarms; accent for
  "New"; critical for a count of critical alarms. No warning tone: dark text on amber would need a new semantic
  color (`on.warning`); a warning count uses neutral, and the place it sits says what it counts.
- StatusDot: none.

**States.**
- StatusDot `data-status` = ok | warning | critical | info | offline, as the DeviceCard: the dot takes the status
  color; for warning and critical the words do too (audited as text on a surface).
- Badge: none. Not interactive; neither of them takes a tap or the focus.

**Behavior.**
- A count above `max` (default 99) shows as "99+"; zero hides a count badge (the caller decides for words).
- Numbers through `Intl.NumberFormat` (`NN.num`).
- The badge is as tall as a caption line and has `line-height: 1`, so it sits on a line of text without growing it.
  It is never narrower than tall: a one-digit count is a circle on the glass.
- The dot is `status-dot.size` tall and round on the glass (`height / display.pixel-aspect` wide, §13).

**New tokens.** Component `badge.*` (height and text from `type.caption`, padding `space.xs`, radius pill;
neutral `bg.surface-3` / `text.primary`, accent `accent.default` / `on.accent`, critical `status.critical-strong` /
`on.critical`) and `status-dot.*` (dot `space.xs` as the DeviceCard's, gap `space.xs`, caption text, colors from
`status.*`, offline `text.secondary`). No new semantic, mode or base tokens.

**A11y.**
- Badge: plain text. A count badge gets an accessible name from the caller where the number alone says too little
  ("3 critical alarms").
- StatusDot: the dot is `aria-hidden`; the label carries the state.

**Platform notes.**
- LVGL (when the firmware needs it): a badge is an `lv_label` with a background, padding and `LV_RADIUS_CIRCLE`; a
  status dot is a small `lv_obj` and an `lv_label` in a flex row.

**Open for review.**
1. No warning tone on the badge (above).
2. The status words take the color for warning and critical, as on the DeviceCard.

**Code.** `tokens/component/badge.json`, `design/specimen/components/badge.css`, `badge.spec.json`,
`status-dot.spec.json`, factories `NN.badge`, `NN.statusDot`, specimen `design/specimen/badge.html`.
