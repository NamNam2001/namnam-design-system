# AGENTS.md: NamNam Design System

Instructions for any AI coding agent working in this repo. Read this file fully before doing anything.
The full rulebook is [`docs/PLAYBOOK.md`](docs/PLAYBOOK.md). Read the sections this file points to; don't load all of it by default.

## What this repo is

**NamNam** is a design system for IoT control UIs: one token source → embedded UI (LVGL on ESP32-S31, 7" 1024×600 parallel-RGB touch panel, PLAYBOOK §13) and web app.
Design philosophy: **Calm Control** (PLAYBOOK §1–§2): ISA-101 High-Performance HMI as the backbone (neutral UI, color only for abnormal states, state always visible), Apple HIG for refinement.

Current state: tokens + build pipeline + web specimens for 29 widgets (Button, Toggle, Checkbox, Slider/Setpoint/Arc, Stepper, Input, Keyboard/Keypad, List/ListItem, DeviceCard, StatTile, Sparkline, Dialog, Sheet, Picker, Calendar, QrCode, IdleFace, Banner, Toast, StatusBar, Progress, Spinner, Skeleton, Badge, StatusDot, EmptyState, SegmentedControl, NavRail);
LVGL code in `ui-embedded/` covers Button, Toggle, Slider, Setpoint, List/ListItem, DeviceCard, Badge, StatusDot, StatusBar, NavRail, Banner, Toast and Dialog. The PC simulator runs behaviour tests, geometry audits, web parity and run-time theme switching, with native 4.3-inch coverage for the status and feedback widgets. The [production checklist](docs/PRODUCTION.md) tracks remaining ports and review. To build panel firmware on this UI (by hand or with an AI agent), follow [`docs/FIRMWARE-GUIDE.md`](docs/FIRMWARE-GUIDE.md). Dialog, Banner, Toast, StatusBar and the patterns AlarmCenter, ConnectionState, AppShell and Idle Display are awaiting Gate 2 review (RFCs in `design/rfcs/`).
AlarmCenter, ConnectionState and AppShell have LVGL renderers and pure C statecharts in `ui-embedded/modules/`. The simulator checks their scenarios against the web scenario lists and renders them at both panel sizes.
Screens: Home, Alarms, Area, Devices and Settings composed in `design/screens/panel.html` (mock transport in `design/contracts/`, a simulation for every screen state, `tools/patterns/panel.test.mjs`; specs in `design/screens/`). The contract has a JSON Schema and matching C model in `ui-embedded/core/nn_model.h`. The Figma plugin generates variables, a Foundations page and a Components page (14 component sets: Button, Toggle, Badge, StatusDot, ListItem, DeviceCard, SegmentedControl, NavRail, StatusBar, Banner, Progress, EmptyState; + a spec sheet per widget).
Home also runs in native LVGL through the generic app HAL and simulator transport, with screen parity at both panel sizes. The generated C model uses `float` for readings, setpoints and levels.
**Not done yet:** LVGL ports for the remaining widgets, firmware transport integration, real-board review, final font, exact panel model (open questions: PLAYBOOK §18).

## Commands

```bash
npm run tokens          # build tokens -> build/ (CSS, JS, LVGL headers) + contrast audit
npm run check           # tokens (strict contrast audit) + static design lint
npm run test:browser    # geometry audit of every specimen: hit areas, containment, line boxes (needs Chrome)
npm run test:patterns   # drive every statechart branch of each pattern specimen and every screen state of the composed panel
npm run verify          # check + test:browser + test:patterns; run before every commit
npm run sim             # LVGL: build the PC simulator, run widget behaviour tests + geometry audit, render specimens to PNG
npm run test:parity     # after sim: compare LVGL widgets with their web specimens (size, radius, border, ring, pixel colors)
```

`npm install` once (only dev dependency: playwright-core, drives the installed Chrome; nothing is downloaded). The token build itself has no dependencies (Node >= 18). Specimens: open `design/specimen/index.html` in a browser (works from file://).

## Map

| Path | What | Edit? |
|---|---|---|
| `tokens/` | Source of truth, W3C DTCG JSON: `primitive.json` → `base.json` + `semantic/<theme>.json` + `modes/<platform>.json` → `component/<widget>.json` | **Yes: the only place values change** |
| `tools/tokens-build/build.mjs` | Zero-dependency build: resolve aliases, emit CSS/JS/C, run contrast audit. System prefix lives in `SYSTEM` | Yes, carefully |
| `build/` | GENERATED: `web/tokens.css`, `web/tokens.js`, `embedded/nn_theme*.h` (macros), `embedded/nn_tokens*.{h,c}` (run-time tables), `audit.md` | **Never by hand**; regenerate and commit with `tokens/` |
| `design/specimen/components/*.css` | Widget styles (BEM, `nn-` prefix); `base.css` holds shared keyframes | Yes |
| `design/specimen/components/<block>.spec.json` | Machine-readable widget spec: elements, modifiers, state hooks, tokens, behavior. Must match the CSS | Yes, in the same commit as the CSS |
| `tools/design-lint/` | `lint.mjs` (static rules) and `browser-audit.mjs` (runs `DS.audit()` on every specimen) | Yes, when adding a rule |
| `tools/figma-plugin/` | Figma plugin source (`plugin.js`, `manifest.json`) and `test-sync.mjs` (runs it against a fake Figma API). Built to `build/figma/` by `npm run tokens` | Yes; Figma output is generated, never edited by hand |
| `design/specimen/components/widgets.js` | Widget factories `NN.*` + simulated device command | Yes |
| `design/specimen/modules/<name>.js` | Modules (patterns): a pure statechart (`reduce`, `view`) + a renderer that composes widgets; no colors or sizes of their own | Yes, after its RFC (`design/rfcs/`) |
| `ui-embedded/modules/<name>/` | Pure C statecharts consume the P1 model. Companion LVGL renderers compose widgets and report intent. | Yes, with their web modules and C simulator scenarios |
| `ui-embedded/app/` | Firmware HAL interfaces, LVGL adapters and the Home composition that consumes P1 records | Yes, with the screen spec and simulator parity |
| `design/rfcs/`, `design/requests/`, `design/screens/` | RFCs for new widgets / patterns (Gate 2), briefs, screen specs (Gate 1); templates in PLAYBOOK §16.18 | Yes |
| `tools/patterns/` | `<name>.test.mjs`: drives every branch of a pattern's statechart in its specimen, and `panel.test.mjs` every screen of the composed panel (`npm run test:patterns`) | Yes, with the module or screen |
| `design/screens/panel.{html,js}` | The composed panel: screens compose widgets and modules only; layout CSS from tokens; covered by the lint and the browser audit | Yes, after the screen's spec |
| `design/specimen/*.html` | One specimen page per layer/widget | Yes |
| `ui-embedded/` | LVGL 9 code, an ESP-IDF component: `core/nn_ui` (token table, theme switch, fonts), `core/nn_audit` (geometry audit), `widgets/<block>/nn_<block>.{c,h}`, `specimen/` (LVGL screens on `nn_specimen_kit`), `sim/` (simulator, `test_widgets.c`, parity cases in `sim_parity.c`) | Yes; values only through `nn_ui_tokens()`, public LVGL API only |
| `tools/sim/` | `sim.mjs` builds and runs the simulator (`npm run sim`; finds CMake, Ninja and MSVC on its own); `parity.mjs` compares its measurements with the web (`npm run test:parity`) | Yes |
| `tools/fonts/glyphs.mjs` | The embedded font's glyph subset (PLAYBOOK §13.1); checked against UI copy by the lint | Yes, when copy needs a new symbol |
| `docs/PLAYBOOK.md` | Rules, workflows, decision log | Yes: record every decision in §19 |

## Hard rules (never break these)

1. **Values only come from tokens.** No hex colors, no raw px in widget/screen CSS or code. Use `var(--nn-…)` / `NN_TK_…`. Private component vars start with `--_`.
2. **Layers** (PLAYBOOK §3.2): Tokens → Widgets → Modules → Screens. A layer only uses layers below it.
   Widgets are "dumb" (render props, report intent; no device/network knowledge). Modules own data + statecharts. Screens only compose and lay out.
3. **Naming** (PLAYBOOK §3.3, §11): BEM with prefix `nn-` (`.nn-device-card__status`, `.nn-button--danger`).
   **States are never in class names**: use `:disabled`, `aria-checked`, `aria-busy`, `aria-disabled`, `data-status`, `data-state` (specimen forcing only), `LV_STATE_*`.
4. **State model** (PLAYBOOK §6): every interactive widget supports default / pressed / focused / disabled (+ hover on web only, never on touch).
   Pressed = state layer at `opacity.state.pressed`; disabled = content at `opacity.state.disabled`.
   Device control always separates **desired vs reported** state: pending → ack / error / timeout (revert + message) / offline (disabled + label).
5. **ISA-101 color rule**: abnormal states change only the status row/icon (dot + color + text), never a whole card. Never convey state by color alone.
6. **Touch**: hit area ≥ `hit-area.min` / `control.height.md` for the platform; visible parts of a control never overflow their container's padding box (only the hit-area surplus may spill into padding, computed from tokens). Smaller inline text (units, badges) must not grow its line box.
7. **Embedded-first**: flat surfaces + 1px borders; no blur, glass or large shadows (they don't run on the MCU and the web must match).
8. **Contrast and lint**: `npm run verify` must pass. Contrast is audited as composited (pressed layers, disabled content, status colors used as text); a widget's CSS never uses another widget's tokens. New status/indicator colors → add a pair to `AUDIT` in `build.mjs`.
9. **Localization**: all docs and code comments are in English. UI copy is localized: English is the default, Vietnamese ships at launch.
   Widget/system strings live in the `MESSAGES` catalog in `widgets.js` (`NN.t('key')`); specimen sample copy uses `DS.L({ en, vi })`.
   Numbers via `NN.num(value, decimals)` (Intl.NumberFormat), never a hard-coded `,` or `.`. Check the longest string and Vietnamese diacritics with the EN/VI switch in the specimen toolbar.
   UI copy uses only characters in `tools/fonts/glyphs.mjs` (the panel font's subset) and Vietnamese is precomposed (NFC); `lint: glyphs` enforces both.

## How to handle a request

Every request starts with **classification** (PLAYBOOK §16.6). Then follow that type's workflow and **stop at its review gate**. Do not pass a gate without the human's approval.

| Type | Example | Workflow |
|---|---|---|
| A. Design bug | control overflows a card | §16.7: root cause, fix at the lowest layer, re-measure everywhere, turn it into an audit rule |
| B. Token change | change accent color | §16.8 |
| C. New icon | | §16.9 (Material Symbols Rounded first) |
| D. Change a widget | add a size | §16.10 |
| E. New widget | ProgressBar, Dialog | §16.11: check it's really needed first; then token → CSS → `widgets.js` → specimen; stop at gate 2 |
| F. Pattern / module | alarms, connection state | §16.12: statechart first; specimen simulates every branch |
| G. New screen | Settings | §16.13: brief → have/missing analysis → screen spec, then **stop at gate 1** |
| H. New feature | schedules, OTA | §16.14: data contract before detailed design |
| I. New platform | 4.3" panel | §16.15 |
| J. Remove / deprecate | | §16.16 |

Templates (brief, RFC, screen spec, feature spec): PLAYBOOK §16.18.

## Definition of done (self-check before asking for review: PLAYBOOK §16.17)

- [ ] `npm run verify` passes (contrast, raw values, token refs, naming, spec vs CSS, English, hit areas, containment, line boxes)
- [ ] LVGL widget: `npm run sim` passes (behaviour tests + `nn_audit` on its specimen), `npm run test:parity` passes with the widget's cases (in `ui-embedded/sim/sim_parity.c`, plus an adapter in `tools/sim/parity.mjs`), and its PNGs were looked at in dark + light; the spec's `lvgl` section names the real code
- [ ] New or changed widget: `<block>.spec.json` updated together with the CSS
- [ ] Specimen shows every modifier × state, checked in dark + light and web + embedded-7in
- [ ] Every statechart branch can be simulated and renders correctly
- [ ] Longest label in EN and VI doesn't break layout; numbers follow the locale
- [ ] Updated: specimen nav (`PAGES` in `design/specimen/specimen.js`) + `index.html`, README widget table, PLAYBOOK §8.4 and §19 decision log

## Working style

- Small batches: one widget / one screen at a time. Report what you verified and how; say plainly what you did not verify.
- Ask the human only for decisions that are theirs (taste, scope, open questions in PLAYBOOK §18). Otherwise follow the playbook.
- Commit messages: imperative, scoped (`feat(toggle): add pending state`, `fix(device-card): keep toggle inside padding`).
- Each ticket runs in a fresh agent chat. Before any edit, run `git rev-parse --show-toplevel HEAD` and `git status --short --branch` and compare with the brief; stop on a mismatch. Put your chat id in the report so fix rounds can resume it.

## Known pitfalls (found on the Korvo-1 board)

1. **Frequent reports must update in place.** `nn_chat_app.c` `compose()` cleans and rebuilds the whole screen. Network, clock and other periodic reports that do not change the layout must update the visible controls in place; a full rebuild per report made the Wi-Fi confirm dialog blink (T22a, 2026-12-21).
2. **Overlays survive rebuilds.** The confirm dialog and the quick panel live on `lv_layer_top()`; keep them mounted across `compose()` and never replay their enter animation for a state that did not change.
3. **Toasts sit above the bottom navigation** and never cover it (T18a round 4).
4. **Theme and appearance changes run on the LVGL task under the LVGL lock** (`nn_chat_apply_appearance`); the UI only emits `NN_CHAT_SET_THEME` (desired) and shows the reported mode.
5. The firmware may call into the UI from more than one task; never do flash/NVS or blocking work in UI callbacks (the firmware's LVGL task stack is in PSRAM).
