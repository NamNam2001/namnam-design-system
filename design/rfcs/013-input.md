# RFC 013: Input

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** The panel needs typed text in a few places: the Wi-Fi password (the Settings screen has a Wi-Fi row and
no way to join), a device or room name, the controller's address, a PIN, a value typed exactly. PLAYBOOK §8.4 lists
Input / Select as "if data entry is needed": it is, for Wi-Fi at least.

**Why not use an existing one.** Nothing takes text. A Stepper or a Slider takes a number in steps, not a password.

**Where it is used (≥ 2 places).** Wi-Fi join, device rename, controller address, PIN entry with the Keypad
(RFC 014), find a device (search with clear).

**Anatomy (BEM).** `nn-input` (the block: label, field, message), `__label` (a `<label for>`, always shown),
`__field` (the box), `__icon` (optional leading), `__control` (the native `<input>`), `__action` (optional trailing
icon button: show / hide a password, or clear), `__message` (helper or error), `__message-icon` (the error icon).

**Modifiers.** None. One size: the field is `control.height.md`.

**States.** Focused `:focus-within` (the focus ring on the rim), hover (web: a stronger rim), pressed (a state layer
in the field), disabled (`:disabled` on the control), error (`data-status="error"` on the block, `aria-invalid` on the
control).

**Behavior.**
- The label is always above the field; a placeholder is an example ("e.g. Meeting room A"), never the label.
- Error: the rim and the message in `status.critical`, the message starts with an error icon (never color alone).
  The caller sets and clears it; the specimen clears it as soon as the text is valid again.
- Password: a show / hide action (`aria-pressed`). Clearable: a clear action, only while there is text.
- On the panel the control has `inputmode="none"`: there is no system keyboard, the screen shows the Keypad or the
  Keyboard (RFC 014, 015) and they type into the focused field.
- Enter submits.

**New tokens.** Component `input.*`: field `control.height.md`, padding `control.padding-x.md`, radius `radius.md`,
fill `bg.canvas` (an inset field on a card), rim `border.strong` (hover `text.secondary`), text `type.body` in
`text.primary`, placeholder `text.secondary`, label and message `type.caption` in `text.secondary`, icons
`icon.size.md` in `text.secondary`, error `status.critical`, action `hit-area.min` wide. No new semantic, mode or base
tokens. 10 new audit pairs (the rim reaches 3:1 on a card and on the canvas; the placeholder 4.5:1).

**A11y.** Native `<input>` named by its `<label>`; the message is `aria-describedby` and `aria-live`; `aria-invalid`
on error; the action has a localized name (Show / Hide password, Clear).

**Platform notes.** LVGL (when the firmware needs it): `lv_textarea` in one-line mode
(`lv_textarea_set_password_mode` for a password), labels above and below, `LV_STATE_FOCUSED` for the ring, bound to
the keyboard with `lv_keyboard_set_textarea`.

**Open for review.**
1. The field fill is the canvas (an inset field), not the card surface.
2. The label above in caption size rather than a floating label (cheaper on the MCU, never hides).

**Code.** `tokens/component/input.json`, `design/specimen/components/input.css`, `input.spec.json`, factory
`NN.input`, specimen `design/specimen/input.html`.
