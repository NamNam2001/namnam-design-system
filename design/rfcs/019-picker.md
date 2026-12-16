# RFC 019: Picker

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Forms and device settings often present a single choice among more than ~4 options or options with descriptive labels (HVAC operating modes with explanations, fan speed presets, room/zone assignment, UI language, time zones) that would crowd or truncate inside a `SegmentedControl` (RFC 009).

**Why not use an existing one.** `SegmentedControl` fits 2–5 short side-by-side choices and fails above ~4 options or multi-word labels. `Input` (RFC 013) handles free text entry, not constrained single selection from a known option set. `Picker` combines an `Input`-like closed field with the modal `Sheet` (RFC 018) and `ListItem` (RFC 000) option rows.

**Where it is used (≥ 2 places).** Device detail screens (operating mode, fan speed preset), device setup/settings (room/zone assignment, controller time zone, regional format).

**Anatomy (BEM).** `nn-picker`:
- `__label`: caption above the field (matches `Input`).
- `__field`: full-width interactive `<button type="button">` (`>= control.height.md`, `>= hit-area.min`) styled like `Input` (`bg.canvas`, `border.strong`, pressed state layer, focus ring).
- `__icon`: optional leading icon matching the selected option.
- `__value`: single-line selected option label (`text-overflow: ellipsis; white-space: nowrap`) or placeholder tone (`[data-placeholder]`) when unset.
- `__chevron`: trailing `expand_more` glyph.
- `__message` & `__message-icon`: helper line, pending spinner + `"Sending to device…"` (`[aria-busy="true"]`), critical error message + icon (`[data-status="error"]`), or `"Offline · cannot adjust"` when disabled.
- `__check`: trailing accent `check` glyph inside the active `NN.listItem` row when the option Sheet opens.

**Modifiers.** None. **States.** `:hover` (web only), `:active` (`[data-state='pressed']`), `:focus-visible` (`[data-state='focused']`), `:disabled` / `[aria-disabled='true']`, `[aria-busy='true']` (pending device command), `[data-status='error']`.

**Behavior.**
- **Closed field & truncation:** Displays a single line inside `--nn-picker-height` (`control.height.md`), truncating over-long option names with `text-overflow: ellipsis` rather than expanding the field vertically across multi-field forms. The complete untruncated `{label}: {value}` string always stays in `__field`'s `aria-label`.
- **Sheet opening & scrolling:** Tapping or pressing `Enter`/`Space` presents an `NN.sheet` via `present(field)` titled with the picker's label, following Sheet's placement rule per platform (`end` on `7"`, `bottom` on `web` and `4.3"` unless overridden via `placement`). Inside `.nn-sheet__body`, options render via `NN.list` + `NN.listItem` (`interactive: true`, `chevron: false`), each row `>= hit-area.min` tall; opening automatically scrolls the selected row into view (`scrollIntoView({ block: 'nearest' })`).
- **Selection & disabled options:** Tapping an enabled row immediately selects it (`onChange(value, root)` or updates directly) and calls `sheet.dismiss('action')` (returning focus to `__field`; no Apply button for single select). Disabled options render dimmed with an explanatory subtitle (`reason`, e.g. `"Not supported by this unit"`) and cannot be selected.
- **Dumb device choice:** Uses the shared `NN.bindChoice` desired/reported helper (`SegmentedControl` + `Picker`): tapping sends the desired option, sets `[aria-busy="true"]` + sending spinner under the field while keeping the old reported `picker.value`, then commits on `ack`, reverts + shows error/timeout message (`[data-status="error"]`) on failure, or disables with `"Offline · cannot adjust"` on `offline`.

**A11y.**
- Closed trigger is `<button aria-haspopup="dialog" aria-expanded="false|true" aria-label="{label}: {value}">`.
- Option rows use **`role="radiogroup"`** on `.nn-list__items` with **`role="radio"`** + `aria-checked="true|false"` + roving `tabIndex` (over `role="listbox"`/`option`) because Picker is single-select (`1 of N`) and matches `SegmentedControl` and touch screen-reader announcements consistently while reusing native `<button>` semantics from `ListItem` (full `ArrowUp`/`ArrowDown`/`ArrowLeft`/`ArrowRight`/`Home`/`End` and `Enter`/`Space` keyboard support).

**New tokens.** Component `picker.*` in `tokens/component/picker.json` aliasing existing semantic, mode, and base tokens cleanly (never `input.*` or `sheet.*`). 12 contrast pairs added to `tools/tokens-build/build.mjs`.

**Platform notes (LVGL recommendation).** Deferred until firmware needs it (`nn_picker_create`). Rather than `lv_dropdown` (small popup overlay with tight rows and no per-option disabled reasons), **recommend an Input-styled trigger button that opens an `lv_layer_top()` Sheet (`nn_sheet`) containing an `lv_list` of interactive option rows (`nn_list_item`)**, preserving `hit-area.min` touch targets, disabled option explanations, and responsive 7" `--end` vs 4.3" `bottom` behavior.

**Open for review (provisional choices).**
1. **Long value truncation in closed field (provisional):** Single-line ellipsis truncation keeps multi-picker grids uniform; full text remains in `aria-label`. Open question for Nam: keep ellipsis truncation vs allow multi-line wrapping inside the closed field.
2. **Search / filter for long lists (> ~15 items):** Out of scope for T5; open question for Nam when device/timezone lists exceed ~15 items.
3. **Sheet placement inheritance (provisional):** `end` on `7"`, `bottom` on `4.3"` and `web` (inheriting RFC 018 Sheet defaults).

**Code.** `tokens/component/picker.json`, `tools/tokens-build/build.mjs`, `design/specimen/components/picker.css`, `picker.spec.json`, `NN.picker` + extended `NN.bindChoice` in `widgets.js`, `design/specimen/picker.html`.
