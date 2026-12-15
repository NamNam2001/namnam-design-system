# RFC 012: Stepper

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Settings and forms hold small numbers that change in steps: the screen-off delay, the time night mode
starts, a schedule's start time, a number of retries. A Slider is too coarse for "exactly 5 minutes" on a panel and
needs the width of a whole row.

**Why not use an existing one.** The Setpoint is the same shape, but it is a device target: it debounces the taps,
sends one command, waits for the device (pending, error, revert), and shows the reported reading and the normal range
under the value. A local setting has none of that, and the Setpoint's label and context lines make it too tall for a
list row. Making the Setpoint do both would mean a modifier that removes half of its behavior. Two widgets, one for
each job, as with Checkbox / Toggle (RFC 011).

**Where it is used (≥ 2 places).** Settings (screen-off delay, night mode start, alarm sound repeat), schedules
(start and end time), forms (a count).

**Anatomy (BEM).** `nn-stepper` (`role="group"`, named by the caller): a secondary md icon Button (`remove`),
`__value` (`__number` + `__unit`), a secondary md icon Button (`add`).

**Modifiers.** None.

**States.** `aria-disabled="true"` on the group (both buttons disabled, the value greyed). The button at a limit is
`:disabled`. The buttons keep their own pressed / focused states.

**Behavior.**
- A tap changes the value at once and reports it on every tap; the form's Save or the setting itself applies it.
- The number keeps one width for every value in range (the longer of the formatted min and max, in `ch` of tabular
  numerals), so the buttons never move while tapping.
- `format(value)` shows the value as a time or words; numbers default to `NN.num` (the locale's decimal separator).

**New tokens.** Component `stepper.*`: gap `control.gap`, value `type.title` semibold in `text.primary`, unit
`type.body` in `text.secondary`, disabled value `text.secondary`. Buttons are the Button's own tokens. 3 new audit
pairs.

**A11y.** `role="group"` with the caller's name; the buttons say "Decrease / Increase {label}" (catalog keys shared
with the Setpoint); the value is `aria-live="polite"`.

**Platform notes.** LVGL (when the firmware needs it): two `nn_button` around an `lv_label`, like `nn_setpoint`
without its context line; `LV_EVENT_VALUE_CHANGED` on every tap.

**Open for review.**
1. Hold to repeat (a long press keeps stepping) is not in: on the panel a value range that needs it (0–1440 minutes)
   is better as a time picker or the keypad (RFC 013).
2. Button size md (as tall as a list row allows) rather than the Setpoint's lg.

**Code.** `tokens/component/stepper.json`, `design/specimen/components/stepper.css`, `stepper.spec.json`, factory
`NN.stepper`, specimen `design/specimen/stepper.html`.
