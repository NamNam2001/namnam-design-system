# RFC 008: EmptyState (empty, error, loading)

Status: draft (Gate 2: specimen review)      Type: E (new widget; composes Button and Spinner)

**Problem.** A screen or a panel sometimes has nothing to show: no devices in an area yet, no alarms, no history; the
data could not be loaded; or it is still loading and its shape is unknown. The Home and Alarms screen specs list
Empty/ErrorState as missing. Without it each screen invents its own message, or leaves a blank area that looks
broken.

**Why not use an existing one.** A Banner is for a condition that sits above working content; here the content
itself is missing. A Toast disappears. Skeletons (RFC 006) stand for content whose shape is known.

**Where it is used (≥ 2 places).** Alarms screen with no active alarms and no history; an area on Home with no
devices; a device list that failed to load (connection lost, the controller did not answer); a Wi-Fi scan in
progress.

**Anatomy (BEM).** `nn-empty-state`: `__icon` (a large icon, or a Spinner when loading), `__title` (one short
sentence), `__body` (optional: what to do, or why), `__action` (optional: one Button, secondary, md).

**Kinds** (the factory's `kind`: empty | error | loading, default empty). Error and loading are states, so they are
`data-status="error"` and `aria-busy="true"` on the block, not modifier classes (§3.3). No modifiers.
- empty: neutral icon (`text.secondary`). "No alarms" is good news, so it stays calm.
- error: the icon in the critical color (`status.critical`), the words say what failed and what to do; the usual
  action is "Try again". The surface does not change (ISA-101).
- loading: a Spinner (lg) in place of the icon; no action.

**States.** `data-status="error"`, `aria-busy="true"` (loading); the action brings the Button's.

**Behavior.**
- Centered in the area it replaces, at most `empty-state.max-width` wide; the words wrap and are centered.
- It replaces the content of that area only. The status bar, the screen title and the navigation stay.
- The error kind never retries by itself in a loop: the caller decides (the ConnectionState pattern retries the
  connection; the screen offers "Try again").

**New tokens.** Component `empty-state.*`: gap `space.md`, padding `space.xl`, max width `layout.dialog-width`,
icon `icon.size.xl` in `text.secondary` (error: `status.critical`), title `type.title`, body `type.body` in
`text.secondary`. No new semantic, mode or base tokens.

**A11y.** The block is `role="status"` for loading and empty (polite), `role="alert"` for error. The icon is
decorative; the title says it.

**Platform notes.** LVGL (when the firmware needs it): a flex column centered in its parent; the icon an `lv_label`
in the icon font, or `lv_spinner`; the action an `nn_button`.

**Open for review.**
1. The empty kind is neutral even for "No alarms" (no green check): good news stays calm, as normal state does.
2. One action at most.

**Code.** `tokens/component/empty-state.json`, `design/specimen/components/empty-state.css`,
`empty-state.spec.json`, factory `NN.emptyState`, specimen `design/specimen/empty-state.html`.
