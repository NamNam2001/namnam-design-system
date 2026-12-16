# RFC 001: Dialog

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** PLAYBOOK §9 puts a critical alarm in a screen-blocking dialog that must be acknowledged. Destructive or
irreversible actions (turn every device off, restart, factory reset, install an update) need an explicit
confirmation. Nothing in the system blocks the screen yet.

**Why not use an existing one.** A Banner (warnings) and a Toast (info) inform without blocking; a card or a list row
cannot stop input to the rest of the screen.

**Where it is used (≥ 2 places).** Critical alarms (the alarm pattern, §9); confirmations in settings (restart,
reset) and updates (install now); later any short blocking choice.

**Anatomy (BEM).** `nn-dialog` (the panel; a `<dialog>` element on the web), `__header`, `__icon` (optional status
icon), `__title`, `__body`, `__meta` (optional: time and source of an alarm), `__actions` (1–2 `nn-button`s). The
scrim is the modal dialog's `::backdrop` on the web and a full-screen object on `lv_layer_top()` in LVGL.

**Modifiers.** None.   **States.** `data-status` = info | warning | critical: the icon's color, nothing else (the
surface stays neutral, ISA-101); `[open]`. The actions bring their own button states.

**Behavior.**
- Modal: everything behind is inert until the user picks an action (web `showModal()`; LVGL: the scrim takes the
  taps). One dialog at a time: the pattern that raises them queues the next one (§9: never stack dialogs).
- No light dismiss: tapping the scrim does nothing (an explicit choice on a touch panel, never an accidental one).
  Esc on the web is the dismissive action when there is one (Cancel); an alarm has none, so Esc does nothing: it
  gets `closedby="none"`, because a `cancel` handler cannot hold it (the browser lets a second Esc through).
- Focus moves to the least destructive action (Cancel) for a confirmation and to Acknowledge for an alarm: the first
  action, by the order rule below, so no `autofocus` attribute (it would take the page's focus wherever a dialog is
  shown in place). It returns to the opener when the dialog closes.
- Actions sit at the end, the dismissive one first and the confirming one last (`primary`, or `danger` for a
  destructive action); they wrap to the next line when a long label (Vietnamese) does not fit.
- Text wraps; the dialog is `layout.dialog-width` wide (about 50 characters of body text per line on each platform),
  never wider than the screen less `space.lg` on each side.
- Motion: scrim and panel fade in (`motion.duration.enter`); opacity only (§10).

**New tokens.** Semantic `bg.scrim`, `opacity.scrim` (per theme: a light screen needs less dimming to read as
covered); mode `layout.dialog-width` (web 480 px, 7" 560 px: the 7" body text is 20 px against 15 px); component
`dialog.*` from semantic, mode and base tokens.

**A11y.** `role="dialog"`, or `alertdialog` for warning and critical; `aria-labelledby` the title,
`aria-describedby` the body. Status is icon + color + text, never color alone. Actions are `control.height.md` tall.

**Platform notes.** Web: native `<dialog>` (focus handling, inert background, `::backdrop`). LVGL (after Gate 2): a
full-screen scrim on `lv_layer_top()` with the panel centered; the fade animates `opa`, not `opa_layered` (no
full-screen layer buffer on the MCU); the board run measures the frame rate of the fade (§10: alarm flow).

**Breaking change.** No.

**References.** ISA-101 (alarm needs acknowledgment, no color-only signals); Material 3 dialogs (scrim, action
order); Apple HIG alerts (least destructive default, destructive style); Siemens iX modal (explicit close only for
critical content).
