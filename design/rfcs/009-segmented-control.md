# RFC 009: SegmentedControl

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Many device settings are one choice out of a few: an air conditioner's mode (cool / heat / auto / fan),
a fan speed (low / medium / high), a schedule's days view. Screens also switch between two or three views of the same
thing (Alarms: active / history). PLAYBOOK §8.4 lists Tabs / SegmentedControl as missing.

**Why not use an existing one.** A Toggle is two states of one thing. A List of rows with a chevron opens another
level for each choice, which is slow for three options that fit side by side. The Slider is for a continuous value;
a fan speed with named steps reads better as words.

**One widget for both uses.** A SegmentedControl serves to pick a value (it then sends a device command) and to
switch views in a screen. Separate underlined Tabs would be a second way to do the same thing; on a small panel the
segmented form is also the bigger tap target. Navigation between screens is not this widget (navigation RFC, next).

**Where it is used (≥ 2 places).** AC mode, fan speed, Alarms screen active / history, a chart's range (day / week).

**Anatomy (BEM).** `nn-segmented` (the track, `role="radiogroup"`), `__option` (a button, `role="radio"`), `__icon`
(optional), `__label` (optional when there is an icon; then the option is named by `aria-label`).

**Modifiers.** `width`: fill (the full width, shared by content: a long label gets more room than "Off"). Default: as
wide as its options. An option is never narrower than tall on the glass, nor than `hit-area.min` (icon-only).

**States.**
- Option: `aria-checked="true"` (selected), `aria-busy="true"` (a device command is pending: the option shows as
  selected, with a spinner in place of its icon, §6.2), `:disabled`, `:active` (pressed), `:focus-visible`
  (focused), `:hover` (web only).
- Group: `aria-disabled="true"` disables every option (a device offline).

**Behavior.**
- Two to five options. Each option is `control.height.sm` tall, at least `hit-area.min`; the track adds
  `segmented.inset` around them.
- Selected: the option takes the accent fill with `on.accent` words; the others stay on the track, neutral.
- Device commands (§6.2): a tap shows the new option as selected at once with a spinner (desired). On ack the spinner
  goes; on error or timeout the selection returns to the reported option and the caller says why (a Toast, or the
  status line of the card it sits in). While pending, the other options still take a tap: the newest choice wins.
- Switching views needs no pending state: the view changes at once.
- Keys (web): arrow keys move the choice within the group, as a radio group.

**New tokens.** Component `segmented.*`: option height `control.height.sm`, inset `space.2xs`, track radius
`radius.md`, option radius `radius.sm`, gap `space.2xs`, option padding `space.md`, track `bg.canvas` with a
`border.default` rim, option words `text.secondary`, selected `accent.default` / `on.accent`, state layers
`text.primary` (unselected) and `state.layer-fill` (selected, as the primary Button), label `type.label` at medium
weight, icon `icon.size.md`. No new semantic, mode or base tokens.

**A11y.** `role="radiogroup"` named by the caller; options are `role="radio"` with `aria-checked`; roving tabindex
(only the selected option is in the tab order).

**Platform notes.** LVGL (when the firmware needs it): `lv_buttonmatrix` with `LV_BUTTONMATRIX_CTRL_CHECKABLE` and
one-checked mode would be cheapest, but its options cannot hold a spinner; a flex row of `lv_button`s in a radio
group (`LV_OBJ_FLAG_EVENT_BUBBLE`) is the plan.

**Open for review.**
1. One widget instead of SegmentedControl + Tabs (above).
2. The selected option takes the accent fill (as the Toggle's on state), not a neutral raised segment: a neutral
   segment does not reach 3:1 against the track on the panel.

**Code.** `tokens/component/segmented.json`, `design/specimen/components/segmented.css`, `segmented.spec.json`,
factory `NN.segmented`, specimen `design/specimen/segmented.html`.
