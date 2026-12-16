# RFC 018: Sheet

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Secondary tasks such as choosing a mode from a list, editing a schedule (repeat days + start/end times), viewing device details, filtering alarms, or opening Picker options need more vertical or structured space than a compact `Dialog`, without treating them like a critical alarm or irreversible confirmation.

**Why not use an existing one.** `Dialog` (RFC 001) is strictly for critical alarms that must be acknowledged (PLAYBOOK §9) or destructive/irreversible confirmations; its panel stays compact (`layout.dialog-width`) and centered with no scrolling chrome. `Sheet` is Dialog's non-critical sibling for richer, scrollable task flows. **Rule: never use Sheet for alarms — critical alarms always stay in Dialog.**

**Where it is used (≥ 2 places).** Settings → Schedule edit (day checkboxes + time steppers), alarm filter panel, device detail / mode selection, and **T5 Picker** option sheet.

**Anatomy (BEM).** `nn-sheet` (a native `<dialog>` on web):
- `__header`: fixed top row holding `__title` (`aria-labelledby` target; wraps cleanly even for long Vietnamese strings) and `__close` (ghost `sm` `close` `nn-button` with localized `aria-label`). Optional back button for nested steps is out of scope for now.
- `__body`: scrollable region (`flex: 1 1 auto; overflow-y: auto`) holding arbitrary controls (`Checkbox`, `Stepper`, `List`, `Picker`, text) while header and footer stay fixed.
- `__footer`: optional fixed bottom action row (1 px top divider) holding Cancel / Save or apply `nn-button`s (`hidden` when no actions).

**Modifiers.**
- `bottom` (default): full width, anchored to bottom edge, top corners rounded (`radius.lg`), exposed top border, capped at `layout.sheet-max-height` (`0.85`) so background context stays visible above it.
- `--end`: full height, anchored to the trailing edge (right in LTR), exposed left border, width `layout.sheet-width` (suits 7" landscape `1024×600` detail/edit flows).

**States.**
- `[open]`: shown (`display: flex; flex-direction: column`); slides in from bottom or end edge over `motion.duration.enter`.
- `[data-closing]`: sliding out over `motion.duration.exit` + scrim fade before calling native `<dialog>.close(reason)` so closing does not flash.
- Surface stays neutral `bg.surface-2` with no status colors (non-critical, flat embedded look).

**Behavior.**
- **API & native `<dialog>`:** `NN.sheet({ title, placement: 'bottom'|'end', content, actions, dismissible = true, onClose })` exposes `present(opener?)`, `dismiss(reason)`, `setTitle(text)`, and `setContent(content)`. Native `<dialog>` members (`open`, `close()`, `show()`, `showModal()`) are never shadowed; calling native `close()` directly still cleans up animation state, restores focus, and fires `onClose('close')` once.
- **Modal & focus:** `present(opener?)` calls `showModal()` (inert background, focus trap). Focus enters the first focusable control in `__body`/`__footer` (falling back to `__close`) and returns to the opener on close.
- **Dismissal:** Tapping `__close` calls `dismiss('close')`; tapping the backdrop scrim calls `dismiss('scrim')`; pressing Esc calls `dismiss('escape')`; tapping a footer action calls `dismiss('action')`. With `dismissible: false` (`closedby="none"`), scrim taps and Esc do nothing (for unsaved forms owned by Cancel / Save).
- **Motion:** Slide-in/out uses `motion.duration.enter` (`motion.easing.standard`) and `motion.duration.exit` (`motion.easing.exit`); `dismiss()` waits for `animationend` / `animationcancel` with a timeout derived from computed `animationDuration` / `--nn-motion-duration-exit` (no hard-coded ms); `prefers-reduced-motion: reduce` disables animation and closes immediately.

**New tokens.**
- Mode `layout.sheet-width`: `420px` (web), `480px` (7"), `420px` (4.3") — provisional.
- Mode `layout.sheet-max-height`: `0.85` across platforms (leaves ≥ 72 px above a bottom sheet on 4.3" `800×480` so context + status bar remain visible) — provisional.
- Component `sheet.*` aliasing semantic/mode/base tokens directly (never `dialog.*`). 3 contrast pairs in `tools/tokens-build/build.mjs` (`fg`, `close-fg` resting and pressed on `sheet.bg`).

**A11y.** Native `<dialog>` with `aria-labelledby` pointing to `__title`, localized `Close` / `Đóng` on `__close`, all interactive controls `>= hit-area.min`, and keyboard focus return to the opener.

**Platform notes.** LVGL (not ported yet; deferred until firmware needs it): maps to a full-screen `lv_obj` on `lv_layer_top()`, scrim using `LV_OPA` from `opacity.scrim`, and a child panel animated along `y` (`bottom`) or `x` (`end`) via `lv_anim`, with focus/group handling matching Dialog (RFC 001).

**Open for review (provisional choices).**
1. **End width `layout.sheet-width` (provisional):** `420px` web / `480px` 7" / `420px` 4.3".
2. **Bottom max-height share `layout.sheet-max-height` (provisional):** `0.85` (leaves ≥ 72 px of context visible above the bottom sheet on 4.3" `800×480`).
3. **Placement per embedded panel (provisional):** `7"` uses `--end` for Settings → Schedule edit (wide landscape `1024×600` keeps 544 px of settings context on the left); `4.3"` uses `bottom` (`800×480` full width fits side-by-side label + wide Time Stepper without cramping and scrolls the body cleanly).
4. **Drag-to-dismiss:** Out of scope for T4 (explicit close button / scrim / footer actions avoid conflict with scrollable body gestures on embedded touch). Open question for Nam if desired on web/touch later.

**Code.** `tokens/modes/*.json` (`layout.sheet-width`, `layout.sheet-max-height`), `tokens/component/sheet.json`, `design/specimen/components/sheet.css`, `sheet.spec.json`, `NN.sheet`, `design/specimen/sheet.html`.
