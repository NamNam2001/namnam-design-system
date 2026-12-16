# RFC 003: Alarms (AlarmCenter)

Status: draft (Gate 2: specimen review)      Type: F (pattern, as the module `alarm-center`)

**Problem.** PLAYBOOK §9 sets three levels: info is a toast for 3 s, warning a banner until it is resolved, critical
a screen-blocking dialog until it is acknowledged. Every alarm has an icon, a color, words and a time, and goes into
the event history; several at once are sorted by level, then time; dialogs never stack. The widgets exist (Dialog,
RFC 001; Banner and Toast, RFC 002), but nothing decides which alarm shows where, in which order, or what happens
when an alarm clears before anyone acknowledged it.

**Why not use an existing one.** A widget renders one message and knows nothing of the others. Picking, queueing
and recording alarms is module logic (§3.2: modules own data and statecharts; widgets stay dumb).

**Where it is used (≥ 2 places).** Every screen, through the AppShell (a later pattern), which owns the banner slot
and the layer the dialog and toasts appear on; the alarm list screen (the history), later.

## Statechart

Per alarm, keyed by the condition's id (raising the same condition twice is one alarm):

```
critical: latching (ISA-18.2), it needs the acknowledgment even when it clears first

  (none) ──raise──► active, unacked ──acknowledge──► active, acked ──clear──► (none)
                      │        ▲
                clear │        │ raise
                      ▼        │
                    cleared, unacked ──acknowledge──► (none)

warning: gone when resolved, no acknowledgment (§9)

  (none) ──raise──► active ──clear──► (none)

info: an event, not a state ──► a toast (unless a dialog is up) and a history line
```

- A raise of an alarm that is already in the list updates its title and body (the value changed); it adds no
  history line unless it brings a cleared alarm back.
- A clear of an alarm that is not active, and an acknowledgment of one that needs none, change nothing.
- Every transition writes a history line: raised, acknowledged, back to normal; and every info event.
- No timeouts: the module never acknowledges or clears an alarm by itself.

## Presentation

Derived from the alarm list every time, never stored: the same list always shows the same screen, which makes it
easy to test and to port to C.

| Output | Rule |
|---|---|
| Dialog | One at a time (§9): the **oldest** critical alarm without its acknowledgment, active or cleared (first out: the first alarm is often the cause). Meta: time, source, and "1 of n" while others wait. A cleared one says "Back to normal at 14:35" and still waits for its acknowledgment. Its only action is Acknowledge. |
| Banner | The most severe alarm that is active and not waiting for the dialog (an acknowledged critical before any warning), the **newest** first within a level. Meta: its time, or "Acknowledged 14:33". Its action opens the alarm list: "View" for one alarm, "n alarms" for more. |
| Toast | Each info event, unless a dialog is up (the toast would sit above the alarm; the event is in the history anyway). A new one replaces the one on screen (RFC 002). |
| Buzzer | On while a critical alarm waits for its acknowledgment (§9), if the board has one. Warnings and info are silent. |
| History | Every transition and info event, newest first; the panel keeps the last 50. Neutral icons and the level in words: the history is a record, not a live state (ISA-101: color only for what is abnormal now). |

## Data

The source of truth for a condition is the controller that watches it: the panel never decides that a condition
cleared. Until the data contract exists (§16.14), the module takes these events:

| Event | Fields | From |
|---|---|---|
| `raise` | `id` (the condition, e.g. `server-room.temperature-high`), `level` (critical / warning), `title` (short: "High temperature"), `body` (the sentence with values), `source` ("Server room"), `at` | controller |
| `clear` | `id`, `at` | controller |
| `info` | `title`, `icon` (optional), `at` | controller, schedules, the panel itself |
| `acknowledge` | `id`, `at` | the operator, on this panel's dialog |

Text arrives in the panel's language (the module renders product text, it does not translate it); its own words
(levels, "View", "1 of n", "Back to normal at") come from the catalog. Times are the panel's clock, 24 h `HH:MM`.

## Widgets used

Dialog (critical, Acknowledge only), Banner (warning, acknowledged critical), Toast (info), List and ListItem (the
history). No new widget, no new token.

**Platform notes.** Web: the app shows the dialog with `showModal()`; the specimen shows it in place inside its
screen, so the simulation buttons stay usable while an alarm waits, and puts toasts in that screen too. LVGL (after
Gate 2): `ui-embedded/modules/alarm-center/` with this statechart in its `alarm-center.spec.md`; the list is a fixed
array (alarms and a 50-line history ring), the presentation a function of it; the dialog and toasts on
`lv_layer_top()`. The P4 port and simulator cases are recorded in the [LVGL module spec](../../ui-embedded/modules/alarm-center/alarm-center.spec.md).

**Breaking change.** Small: the Toast widget's `show(duration)` becomes `show({ duration, host })`. With a host the
toast goes into that element (a screen that is not the whole page); without one it behaves as before. The only caller
(`banner.html`) passed no argument.

**Code and test.** `design/specimen/modules/alarm-center.js`: a pure part (`initial`, `reduce(state, event)`,
`view(state)`, no DOM) and the renderer `NN.alarmCenter({ bannerSlot, overlay, toastHost, history, onOpenList,
onChange, now })`. `tools/patterns/alarm-center.test.mjs` (`npm run test:patterns`, part of `npm run verify`)
drives every branch in the specimen: lifecycle, latching, queue, warnings under an acknowledged critical alarm, a
repeated raise, info with and without a dialog, the toast's dwell time, a theme and a language switch.

**Open for review (Nam's decisions).**
1. Where alarms are evaluated (controller, gateway, or the panel itself) and whether an acknowledgment on one panel
   acknowledges for every panel: the data contract.
2. Whether the board has a buzzer, and its pattern for a critical alarm.
3. §9 asks no acknowledgment for warnings; some sites want one.
4. The history: 50 lines in RAM is assumed; keeping it across a restart (flash) is not designed.

**References.** ISA-18.2 (alarm states, latching alarms, first out); ISA-101 (alarm summary sorted by priority then
time; color only for abnormal states); PLAYBOOK §6.2 (source of truth), §9 (levels), §10 (motion).
