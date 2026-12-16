# RFC 020: Calendar

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Several planned flows need a date, and nothing in the system picks one: a schedule's exception day or holiday, away mode from–to (a range), and filtering the alarm history by day. Typing a date on the Keypad is slow and error-prone on a touch panel.

**Why not use an existing one.** `Picker` (RFC 019) chooses from a short known list, not from 28–31 days laid out by week. `Stepper` (RFC 012) changes one number; a date needs day, month and year together and a view of the week. A month grid is the one widget that shows weekdays, today and the days that already have a schedule at a glance.

**Where it is used (≥ 2 places).** Settings → Away mode (range), Schedules → exception days (single), Alarms → history filter by day (single, later). Inline on a screen, or inside a Sheet opened from a field.

**Anatomy (BEM).** `nn-calendar`:
- `__header`: `__title` (month + year from `Intl.DateTimeFormat`, first letter capitalized, `aria-live`) and `__nav` (two ghost icon `Button`s, `chevron_left` / `chevron_right`, disabled past `min` / `max`).
- `__aside`: optional slot (a summary, an action) under the title in the side layout.
- `__grid` (`role=grid`): a header `__row` of `__weekday` names, then six week `__row`s (`display: contents`).
- `__day`: `<button role=gridcell>`, the whole cell is the tap target, `calendar.cell` = `control.height.sm` (32 / 48 / 64 px; at least `hit-area.min`) both ways. Cells sit edge to edge.
- `__disc`: the round day number (`NN.num`), an inset (`space.2xs`) smaller than the cell: today's ring, the selected fill, the focus ring and the state layer all stay inside the cell.
- `__mark`: a neutral dot under the number (the day has a schedule or an event). Never a status color: it is information, not an abnormal state.

**Modifiers.** `--side`: title, nav and aside in a column beside the grid, for short landscape screens.
**States.** `[aria-selected='true']`, `[data-range='start|middle|end']`, `[aria-current='date']` (today), `[data-outside]` (a day of the previous / next month), `[aria-disabled='true']`, `:hover` (web), `:active`, `:focus-visible`; `data-state` forces hover / pressed / focused in specimens.

**Behavior.**
- **Values are ISO `YYYY-MM-DD` strings**, in and out. A calendar day is not an instant: a `Date` at local midnight shifts a day when the panel's time zone and the server's differ. Arithmetic runs on UTC midnights and formatting passes `timeZone: 'UTC'`; ISO strings compare in date order as plain strings.
- **Single:** a tap selects the day; `onChange(iso)`.
- **Range:** the first tap sets the start, the second the end; an earlier second tap becomes the start (normalized). A tap after a complete range starts a new one. `onChange({ start, end })` after every tap, `end: null` while the second tap is pending. Start and end are filled, a neutral band (`bg.surface-2`) joins them, also across the days of the next month shown in the grid.
- **Outside days** (previous / next month) are dimmed (`text.secondary`) and tappable: the day is selected and the grid moves to its month.
- **Bounds:** days before `min`, after `max` or in `disabledDates` are dimmed (`opacity.state.disabled`) and cannot be selected. They stay focusable (`aria-disabled`, as the WAI-ARIA APG date picker does), so arrow keys never jump over them; the nav buttons stop at the bounds.
- **Today:** a ring around the number plus `aria-current="date"`; never color alone.
- **Six week rows always**, like `lv_calendar`: the height never jumps when the month changes.
- **Week start:** the locale's first day from `Intl.Locale(...).getWeekInfo()` / `weekInfo` (VI Monday, EN Sunday); `firstDay` (1–7) overrides; Monday when the engine has no week info.
- **Names:** month and weekday names come from `Intl` in the UI locale, never from a table in code. Weekday headers use the `short` form (EN "Mon", VI "Thứ 2", "CN"); every glyph is in the font subset (`tools/fonts/glyphs.mjs`).
- **Keyboard (web):** WAI-ARIA APG date picker grid: arrows a day / a week, Home / End the week's start / end, PageUp / PageDown a month (Shift: a year), Enter / Space select; one day in the tab order (roving tabindex), clamped to `min` / `max`.

**A11y.** `role=grid` labelled by the month title; weekday `columnheader`s named with the long weekday; each day a `gridcell` button named with the full date (`dateStyle: 'full'`, plus "has a schedule" / "có lịch" when marked), `aria-selected` (every day of a range), `aria-current="date"` for today, `aria-disabled` outside the bounds.

**Size (measured).** Six rows of `control.height.sm` cells:
- 7" (48 px cells): header 48 + gap 8 + weekday 22 + 288 = 366 px; fits under the 48 px status bar with room for a heading.
- 4.3" (64 px cells): weekday 24 + 384 = 408 px for the grid alone. The screen below the 64 px status bar is 416 px, so the title cannot go above the grid: `--side` puts it beside the grid (448 px wide on an 800 px screen), and the screen's bottom padding is `space.xs`. Measured in the specimen: the grid ends at 472.8 px of 480; every cell 64 × 64.
- Web (32 px cells): 7 × 32 = 224 px minimum width.

**New tokens.** `calendar.*` in `tokens/component/calendar.json`, aliases of existing semantic, mode and base tokens only. 16 contrast pairs in `tools/tokens-build/build.mjs` (all pass, dark and light). The band was first `bg.surface-3`; the selected fill on it measured 2.89:1 in dark (< 3), so the band is `bg.surface-2` (3.28:1 dark, 4.60:1 light).

**Platform notes (LVGL).** Not ported yet (`nn_calendar_create`, when the firmware needs it). Plan: `lv_calendar` + `lv_calendar_header_arrow`; `lv_calendar_set_highlighted_dates` for marked days; the range band and start / end fills drawn in an `LV_EVENT_DRAW_TASK_ADDED` handler on the calendar's button matrix; `lv_calendar_set_day_names` from the same locale table as the web; the side layout is a flex row with the header object moved beside the matrix.

**Open for review (provisional choices).**
1. **4.3" layout:** `--side` with the screen's bottom padding reduced to `space.xs` (the only way six 64 px rows fit under the status bar). Alternatives: a full-screen calendar without the status bar, or only as many rows as the month needs (5 most months, 6 sometimes, so the height changes).
2. **Week start by language:** EN follows `Intl` (Sunday). A panel sold in Vietnam with the UI in English may want Monday: should the region, not the language, decide (`firstDay` from a region setting)?
3. **Range band color:** `bg.surface-2` (neutral; barely darker than a card in light). A light accent tint would read more clearly but adds a new color token.
4. **Mark:** one neutral dot (`space.2xs`) for "has a schedule"; no counts or kinds. Enough?
5. **Selecting a day of the next month** moves the grid to that month. Alternative: outside days are shown but not tappable.
