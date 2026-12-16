# RFC 016: Sparkline

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Operators looking at a KPI tile (`StatTile`) or sensor list row often need to see "how has this reading moved lately?" — rising steadily, oscillating, flat, or recently dropped — without opening a full time-series screen.

**Why not use an existing one.** No chart or trend widget exists yet. A full trend chart with axes, crosshair, and time-range selector is a separate screen-level widget to come later; `Sparkline` is a minimal, non-interactive single-series figure that fits inside `StatTile`'s `__trend` slot or a `ListItem` trailing slot.

**Where it is used (≥ 2 places).** `StatTile.__trend` slot on Home / Area summaries, `ListItem` trailing slot in sensor / diagnostics lists.

**Anatomy (BEM).** `nn-sparkline` (`<span role="img">`):
- `__svg`: `<svg aria-hidden="true">` sized 1:1 to measured CSS pixels (`ResizeObserver` + `viewBox="0 0 W H"`) so stroke width never distorts across container widths.
- `__band`: optional `<rect>` for normal operating range (`low` to `high`) behind the line in a flat neutral fill (`bg.surface-3`).
- `__line`: `<path>` in neutral 2 px ink (`text.secondary`), round linecaps and joins; `null`/non-finite samples split into separate subpaths without interpolating across gaps.
- `__dot`: `<ellipse>` (pixel-aspect corrected via `display.pixel-aspect`) marking the current (last valid) sample, with a 2 px surface-colored ring (`bg.surface-1`, `paint-order: stroke fill`) so it stays legible where it crosses the line.

**Modifiers.** None.

**States.** `data-status` = `warning` | `critical` | `stale` | `offline` (absent when normal).
- `warning` / `critical`: colors **only** `__dot` (`status.warning` / `status.critical`); `__line` and `__band` remain neutral (ISA-101). Paired with status words in the parent tile or row.
- `stale` / `offline`: dims the entire SVG (`opacity.state.disabled`) and uses the neutral line color for the dot.

**Behavior.**
- **Neutral by default:** Never colored green/red by trend direction; no colored trend arrows.
- **Y domain:** Auto-scales from valid points plus optional `low`/`high` band with vertical padding `max(10% of data+band span, 30% of band span)` (provisional) so the normal-range band sits as a legible strip with space for excursions, or uses fixed `min`/`max`. A flat series renders as a centered horizontal line without dividing by zero.
- **No axes, gridlines, numbers, legend, hover, or tooltips:** Bare graphic; on the panel the enclosing tile or row is the tap target.
- **Containment:** Plotted coordinates reserve `ceil(dotRadius + ringWidth)` padding on all four edges so the end dot and its ring stay strictly inside `.nn-sparkline`.

**New tokens.** Component `sparkline.*` (aliases only — no new semantic, mode, or base tokens): `height` (`icon.size.lg`: 24 px web, 32 px 7", 36 px 4.3"), `line-color` (`text.secondary`), `line-width` (`stroke.icon`), `band-bg` (`bg.surface-3`), `dot-size` (`space.xs`), `dot-color` (`text.primary`), `dot-ring` (`bg.surface-1`), `dot-ring-width` (`stroke.icon`), `dimmed-opacity` (`opacity.state.disabled`), and `status.{warning,critical}` (`status.{warning,critical}`). 8 new contrast audit pairs in `build.mjs`.

**A11y.** `role="img"` on `.nn-sparkline` with a localized `aria-label` built via `NN.num` (`"Trend: low {low}, high {high}, now {now}"` / `"Xu hướng: thấp {low}, cao {high}, hiện tại {now}"`, or `"Trend: no data"` when empty); the inner `<svg>` is `aria-hidden="true"`.

**Platform notes.** LVGL (when the firmware needs it): maps to `lv_chart` (`LV_CHART_TYPE_LINE`, point count equal to sample count, division lines hidden); the normal-range band is a background rectangle or second series, and the end dot sits on the last valid point.

**Open for review (provisional choices).**
1. **Sparkline height (provisional):** Aliased to `icon.size.lg` (24 px web, 32 px 7", 36 px 4.3") to scale across platforms without adding a new mode token.
2. **Normal-range band fill (provisional):** Uses `bg.surface-3` on `bg.surface-1` cards (and neutral `text.secondary` line passes >= 3:1 over both in dark and light).
3. **End dot size & ring (provisional):** `space.xs` (8 px) diameter + `stroke.icon` (2 px) ring in `bg.surface-1`, pixel-aspect corrected (`rx = ry / display.pixel-aspect`).
4. **Auto Y-domain band padding (provisional):** Padding is `max(10% of total span, 30% of band span)` when neither `min` nor `max` is fixed, so a series that stays inside `low..high` shows the band as a strip in the middle rather than filling the entire height.

**Code.** `tokens/component/sparkline.json`, `design/specimen/components/sparkline.css`, `sparkline.spec.json`, factory `NN.sparkline`, specimen `design/specimen/sparkline.html`.
