# RFC 002: Banner and Toast

Status: draft (Gate 2: specimen review)      Type: E (two new widgets)

**Problem.** PLAYBOOK §9 shows a warning as a persistent banner at the top until the issue is resolved, and an info
event as a toast that hides itself after 3 s. §6.2 ends a failed device command (timeout, rejected) with a short
error toast. Nothing in the system shows either yet; the Dialog (RFC 001) covers only the critical level.

**Why not use an existing one.** A Dialog blocks the screen, which a warning or an info event must not do. A
ListItem or a DeviceCard status line belongs to one device; a warning about the system or a room has no card to sit
in, and a failed command from a control without a status line of its own (a toggle in a list row) has nowhere to be
said.

**Where they are used (≥ 2 places).**
- Banner: §9 warnings; a critical alarm that was acknowledged but is still active (ISA-18.2: the alarm stays in
  view until it clears); system notices (an update is ready, the controller restarts tonight).
- Toast: §9 info events (a schedule switched a device, settings saved); §6.2 failed commands from controls without
  a status line.

**Banner anatomy (BEM).** `nn-banner`, `__icon` (status icon, always there: its shape says the status too),
`__title` (the message; wraps), `__meta` (optional: the time, and the source if it fits; one line), `__action`
(optional: one `nn-button`, ghost, sm).

**Toast anatomy (BEM).** `nn-toast`, `__icon` (optional status icon), `__text` (the message; wraps).

**Modifiers.** None on either.

**States.**
- Banner: `data-status` = info | warning | critical: the icon's color and shape, nothing else (ISA-101: the surface
  stays neutral). The action brings its own button states.
- Toast: `data-status` = info | error (a failed command, in the critical color); `:popover-open` while it is on
  screen (web).

**Banner behavior.**
- In the screen's flow at the top of the content area, under the status bar; the AppShell (a later pattern) owns
  that slot. The banner itself is not a control: only its action takes a tap.
- No close button: the module that raised it removes it when the condition clears (§9: "dismissed when the issue is
  resolved"). Several warnings at once are the alarm pattern's job (§9: sort by level, then time); it can say how
  many in the action's label ("3 alarms").
- One row tall (`control.row-height`) with or without the action, so a banner does not change height when its
  action comes or goes. A long title wraps: two lines still fit in the row on the panel (a third grows it); on the
  web the row grows from the second line.
- Enters with a fade (`motion.duration.enter`); leaves at once, and the content moves up (§10: no animated layout).

**Toast behavior.**
- Over the bottom of the screen, centered, `space.lg` above the edge, at most `layout.toast-width` wide.
- Hides itself after `toast.duration` (§9: 3 s). One at a time: a new toast replaces the one on screen and starts the
  time again (the newer message wins; both are in the event history the alarm pattern keeps).
- Never takes the focus or a tap: taps go through to the screen below.
- No action button: a timed control is hard to reach in time (WCAG 2.2.1). To try a failed command again, the user
  taps the control again.
- Fades in over `motion.duration.enter` and out over `motion.duration.exit` (§10: opacity only).

**New tokens.** Mode `layout.toast-width` (web 480 px, 7" 640 px: the Vietnamese command errors of the catalog, about
50 characters, fit on one line on the panel); base `motion.duration.dwell` (3 s, §9); component
`banner.*` and `toast.*` from semantic, mode and base tokens. The banner sits on `bg.surface-2` like the dialog; the
toast on `bg.surface-3`, a step lighter (dark) or darker (light) than the cards it covers, with a border and no
shadow.

**A11y.**
- Banner: `role="alert"` for warning and critical, `role="status"` for info. The icon is `role="img"` with the
  status word as its name (from the catalog), so a screen reader hears the level and not only the text.
- Toast: `role="status"` (polite) for info, `role="alert"` for error. Not focusable.
- Both: status is icon + color + text, never color alone.

**Platform notes.**
- Web: the toast is a `popover="manual"` element (top layer, above a modal dialog's backdrop, no light dismiss);
  enter and exit are opacity transitions with `@starting-style`. Shown in place in the specimen, it has no
  `popover` attribute.
- LVGL (after Gate 2): the banner is an object in the screen's flex column; the toast lives on `lv_layer_top()`,
  aligned bottom-middle, not clickable (taps pass to the screen), hidden by an `lv_timer`; the fades animate `opa`.

**Breaking change.** No. Dialog's private fade keyframe becomes the shared `nn-fade-in` in `base.css`.

**Open for review.**
- 3 s (§9) is short for a two-line message; Material keeps a snackbar 4 to 10 s. A length-based dwell time is
  possible later; it needs no change to the widget's API.
- `control.row-height` makes the banner 72 px tall on the panel (12 % of the screen height).
- In the light theme `bg.surface-3` is the canvas color: over the canvas only its border sets the toast apart (over
  cards it is a step darker). An inverse surface (a dark toast) would stand out more, but needs its own text and
  status colors.

**References.** ISA-101 and ISA-18.2 (alarm banner and alarm states: an acknowledged alarm stays in view until it
clears; no color-only signals); Material Design banners (persistent, at the top, one or two actions; Material 2) and
snackbars (bottom, transient, one at a time); Siemens iX toast and message bar; Apple HIG (no toast: status shows in
place or in an alert, as a failed command already shows in its own control first).
