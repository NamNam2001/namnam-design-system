# RFC 014: Keyboard (on-screen keyboard and keypad)

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** The panel is touch only (PLAYBOOK §18 Q2) and has no system keyboard. The Input (RFC 013) needs keys:
letters, numbers and symbols for a Wi-Fi password or a name, and a numeric keypad for a PIN or an exact value.

**One widget, two layouts.** A keypad is the same thing as the keyboard with fewer, bigger keys: the same key look,
the same "type into the focused Input" behavior. `layout: text` (default) and `layout: numeric` (`--numeric`). LVGL's
`lv_keyboard` has the same split (text modes and `LV_KEYBOARD_MODE_NUMBER`).

**Where it is used (≥ 2 places).** Wi-Fi join, device rename, controller address (text); PIN, exact setpoint, a
schedule time typed (numeric).

**Anatomy (BEM).** `nn-keyboard` (`role="group"`, "Keyboard"), `__row` (a grid row), `__key` (a button) with
`--wide` (1.5 keys), `--space` (5 keys), `--action` (shift, delete, page keys), `--primary` (Done), `__spacer` (an empty
keypad cell). Modifier `--numeric`.

**States.** Key pressed (`:active`), hover (web only), disabled (`:disabled`), latched shift (`aria-pressed`). Keys
are **not focusable** (`tabindex=-1`, and a press does not move the focus): the Input keeps the focus, its ring and
its caret. On the web the physical keyboard types directly.

**Behavior.**
- Text: QWERTY letters; `?123` numbers and symbols; `=\<` more symbols. The three pages hold every printable ASCII
  character, so any Wi-Fi password can be typed. Rows are grids of 20 half-key columns (a key is 2, shift and delete
  3, space 10, Done 3), so the rows line up as on a phone.
- Shift once: the next letter is a capital. A second tap within 400 ms locks capitals (the caps-lock icon). A
  latched shift is inverted (`text.primary` fill), never shown by color alone.
- A key types at the caret or replaces the selection and fires the Input's `input` event; the Input's maxlength is
  kept. Delete removes the selection or the character before the caret. Done submits the Input (as Enter); its
  words can name the action ("Join").
- Numeric: 1–9, 0, delete, and the locale's decimal separator when `decimal` is set (a comma in Vietnamese). Keys
  are `control.height.md` with `type.headline` digits.
- Every key is at least `hit-area.min`; the keyboard is never narrower than 10 (text) or 3 (numeric) keys of that
  size.

**Screens.** On the 4.3" panel the text keyboard takes 285 of 480 px (60 %): a text-entry screen is **one field and
the keyboard**. The screen title becomes the field's label ("Password for "Office-5G"") and Back sits beside the
field; the specimen frame measures it as exactly full on 4.3".

**New tokens.** Component `keyboard.*`: tray `bg.canvas` with a `border.default` top rule, padding `space.xs`, gap
`space.2xs`; keys `control.height.sm` (= `hit-area.min` on both panels), `bg.surface-1` with a `border.default` rim
(a key must stand out from the tray in both themes), `radius.sm`, letters `type.title`; action keys `bg.surface-3`,
words `type.label` medium; Done `accent.default` / `on.accent`; latched `text.primary` / `bg.surface-1`; numeric keys
`control.height.md`, digits `type.headline`. 7 new audit pairs (246/246).

**A11y.** Keys are buttons named by their character, or by a localized label (Shift, Caps lock, Delete, Space,
Numbers and symbols, More symbols, Letters, Decimal separator); shift has `aria-pressed`.

**Platform notes.** LVGL (when the firmware needs it): `lv_keyboard` with a custom map per page
(`lv_keyboard_set_map`, `LV_BUTTONMATRIX_CTRL_WIDTH_x` for the wide keys), `LV_KEYBOARD_MODE_NUMBER` for the keypad,
`lv_keyboard_set_textarea` to the Input's `lv_textarea`; the key look from `keyboard.*` on `LV_PART_ITEMS`.

**Open for review.**
1. **Vietnamese letters.** The keyboard types ASCII only: a device or room name in Vietnamese cannot be typed yet.
   Telex (aa → â, dd → đ, s f r x j for the tones) is the usual choice on Vietnamese keyboards and needs no new keys;
   it also has to be written in C for the firmware. Nam's decision: Telex, VNI, or later.
2. An error under the field does not fit on 4.3" with the keyboard open (24 px short). Proposal: the error replaces
   the label line while the keyboard is open.
3. Hold-to-repeat on Delete; a key preview above the finger (a redraw outside the key on the MCU) is left out.
4. Shift double-tap window 400 ms (provisional).

**Code.** `tokens/component/keyboard.json`, `design/specimen/components/keyboard.css`, `keyboard.spec.json`,
factory `NN.keyboard`, specimen `design/specimen/keyboard.html`.
