# RFC 015: StatTile

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Dashboards (Home summary, Area detail) need to show single measured, read-only readings — indoor temperature, relative humidity, power demand, CO2 concentration — cleanly and calmly, without implying a switchable device or occupying the vertical height of a DeviceCard's header + toggle row.

**Why not use an existing one.** `DeviceCard` represents a controllable or stateful device with a device icon, optional Toggle, and always-visible status row (`ok` dot + text). Putting four sensor readings in `DeviceCard` repeats four green "Normal" status rows, adds unused icon chrome, and pulls the eye away from abnormal states (ISA-101). `StatTile` drops the device icon, toggle, and normal-state status row so a healthy dashboard is quiet and abnormal/stale readings stand out immediately.

**Where it is used (≥ 2 places).** Home screen summary KPI row (energy, indoor climate), Area detail screen sensor summary (temperature, humidity, power, CO2).

**Anatomy (BEM).** `nn-stat-tile` (`<div>` when read-only, `<button>` when interactive):
- `__header`: holds `__label` and (on interactive tiles only) `__chevron` (`chevron_right`).
- `__label`: metric name; wraps cleanly for long localized copy.
- `__value`: single-line reading container with tabular numerals, holding `__number` (`NN.num(value, decimals)`, or `—` when missing) and optional `__unit` (smaller inline suffix, `line-height: 1` so it never grows the value's line box).
- `__trend`: optional Sparkline (`NN.sparkline`, RFC 016) between `__value` and `__secondary`. Hidden when omitted.
- `__secondary`: optional neutral context line (setpoint, last updated timestamp, or neutral delta). Hidden when empty.
- `__status`: `StatusDot` with `--wrap` modifier (`aria-live="polite"`), hidden when normal and shown only for `warning`, `critical`, `info`, `stale`, or `offline`. Wrapping ensures abnormal messages are never truncated with an ellipsis.

**Modifiers.**
- `--compact`: tighter padding (`space.sm`), tighter gap (`space.2xs`), and `type.headline` value size for dense grids.
- `--interactive`: whole tile is a `<button>` with `chevron_right` in the header, `hit-area.min` floor, state-layer hover/pressed, focus ring, and disabled opacity. Enabled automatically when `onPress` is passed.
- `--aligned` (`aligned: true`): opts the tile into CSS subgrid (`grid-row: span 5; grid-template-rows: subgrid`) so values align horizontally across a dashboard row when labels wrap or some tiles omit a trend; the parent sets `display: grid` with columns and `row-gap: 0` (stack multiple rows via a flex/grid column wrapper).

**States.** `data-status` = `warning` | `critical` | `info` | `stale` | `offline` (absent when normal). Interactive states: `:hover` (web only), `:active` (pressed), `:focus-visible`, `:disabled`, plus `[data-state='hover'|'pressed'|'focused']` for specimen forcing.

**Behavior.**
- **ISA-101 Calm Control:** The tile background, border, and normal value never change color. Abnormal states change only the status row (`StatusDot` dot + color + text), never color alone.
- **No colored trend arrows:** Any delta shown in `__secondary` is plain neutral text (no green/red arrows).
- **Stale / offline readings:** Provisional choice — when a last reading is still known, `StatTile` keeps the value visible and dimmed (`meta-fg`, `text.secondary`) alongside the `StatusDot` row ("Stale · 15 min ago" / "Offline · 12 min ago"); when no reading exists (`value: null`), it renders an em dash `—` without a unit.
- **No chart / sparkline:** Deferred to T2 so the tile stays simple and composable.
- **Localization:** Numeric formatting uses `NN.num(value, decimals)`. Long Vietnamese labels and secondary lines wrap (`overflow-wrap: anywhere`) without breaking layout or overflowing the tile.
- **Row alignment:** `--aligned` (`aligned: true`) uses CSS subgrid (`grid-row: span 5; grid-template-rows: subgrid`) inside the widget so values stay horizontally aligned even when one tile's label wraps onto two lines or another tile omits a trend.

**New tokens.** Component `stat-tile.*` (aliases only — no new semantic, mode, or base tokens): `bg` (`bg.surface-1`), `border` (`border.subtle`), `radius` (`radius.lg`), `padding` (`space.md`), `gap` (`space.xs`), `hit-area` (`hit-area.min`), `label-{fg,size,line,weight}` (`text.secondary`, `type.label`, `font.weight.medium`), `chevron-size` (`icon.size.md`), `value-{fg,size,line,weight}` (`text.primary`, `type.display`, `font.weight.semibold`), `unit-{size,gap}` (`type.body.size`, `space.2xs`), `meta-{fg,size,line}` (`text.secondary`, `type.caption`), `state-layer` (`text.primary`), `disabled-opacity` (`opacity.state.disabled`), and `compact.{padding,gap,value-size,value-line}`. 7 new contrast audit pairs in `build.mjs`.

**A11y.** Read-only tiles use a plain `<div>` container; interactive tiles use a native `<button>` (`type="button"`) so label, reading, secondary text, and status are announced together. Status updates use `aria-live="polite"`.

**Platform notes.** LVGL (when the firmware needs it): `nn_stat_tile_create` as a flex-column `lv_obj` (or `lv_button` when interactive) with `lv_label` children and `nn_status_dot` toggled visible only for non-ok states.

**Open for review (provisional choices).**
1. **Stale / offline value display (provisional):** Keeps the last known reading dimmed (`text.secondary`) + status row, and shows `—` only when `value` is null/missing. Alternative: always replace stale/offline values with `—` regardless of cached reading.
2. **Default value scale (provisional):** Uses `type.display` (30 / 38 / 42 px) by default and `type.headline` (24 / 30 / 34 px) in `--compact`, one step above `DeviceCard` (`headline` / `title`) since the tile has no icon or toggle.
3. **Label scale (provisional):** Uses `type.label` medium in `text.secondary` rather than `type.body` primary so the numeric reading clearly dominates the visual hierarchy.
4. **Stale catalog key (provisional):** Added `status.stale` ("Stale" / "Dữ liệu cũ") to `MESSAGES` in `widgets.js`; `stale` maps its dot color to `status-dot`'s `offline` neutral token (`text.secondary`).

**Code.** `tokens/component/stat-tile.json`, `design/specimen/components/stat-tile.css`, `stat-tile.spec.json`, factory `NN.statTile`, specimen `design/specimen/stat-tile.html`.
