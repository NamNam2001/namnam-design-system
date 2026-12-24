# NamNam Design System

**Live specimens:** https://namnam2001.github.io/namnam-design-system/ (redeployed from `main` after CI passes)

Design tokens, widgets and specimens for IoT UI: embedded (LVGL on ESP32-S31) and web, from one source.
Design philosophy: **Calm Control** (ISA-101 backbone + Apple HIG refinement).

- Full rules and workflows: [`docs/PLAYBOOK.md`](docs/PLAYBOOK.md)
- Working with an AI agent (Claude Code, Codex, Cursor, Copilot...): it reads [`AGENTS.md`](AGENTS.md) first.

Assistant firmware uses [on-device Wi-Fi setup](design/screens/wifi-setup.spec.md) with a touch keyboard, English chrome and Vietnamese transcripts. The [chatbot specimen](design/screens/chatbot.html) covers Home-clock, Chat, Settings and a local simulation of standalone Wi-Fi setup at 800×480. See [firmware integration](docs/FIRMWARE-GUIDE.md#52-esp32-s31-chatbot-review-target) and the [display model](ui-embedded/modules/chatbot/README.md). After editing bot.* messages, run `node tools/patterns/chatbot-copy.mjs --write`.

The [assistant preview](design/screens/assistant-nav.html) and LVGL share bottom navigation for Home, Calendar, Chat and Settings. Pull down for quick controls or open Apps from the bottom bar. [Chatbot contract v3](design/features/assistant-navigation.spec.md) adds local reports and on-device Vietnamese lunar dates. Compare [browser screenshots](design/screens/review/t16/README.md) and [native Gate 2 frames](design/screens/review/t16/lvgl.md).

## Quick start

```bash
npm install             # once; only dev dependency is playwright-core (uses your installed Chrome)
npm run tokens          # build tokens + contrast audit
npm run check           # strict token build + static design lint
npm run test:browser    # geometry audit of every specimen (hit areas, containment, line boxes)
npm run test:patterns   # drive every branch of each pattern's statechart in its specimen (alarms, app shell)
npm run sim             # LVGL: build the PC simulator, run widget behaviour tests + geometry audit, render specimens to PNG
npm run test:parity     # after sim: LVGL widgets vs their web specimens, pixel by pixel where fonts allow
npm run verify          # everything above; CI runs the same (.github/workflows/check.yml)
```

Open `design/specimen/index.html` in a browser. Use the toolbar to switch **Dark/Light** and **Web / Embedded 7" / Embedded 4.3"**.
Fonts and icons load from Google Fonts; offline, text falls back to sans-serif and icons show their names.

## Using the tokens in a web app

Load `build/web/tokens.css` and set attributes on `<html>`: `data-theme="dark|light"` and `data-platform="web|embedded-7in|embedded-4in3"`.
Either attribute may be omitted: a missing theme falls back to `dark`, a missing platform to `web`.

## Figma

The Figma file is generated from the tokens and the widget specs by the NamNam Figma plugin: variables, a Foundations
page, and a Components page (component sets for Button, Toggle, Badge, StatusDot, ListItem, DeviceCard, SegmentedControl,
NavRail, StatusBar, Banner, Progress and EmptyState with every value bound to a variable, and a spec sheet per widget from
`design/specimen/components/*.spec.json`). Icons are Material Symbols Rounded glyphs when that font is installed on the
machine running Figma, else outlined placeholders named `icon/<name>`.

1. `npm run tokens` (builds `build/figma/code.js` with the current tokens).
2. Figma **desktop** app, in the target file: **Plugins → Development → Import plugin from manifest…** → `build/figma/manifest.json` (once).
3. **Plugins → Development → NamNam Design System Sync**. It creates or updates the variable collections
   (`NN · Primitives / Base / Theme / Platform / Components`, aliases kept, `var(--nn-*)` code syntax) and regenerates
   the **NamNam · Foundations** page (dark and light side by side) and the **NamNam · Components** page. The
   Components page is tested against a fake Figma API only; check it in Figma before relying on it.

Re-run step 3 after every token change. Share the file with a view link for clients; devs use the specimens and `build/`.

## Naming (playbook §3.3)

Everything exported carries the system prefix, so NamNam can live inside other web apps or LVGL projects without collisions.

| Where | Pattern | Example |
|---|---|---|
| CSS custom property | `--nn-<token>` | `--nn-bg-canvas`, `--nn-button-height-md` |
| CSS class (BEM) | `nn-<block>[__element][--modifier]` | `.nn-button--danger`, `.nn-device-card__status` |
| C macro (LVGL) | `NN_TK_<TOKEN>` | `NN_TK_BG_CANVAS`, `NN_TK_BUTTON_HEIGHT_MD` |
| C header | `nn_theme.h` (+ `nn_theme_<theme>_<panel>.h`) | `#include "nn_theme.h"` |
| C token table (run time) | `nn_tokens_<theme>_<panel>` field `<token>` | `nn_ui_tokens()->button_height_md` |
| C function (LVGL widgets) | `nn_<block>_<action>` | `nn_button_create()`, `nn_button_set_loading()` |
| C enumerator | `NN_<BLOCK>_<GROUP>_<VALUE>` | `NN_BUTTON_VARIANT_DANGER` |
| JS widget library | `NN.<widget>()` | `NN.toggle({ checked: true })` |

Private custom properties inside a component start with `--_` and are never exported.

## Layout

```
tokens/                      source of truth (W3C DTCG JSON), the only place values are edited
  primitive.json             raw palette, never used by UI code
  base.json                  shared semantic: space, radius, stroke, font, opacity, motion
  semantic/{dark,light}.json theme: color roles
  modes/{web,embedded-7in,embedded-4in3}.json  platform: type scale, control sizes, hit area
  component/*.json           component tokens (references only)
tools/tokens-build/build.mjs zero-dependency build (Node >= 18)
build/                       GENERATED, do not edit
  web/tokens.css             --nn-* custom properties per [data-theme][data-platform]
  web/tokens.js              window.DS_TOKENS for specimens
  embedded/nn_theme.h        include this in LVGL code; picks theme/panel by macro
  embedded/nn_theme_*.h      #define NN_TK_* (RGB888 + RGB565, px, ms, lv_opa_t, lv_anim paths)
  embedded/nn_tokens*.{h,c}  the same tokens as const tables per theme x panel, for run-time theme switching
  audit.md                   contrast report
design/specimen/             one page per layer/widget: every modifier x every state
  components/*.css           widget styles (BEM, nn- prefix), token custom properties only
  components/<block>.spec.json  machine-readable widget spec, cross-checked against the CSS by the lint
  components/widgets.js      widget factories (NN.*) + simulated device command / statechart
tools/design-lint/           lint.mjs (static rules, CSS and C) + browser-audit.mjs (DS.audit() on every specimen)
tools/sim/sim.mjs            builds and runs the LVGL simulator with the installed CMake + compiler
ui-embedded/                 LVGL 9 code, an ESP-IDF component (CMakeLists.txt + idf_component.yml)
  core/nn_ui.{c,h}           runtime: active token table, run-time theme switch, fonts, pre-blended state colors,
                             CSS line boxes, the shared spinner, numbers with the locale's decimal mark, capitals
  widgets/<block>/           nn_<block>.{c,h}; the contract is the same <block>.spec.json as the web
  specimen/                  one LVGL screen per widget: every modifier x state at 1024x600 (shared parts: nn_specimen_kit)
  sim/                       PC simulator: behaviour tests + deterministic PNG renders + parity cases (window on Windows)
```

## Widgets so far

The [production checklist](docs/PRODUCTION.md) records the simulator and parity baseline for the LVGL entries below. To build panel firmware on the `ui-embedded` component, with or without an AI agent, see the [firmware guide](docs/FIRMWARE-GUIDE.md).
The panel composes these widgets over the [data contract](design/contracts/panel-data.spec.md).

| Widget | Block(s) | Specimen | LVGL | Notes |
|---|---|---|---|---|
| Button | `nn-button` | `button.html` | `nn_button` (sim, not on board yet) | 4 variants, icon-only, loading keeps width |
| Toggle | `nn-toggle` | `toggle.html` | `nn_toggle` (sim, not on board yet) | role=switch, pending state, desired/reported demo |
| Slider, Setpoint | `nn-slider`, `nn-setpoint` | `slider.html` | `nn_slider`, `nn_setpoint` (sim, not on board yet) | normal-range band, current reading, debounced commit |
| Arc | `nn-arc` | `arc.html` | when the firmware needs it ([RFC 017](design/rfcs/017-arc.md)) | 270° circular gauge (`role=meter`) and dial (`--interactive`, `role=slider`), normal-range band, reported reading tick, desired/reported statechart |
| List, ListItem | `nn-list`, `nn-list-item` | `list-item.html` | `nn_list` (sim, not on board yet; status web only) | interactive / with control / read-only; status warning / critical / info / offline |
| DeviceCard | `nn-device-card` | `device-card.html` | `nn_device_card` (sim, not on board yet) | toggle / read-only / interactive; ok/warning/critical/info/offline, pending, failed command; compact; 7" dashboard |
| StatTile | `nn-stat-tile` | `stat-tile.html` | when the firmware needs it ([RFC 015](design/rfcs/015-stat-tile.md)) | one measured, read-only value + unit; optional trend sparkline and neutral secondary line; status row only when abnormal, stale or offline; compact, interactive, aligned |
| Sparkline | `nn-sparkline` | `sparkline.html` | when the firmware needs it ([RFC 016](design/rfcs/016-sparkline.md)) | bare single-series trend line (no axes/tooltips); optional normal-range band; gaps, flat series, stale dimmed; warning/critical end dot only |
| Dialog | `nn-dialog` | `dialog.html` | `nn_dialog` (7" and 4.3" sim, [RFC 001](design/rfcs/001-dialog.md)) | critical alarm acknowledgement and confirmations with modal focus and scrim |
| Sheet | `nn-sheet` | `sheet.html` | when the firmware needs it ([RFC 018](design/rfcs/018-sheet.md)) | non-critical bottom or `--end` modal panel (scrollable body, fixed header/footer, dismissible or locked); 7" & 4.3" frames |
| Picker | `nn-picker` | `picker.html` | when the firmware needs it ([RFC 019](design/rfcs/019-picker.md)) | single-choice field (`Input` look) opening a Sheet of `ListItem` radio rows; disabled reasons, scrolling, desired/reported statechart |
| Calendar | `nn-calendar` | `calendar.html` | when the firmware needs it ([RFC 020](design/rfcs/020-calendar.md)) | month grid: one date or a range (ISO dates), today ring, marked days, min/max and disabled days, locale week start, APG keyboard grid; `--side` layout for the 4.3" screen |
| TranscriptBubble | `nn-bubble` | `bubble.html` | `nn_bubble` (both panels, RFC 023) | wrapping, labeled transcript updates |
| QrCode | `nn-qr-code` | `qr-code.html` | nn_qr_code (7in and 4.3in simulator) | QR code on a light plate in both themes, whole pixels per module, caption + typed fallback, loading / expired; modules identical to `lv_qrcode` (`npm run test:qr`) |
| IdleFace | `nn-idle-face` | `idle.html` | when the firmware needs it ([RFC 022](design/rfcs/022-idle.md)) | full-frame time and date, optional status, day and night typography, optional wake target |
| Banner | `nn-banner` | `banner.html` | `nn_banner` (7" and 4.3" sim, [RFC 002](design/rfcs/002-banner-toast.md)) | persistent notice or alarm with an optional action |
| Toast | `nn-toast` | `banner.html` | `nn_toast` (7" and 4.3" sim, [RFC 002](design/rfcs/002-banner-toast.md)) | one noninteractive info or error message at a time, with a default 3 s dwell |
| StatusBar | `nn-status-bar` | `status-bar.html` | `nn_status_bar` (7" and 4.3" sim, [RFC 004](design/rfcs/004-status-bar.md)) | clock + indicators (connection, alarm count as a button); one small control tall; updates by ID |
| Progress | `nn-progress` | `progress.html` | nn_progress (7in and 4.3in simulator) | determinate / indeterminate / error; label and value |
| Spinner | `nn-spinner` | `progress.html` | nn_spinner (7in and 4.3in simulator) | sm / md / lg; neutral, round on the glass |
| VideoCard | `nn-video-card` | `video-card.html` | nn_video_card | card or row: 16:9 preview, duration or live, watched bar, title and channel |
| ChannelTile | `nn-channel-tile` | `channel-tile.html` | nn_channel_tile | card or row: square logo, number and name, programme with progress, favourite star, current channel |
| Chips | `nn-chips` | `chips.html` | `nn_chips` (7" and 4.3" sim, [RFC 031](design/rfcs/031-chips.md)) | filter row of any length that scrolls sideways |
| MediaAction | `nn-media-action` | `media-action.html` | `nn_media_action` (7" and 4.3" sim, [RFC 032](design/rfcs/032-media-action.md)) | icon with an optional word on the scrim over video; favourite tone; open and on states; round shape for the middle of the picture |
| CaroBoard | `nn-caro-board` | `caro-board.html` | `nn_caro_board` (7" and 4.3" sim, [RFC 034](design/rfcs/034-caro-board.md)) | 15 × 15 board drawn by one object: pieces, newest move, winning line, aimed cell |
| Skeleton | `nn-skeleton` | `progress.html` | when the firmware needs it (RFC 006) | text (one type role's line box) / block / circle; static, no shimmer |
| Badge | `nn-badge` | `badge.html` | `nn_badge` (7" and 4.3" sim, [RFC 007](design/rfcs/007-badge-status-dot.md)) | neutral / accent / critical; count with 99+ |
| StatusDot | `nn-status-dot` | `badge.html` | `nn_status_dot` (7" and 4.3" sim, RFC 007) | ok / warning / critical / info / offline; dot + words |
| EmptyState | `nn-empty-state` | `empty-state.html` | nn_empty_state (7in and 4.3in simulator) | empty / error / loading; one action at most |
| SegmentedControl | `nn-segmented` | `segmented.html` | nn_segmented (7in and 4.3in simulator) | 2–5 options, words / icons; fill; device command pending; view switch |
| Checkbox | `nn-checkbox` | `checkbox.html` | when the firmware needs it ([RFC 011](design/rfcs/011-checkbox.md)) | checked / mixed; box + words one tap target; forms and filters, not device on/off |
| Stepper | `nn-stepper` | `stepper.html` | when the firmware needs it ([RFC 012](design/rfcs/012-stepper.md)) | a local number in steps (settings, times); one width for the range; not a device target (that is the Setpoint) |
| Input | `nn-input` | `input.html` | when the firmware needs it ([RFC 013](design/rfcs/013-input.md)) | label above, helper / error line; password show / hide, clear; no system keyboard on the panel |
| Keyboard | `nn-keyboard` | `keyboard.html` | when the firmware needs it ([RFC 014](design/rfcs/014-keyboard.md)) | on-screen keyboard: letters + 2 symbol pages (all printable ASCII), shift / caps lock; `--numeric` keypad with the locale's decimal key |
| NavRail | `nn-nav-rail` | `nav-rail.html` | `nn_nav_rail` (7" and 4.3" sim, [RFC 010](design/rfcs/010-nav-rail.md)) | 3–5 destinations on the left; current screen; badge count; select and reselect intent |

## Patterns / modules so far

| Module | Code | Specimen | LVGL | Notes |
|---|---|---|---|---|
| AlarmCenter | `NN.alarmCenter` (`design/specimen/modules/alarm-center.js`) | `alarm-center.html` | [`nn_alarm_center`](ui-embedded/modules/alarm-center/alarm-center.spec.md), 7" and 4.3" sim | critical dialog until acknowledged, banner, toast and event history ([RFC 003](design/rfcs/003-alarm-center.md)) |
| ConnectionState, AppShell | `NN.connection`, `NN.appShell` (`design/specimen/modules/`) | `app-shell.html` | [`nn_connection`](ui-embedded/modules/connection/connection.spec.md), [`nn_app_shell`](ui-embedded/modules/app-shell/app-shell.spec.md), 7" and 4.3" sim | link grace and offline lock, local navigation, alarm count and clock ([RFC 005](design/rfcs/005-connection-app-shell.md)) |
| Idle Display | `NNIdle` (`design/specimen/modules/idle.js`) | `idle.html` | after Gate 2 ([RFC 022](design/rfcs/022-idle.md)) | composes IdleFace and StatusDot for scheduled night dimming, optional screen-off, alarm priority and touch to wake |

## Screens so far

Composed in **[design/screens/panel.html](design/screens/panel.html)**: the whole panel in the AppShell with the nav
rail, every screen state behind a simulation (alarms, link, clock, configuration, command outcome), tested by
`tools/patterns/panel.test.mjs`. Specs: [Home](design/screens/home.spec.md) (ISA-101 level 1 overview),
[Alarms](design/screens/alarms.spec.md) (alarm summary), [Area](design/screens/area.spec.md) (level 2),
[Devices](design/screens/devices.spec.md), [Settings](design/screens/settings.spec.md). The mock transport supplies
areas, devices, readings and alarms under the panel data contract. `npm run test:contract` checks the fixtures
and verifies that `ui-embedded/core/nn_model.h` matches the JSON Schema.

## Rules (playbook §4, §11, §15, §16)

1. Change values only in `tokens/`, then rebuild and commit `tokens/` and `build/` together.
2. UI code uses semantic/component tokens only: no hex, no px.
3. BEM with the `nn-` prefix. States are never in class names (`:disabled`, `aria-busy`, `LV_STATE_PRESSED`).
4. New request? Classify it first (playbook §16.6), then follow that type's workflow and stop at its review gate.
5. A widget is done when it is in a specimen with every modifier x state, the audit passes, and it was checked on the real board.

## LVGL usage

Add `ui-embedded/` to `EXTRA_COMPONENT_DIRS` (ESP-IDF; LVGL ^9.6 comes from `idf_component.yml`), or
`add_subdirectory()` it after LVGL and link `namnam_ui`.

```c
#include "nn_button.h"

nn_ui_init(&nn_tokens_dark_7in);                 /* once, after lv_init() */

lv_obj_t * on = nn_button_create(parent);
nn_button_set_icon(on, LV_SYMBOL_POWER);          /* glyph of the icon font */
nn_button_set_text(on, "Turn on");
lv_obj_add_event_cb(on, on_turn_on, LV_EVENT_CLICKED, NULL);
nn_button_set_loading(on, true);                  /* while the command is in flight */

nn_ui_set_tokens(&nn_tokens_light_7in);          /* run-time theme switch: every widget restyles */
```

Code that only needs one fixed theme can use the macros instead: `#include "nn_theme.h"` and
`NN_TK_BUTTON_HEIGHT_MD` (`-DNN_THEME_LIGHT` for the light theme).

`npm run sim` builds the PC simulator (CMake + MSVC on Windows, gcc/clang elsewhere; LVGL v9.6.0 is downloaded on
the first run), runs the widget behaviour tests, audits every specimen screen with `nn_audit` (hit area, overlapping
touch areas, containment, overflow; the same call works on the board) and writes `ui-embedded/sim/out/<widget>-<theme>.png`.
Badge, StatusDot, StatusBar, NavRail, Banner, Toast and Dialog also render and audit at 800×480 under `ui-embedded/sim/out/4in3/`.
AlarmCenter, ConnectionState and AppShell render at both sizes. The simulator checks the compiled C and web scenario names and runs the C scenarios before rendering. On Windows, open the live module specimen with `npm run sim -- --window --specimen app-shell` or `--specimen alarm-center`.

The [firmware HAL](ui-embedded/app/README.md) hosts native Home inside AppShell. `npm run test:parity` also checks the composed Home panel at both sizes against its web implementation. On Windows, `npm run sim -- --window --specimen home` opens the native view with the mock transport.
It also measures a set of cases for each widget with LVGL code (`out/parity-<widget>-<theme>.json|png`, listed in
`ui-embedded/sim/sim_parity.c`); `npm run test:parity` renders the same cases on the web specimen and compares them
(needs Chrome).
`npm run sim -- --window` opens an interactive 1024x600 window on Windows. The simulator also writes
`ui-embedded/sim/out/fonts.json`: every font face (role, size, weight) the LVGL code asks for, i.e. what the product
font must be converted to; `node tools/fonts/glyphs.mjs` prints the glyph ranges (playbook §13.1).

On ESP-IDF, LVGL is configured in menuconfig. Until the product font is chosen, text uses LVGL's built-in
Montserrat: enable `CONFIG_LV_FONT_MONTSERRAT_16`, `_20`, `_24` and `_28` for the Button, `_48` for the
Setpoint's value, and `_30` and `_32` for the DeviceCard's value and icon (a missing size falls back to the next
smaller one that is enabled). Checked so far: the component compiles and links for `esp32s31` with
ESP-IDF v6.1 (the target is still a preview there: `idf.py --preview set-target esp32s31`); it has not run on a board yet.

## Open decisions (playbook §18)

- Exact panel model: the target is decided (7" 1024x600 parallel RGB on ESP32-S31, playbook §13); the model confirms the pixel aspect (about 1.052 on common 7" glass) and the minimum pixel clock.
- Final font (Inter is a placeholder on the web, LVGL's built-in Montserrat on the panel; must cover Vietnamese and allow embedding).
- Icon style: Material Symbols Rounded used for now.

## License

[MIT](LICENSE)
