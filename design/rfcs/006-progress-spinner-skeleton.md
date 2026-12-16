# RFC 006: Progress, Spinner and Skeleton

Status: draft (Gate 2: specimen review)      Type: E (three small new widgets)

**Problem.** Screens wait for things: a firmware update downloads, a calibration runs, a screen opens before its data
has arrived from the devices. The Home screen spec (`design/screens/home.spec.md`) lists Progress / Skeleton as
missing. Today only the Button (`aria-busy`) and the DeviceCard / Setpoint (pending command) have their own spinners,
inside themselves.

**Why not use an existing one.** The Slider has a track and a fill but takes input; a progress bar must not look or
act like a control. The spinners inside Button and DeviceCard belong to those widgets (a pending command), not to a
screen or a panel that is loading.

**Where they are used (≥ 2 places).**
- Progress: a firmware update (download, install), a calibration or a self-test, copying a schedule to many devices.
- Spinner: a screen or a panel waiting for data with no idea of its shape (a list of Wi-Fi networks being scanned);
  the EmptyState / ErrorState pattern's "loading" form (next RFC).
- Skeleton: Home before the first reading of each area arrives; a device detail screen before its values arrive.

**Anatomy (BEM).**
- `nn-progress`: `__header` (optional) with `__label` (what is happening; one line) and `__value` (the amount:
  "42 %", or words such as "Installing…"); `__track`; `__fill`.
- `nn-spinner`: one element, a ring with a gap that turns.
- `nn-skeleton`: one element, a flat placeholder shape.

**Modifiers.**
- Spinner `size`: sm | md | lg (icon sizes md / lg / xl), default md.
- Skeleton `shape`: text | block | circle, default text. A text skeleton takes a type role's line box: `size` body
  (default) | title | display, so a placeholder line is exactly as tall as the line it stands for and nothing moves
  when the data arrives.

**States.**
- Progress: determinate (`aria-valuenow` 0 to 100); indeterminate (no `aria-valuenow`: a short segment slides
  along the track); `data-status="error"`: the fill turns the critical color and stops where it was, and the
  `__value` words say what failed (color + text).
- Spinner and Skeleton have no states. Not interactive: none of the three takes a tap or the focus.

**Behavior.**
- Progress updates in steps (the caller sets the value); the fill does not animate between values (§10: no layout
  animation). Only the indeterminate segment moves, inside the track.
- The spinner turns at `motion.duration.spin`, like the Button's. It is round on the glass: `height /
  display.pixel-aspect` wide (§13).
- **Skeletons do not shimmer or pulse.** A flat placeholder costs nothing on the MCU; a shimmer across a whole screen
  is a continuous full-screen redraw (§13: no continuous full-screen animation). The web matches the panel.
- A text skeleton is the line's height less `skeleton.inset` above and below, so it reads as a line of text and not
  as a box. In a group of lines the last one is shorter (60 %), as a paragraph ends.
- The caller shows the real content in place of the skeletons when it arrives, all at once per card (no staggered
  pop-in).

**New tokens.** Component `progress.*` (track and fill as the Slider's: `bg.canvas` track with a `border.strong`
rim, `accent.default` fill, `status.critical` for an error; label and value from `type.body` / `type.caption`),
`spinner.*` (sizes from `icon.size.*`, stroke `stroke.icon`, color `text.secondary`: loading is normal, so the
spinner stays neutral, ISA-101), `skeleton.*` (fill `border.subtle`, radius `radius.sm`, inset `space.2xs`). No new
semantic, mode or base tokens.

**A11y.**
- Progress: `role="progressbar"` with `aria-valuemin` 0, `aria-valuemax` 100, `aria-valuenow` when determinate,
  `aria-valuetext` from the `__value` words, named by its label.
- Spinner: `role="status"` with a name from the catalog ("Loading"), unless the caller marks it decorative (a label
  next to it already says it).
- Skeleton: `aria-hidden="true"`; the region that is loading carries `aria-busy="true"`.

**Platform notes.**
- Web: plain elements; the segment and the spinner use transform animations.
- LVGL (when the firmware needs it): Progress is an `lv_bar` (`LV_BAR_MODE_NORMAL`; indeterminate as an animated
  `start_value` / `value` pair, the bar's own range animation); the Spinner is `lv_spinner` with the arc width from
  `stroke.icon`; a Skeleton is an `lv_obj` with a background and no children.

**Open for review.**
1. No shimmer on skeletons (above). The usual web pattern shimmers; a static one is calmer and free on the MCU.
2. The spinner is neutral (`text.secondary`), not the accent color.
3. Progress has no cancel button of its own; a screen that can cancel puts a Button next to it.

**Code.** `tokens/component/progress.json`, `design/specimen/components/progress.css` (all three blocks),
`progress.spec.json`, `spinner.spec.json`, `skeleton.spec.json`, factories `NN.progress`, `NN.spinner`,
`NN.skeleton`, specimen `design/specimen/progress.html`.
