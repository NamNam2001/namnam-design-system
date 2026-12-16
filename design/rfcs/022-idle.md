# RFC 022 · Idle clock and night mode

Status: Gate 2 pending · Type F pattern and Type E widget · 2026-12-15

A wall panel returns to a readable clock when left untouched. It uses less backlight at night and gives AlarmCenter priority over the idle face. The first tap wakes the panel without activating a control.

```text
active ── inactivity >= idleAfter ──► clock (outside night) / night (inside night)
clock  ◄── schedule ends ────────── night
clock  ── schedule starts ─────────► night
night  ── offAtNight and offAfter ──► off
off    ── schedule ends ───────────► clock
off    ── offAtNight disabled ─────► night (if still inside the schedule)

clock / night / off ── touch, hardware wake, or alarm block ──► active
active + alarm block ── any elapsed time ──► active
alarm block clears ──► active with a fresh inactivity interval
settings change ──► re-evaluate face from the current time and last activity
```

| Event | Data | Source |
|---|---|---|
| `tick` | `now`, local wall time as epoch milliseconds | Panel clock |
| `touch` / `wake` | No fields. Advance the clock before dispatching if needed. | Touch input or hardware wake button |
| `alarms` | `summary: { count, highest, blocking }`. Count only active alarms. Highest is `critical`, `warning`, or `null`. | AlarmCenter |
| `settings` | `change`: partial settings, including a partial `night` object | Settings → Display, proposed data shape |

The settings shape is `{ idleAfter, night: { enabled, start, end }, offAtNight }`. Durations are seconds. Night schedule boundaries are local minutes since midnight. The start is inclusive, the end exclusive. A start later than the end crosses midnight. Equal boundaries form an empty window. The night-off interval starts at the later of the inactivity threshold and the current night window's start. A tick that crosses either boundary evaluates the current window directly. A backward clock adjustment restarts the inactivity interval.

An active unacknowledged alarm blocks idle. A latched critical alarm also blocks idle until acknowledged, even after its condition clears, so the pending AlarmCenter dialog stays accessible. After acknowledgment, an active condition still contributes to the count and highest level. The count and level remain visible on either clock face. An off screen is black and wakes immediately when a blocking alarm arrives.

| Face | Backlight | Theme |
|---|---|---|
| `none` (active) | `full` | `null` (user setting) |
| `clock` | `dim` | `null` |
| `night` | `night` | `dark` |
| `off` | `off` | `dark` |

The renderer formats time and date for the locale and composes `NN.idleFace({ time, date, status, night, onWake })` with StatusDot for alarm count and severity. IdleFace describes the whole display presentation: a clock, a status slot, and a wake cover that still works when the clock is blank. The widget renders those props, uses tabular figures, and reports completed activation from its own button. The renderer makes the covered active content inert and hides it until the panel wakes.

The specimen renders the unlit frame in black and uses a capped dimming overlay for readability. Firmware maps `display.backlight.*` to PWM, including zero duty for off, and applies the theme output to the display.

Explicit combinations in generated `tokens.css` now match `[data-theme][data-platform]` on any element. Removing `:root` from those selectors lowers their specificity from `0,3,0` to `0,2,0`. Fallback selectors remain root-scoped. The specimen's frame-size rules also accept nested `[data-platform]` scopes (specificity `0,2,0` to `0,1,0` for the 4.3" override). A dark night frame can use its own native panel dimensions while the rest of the page keeps its selected theme.

**Open for Nam at Gate 2**

1. Confirm the provisional inactivity timeout of 60 seconds and the 22:00–06:30 night window, enabled in the specimen.
2. Confirm whether night-off should be enabled by default and whether the provisional `offAfter` option of 10 minutes is appropriate.
3. Check clock readability and the provisional 100%, 40%, and 10% backlight levels on both panels. Confirm which hardware input wakes a powered-down display.
