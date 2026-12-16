# RFC 011: Checkbox

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Forms and filters need "any number of these": the days a schedule repeats on, the alarm levels the
history shows, the devices a scene includes, "skip public holidays". Nothing in the system picks several options.

**Why not use an existing one.** The Toggle is a device on/off: it sends a command and waits for the device
(pending, §6.2). Using it for a form choice would promise a device action that does not happen, and seven toggles
for seven days take much more room. The SegmentedControl picks exactly one. A Radio (one of a list) is not needed
yet (Nam, 2026-12-15).

**Where it is used (≥ 2 places).** Schedule repeat days, the alarm history filter, the devices of a scene or a group,
one-off options in a form (skip holidays, notify the manager).

**Anatomy (BEM).** `nn-checkbox` (a button, `role="checkbox"`), `__control` (holds the box, one label line tall),
`__box`, `__mark` (Material Symbols `check`, or `remove` for mixed), `__label` (optional; then `aria-label`).

**Modifiers.** None.

**States.** `aria-checked` true / false / mixed, `:disabled`, `:active` (pressed), `:focus-visible` (focused),
`:hover` (web only). No pending and no error: a checkbox changes a form at once; the form's Save sends it.

**Behavior.**
- The whole button (box + words) is the tap target, at least `hit-area.min` in both directions. It is as wide as its
  content, never stretched by its parent, so a row of them lines up at the start.
- The box sits on the label's first line; a long label wraps under itself, the box stays at the top.
- A tap flips it at once and reports the new value. Mixed (set by the caller for a parent whose children are partly
  checked) goes to checked; the specimen shows a parent kept in step with its children.
- Pressed / hover: a halo of `text.primary` at the state opacity around the box, behind it.

**New tokens.** Component `checkbox.*`: box `icon.size.md` with a `stroke.icon` rim in `text.secondary`, radius
`radius.sm`, checked fill `accent.default` with an `on.accent` mark, label `type.body` in `text.primary`, gap
`space.sm`, halo `space.xs`, tap target `hit-area.min`. No new semantic, mode or base tokens.

The rim is `text.secondary`, not `border.strong`: `border.strong` reaches only 2.81:1 on the dark card surface
under the pressed halo (WCAG 1.4.11 needs 3:1). 7 new audit pairs.

**A11y.** `role="checkbox"` with `aria-checked`; Space / Enter toggle (it is a button). A group sits in a
`role="group"` named by the caller.

**Platform notes.** LVGL (when the firmware needs it): `lv_checkbox`. `LV_PART_INDICATOR` is the box with
`LV_STATE_CHECKED`; mixed is a user state with a dash symbol; `lv_obj_set_ext_click_area` grows the tap area to
the hit area.

**Open for review.**
1. Box size `icon.size.md` (24 px on 7", 28 px on 4.3") with a 2 px rim.
2. The pressed halo instead of a layer over the whole row.

**Code.** `tokens/component/checkbox.json`, `design/specimen/components/checkbox.css`, `checkbox.spec.json`,
factory `NN.checkbox`, specimen `design/specimen/checkbox.html`.
