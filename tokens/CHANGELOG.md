# Token changelog

Versioning (PLAYBOOK §16.8): a value change is a patch, a new token is a minor version, a rename or removal is a
major version and lists every old → new name. The version is `version` in `package.json`.

## Unreleased

Added:
- Base `stroke.piece` (3 px) and `opacity.aim` (0.6), mode `layout.board-cell` (36 px web and 7", 27 px 4.3") and the
  `caro-board.*` component group with 8 audit pairs (RFC 034, F23a).
- Semantic `favorite.default` and `favorite.on-scrim` (the user's star), `bg.on-scrim` and `accent.on-scrim` (an active control over video), `motion.duration.video-banner` (2500 ms), mode
  `layout.drawer-width` and `layout.media-row`, the `chips.*` and `media-action.*` component groups, and new
  `channel-tile.*` aliases for the horizontal tile, its progress track and the drawer row (RFCs 031 to 033, T32).
- VideoCard and ChannelTile component aliases, `motion.duration.zoom` (275 ms),
  `motion.duration.video-spinner` (400 ms), `motion.duration.video-controls` (3000 ms),
  `motion.duration.video-label` (800 ms) and `opacity.video-scrim` (0.8 in both themes) for F21.
- `bubble.*` aliases for the two transcript roles (RFC 023).
- `display.backlight.{full,dim,night,off}` (provisional duty percentages 100 / 40 / 10 / 0),
  `type.idle-clock.*` by platform, and `idle-face.*` component aliases (RFC 022). Three audit pairs cover the
  day time, date, and night time against the widget canvas.
- `scan.plate` / `scan.module` (semantic, both themes `color.white` / `color.gray.950`), `control.qr-size` (mode: 176 px web,
  264 px 7", 256 px 4.3") and `qr-code.*` (RFC 021). 5 new audit pairs (modules on the plate, caption and meta text on
  surface and canvas); the expired, dimmed code is not audited on purpose (it must not be scanned).
- `calendar.*` (RFC 020): component tokens aliasing existing semantic, mode and base tokens; the day cell is
  `control.height.sm` (32 / 48 / 64 px). 16 new audit pairs (title, weekday and day text on surface and canvas, outside
  days, today ring, selected fill on surface and on the range band, number on the fill, range text, mark on surface /
  band / fill, pressed state, disabled day).
- `picker.*` (RFC 019): component tokens aliasing existing semantic, mode and base tokens. 12 new audit pairs
  (value, placeholder, pressed state, rim on surface/field, label on surface/canvas, error text/rim, option icon, disabled state, check icon on list bg).
- `layout.sheet-width` (mode: 420 px web, 480 px 7", 420 px 4.3"), `layout.sheet-max-height` (0.85), and `sheet.*` (RFC 018):
  component tokens aliasing existing semantic, mode and base tokens. 3 new audit pairs (`sheet.fg`, `sheet.close-fg` resting and pressed on `sheet.bg`).
- `control.arc-size` (mode: 220 px web, 300 px 7", 292 px 4.3") and `arc.*` (RFC 017): component tokens only,
  aliases of existing semantic, mode and base tokens. 12 new audit pairs (track border, fill on track, normal band,
  thumb border, reading marker on track and surface, status text, centre text, error, and disabled state).
- `sparkline.*` (RFC 016): component tokens only, aliases of existing semantic, mode and base tokens. 8 new audit
  pairs (line, end dot, and warning/critical dots on `bg.surface-1` and `sparkline.band-bg`).
- `stat-tile.*` (RFC 015): component tokens only, aliases of existing semantic, mode and base tokens. 7 new audit pairs
  (label, value and meta text on `stat-tile.bg`, each under the interactive pressed layer, and disabled value text).
- `list-item.status.{warning,critical,info,offline}`: the leading icon of a ListItem with a status (offline also
  greys the title). Audited on the list surface and under a pressed row.
- `progress.*`, `spinner.*`, `skeleton.*` (RFC 006): component tokens only, aliases of existing semantic, mode and
  base tokens. 9 new audit pairs (progress fill, error and words; spinner on a surface and on the canvas).
- `badge.*`, `status-dot.*` (RFC 007): component tokens only. 12 new audit pairs (badge words on each fill, the
  fills on a surface; status-dot words and dots on a surface and the canvas).
- `keyboard.*` (RFC 014): component tokens only. 7 new audit pairs (words on a key, an action key, a latched shift
  and Done; each pressed).
- `input.*` (RFC 013): component tokens only. 10 new audit pairs (text and placeholder in the field, the rim on a
  surface and on the field, label on a surface and the canvas, the error as words and as a rim, icons, pressed).
- `stepper.*` (RFC 012): component tokens only. 3 new audit pairs (the value and the unit on a surface, the unit on
  the canvas).
- `checkbox.*` (RFC 011): component tokens only. 7 new audit pairs (the empty rim and the checked fill on a surface
  and the canvas, the mark on the fill, the label, the rim under the pressed halo).
- `nav-rail.*` (RFC 010): component tokens only. 6 new audit pairs (labels, the current pill and its icon, pressed).
- `segmented.*` (RFC 009): component tokens only. 5 new audit pairs (words on the track and on the accent, the
  selected fill against the track, both pressed).
- `empty-state.*` (RFC 008): component tokens only. 6 new audit pairs (words and icons on the canvas and a surface).

## 0.3.0 (2026-12-15)

Added:
- Platform mode `embedded-4in3`: a 4.3" 800×480 parallel-RGB panel (about 214 × 226 ppi), the second embedded target
  (PLAYBOOK §13, §16.15). Same token names as `embedded-7in`. Touch targets keep their millimetres, so they grow in
  pixels on the denser glass: `hit-area.min` and `control.height.sm` 64 px (7.2 mm tall), md 72, lg 80. Type comes
  down a step (body 22 px, about 2.5 mm cap height, as for a panel held a little closer than the 7"). Dialog width 560,
  toast width 640. `display.pixel-aspect` 1.059, provisional until the panel's datasheet is checked. All proposed;
  confirm on the board. The build emits `nn_theme_{dark,light}_4in3.h` and `nn_tokens_{dark,light}_4in3.c`.

## 0.2.0 (2026-12-13)

Added:
- `display.pixel-aspect` (mode, number): physical pixel width / height. `web` 1; `embedded-7in` 1.052, provisional
  until the exact panel model is chosen (PLAYBOOK §18 Q9). Shapes that must look square or round take
  `width = height / display.pixel-aspect`, but never below `hit-area.min` (the touch minimum wins: icon-only sm on
  the 7" panel stays 48 px wide, not 46). Button uses it for icon-only and its minimum width, Toggle and Slider for
  their thumbs, Setpoint for its pending spinner, DeviceCard for its status dot and pending spinner.
- `setpoint.label-line` (alias of `type.body.line-height`): the Setpoint label's own line height. Before, the label
  took the line height of the page around it, so the widget's height depended on where it was placed.
- `list.header-line` (alias of `type.caption.line-height`): the List header's own line height, for the same reason.
  The header is 2 px shorter than before in the specimens, which inherited 1.5 x its size. The ListItem's trailing
  value now uses `list-item.title-line` (same size as the title) instead of the line height of its row element.
- `device-card.chevron-size` (alias of `icon.size.md`): the chevron of an interactive DeviceCard. Before, its size
  came from the icon font's stylesheet (24 px), or from the text around it where that stylesheet did not load.
- Dialog (RFC 001): semantic `bg.scrim` (gray 950) and `opacity.scrim` (dark 0.6, light 0.4), mode
  `layout.dialog-width` (web 480 px, embedded-7in 560 px: about 50 characters of body text per line on each), and
  the `dialog.*` component group. Scrim opacities and the width are provisional until the Gate 2 review.
- Banner and Toast (RFC 002): base `motion.duration.dwell` (3 s: how long an info toast stays, §9; not an
  animation), mode `layout.toast-width` (web 480 px, embedded-7in 640 px: a Vietnamese command error on one line),
  and the `banner.*` and `toast.*` component groups. Provisional until the Gate 2 review.
- StatusBar (RFC 004): the `status-bar.*` component group (height `control.height.sm`: 48 px on the panel, 32 px on
  the web; the canvas as its background; caption text, `icon.size.md` icons, `status.*` for the icon of an item
  with a status). Provisional until the Gate 2 review.

Outputs (no token changes):
- `build/embedded/nn_tokens.h` and `nn_tokens_<theme>_<panel>.c`: every token as a run-time table, so LVGL can
  switch themes without a rebuild.
- The contrast audit also checks each pair as the RGB565 panel shows it (`build/audit.md`, column "Panel").

## 0.1.0 (2026-11-15)

First token set: primitive palette, base (space, radius, stroke, font, opacity, motion), semantic dark and light,
platform modes `web` and `embedded-7in`, and component tokens for Button, Toggle, Slider / Setpoint, List /
ListItem and DeviceCard. Pressed states and disabled content audited as composited.
