# NamNam Design System: Playbook

> **NamNam** is the name of the design system (code prefix `nn`); **Calm Control** is the name of the design philosophy (§1).
> Design language and process for IoT products (embedded LVGL + web app + backend), so that every screen,
> on every platform, looks and behaves like **one unified operating system**, not a collection of disconnected screens.
> This is also the foundation document for **building the design team** (people + AI agents).

- Version: 0.4 (English translation; UI copy localized: en default, vi at launch). v0.3 added §16.6–§16.19: workflow by request type
- Last updated: 2026-11-15 (v0.1: 2026-11-13)
- Location: `docs/PLAYBOOK.md` in the NamNam repo (this is the only copy; all paths in this file are relative to the repo root)
- For AI agents: read `AGENTS.md` at the repo root first; read this file section by section as needed
- Owner: Nam
- Status: **philosophy + methodology decided**; waiting on the target display (§13) to fill in final numbers

---

## 0. How to use this file

1. This file is the **single source of truth** for the design language. Tokens, code and Figma must all point back here.
2. Lower layers are decided first, upper layers later: Philosophy → Tokens → States → Icons/Widgets → Modules → Screens.
3. Every decision must be a **number or a checkable rule**, never "whatever feels right".
4. Tick a checkbox `[ ]` only when there is a decision **and** an owner; record it in the Decision log (§19).
5. When going deep with the team/Claude: copy the relevant section into the chat instead of re-discussing from scratch.
6. **New request (bug fix, widget, screen, feature...) → start at §16.6: classify first, then follow the workflow for that type.**

---

## 1. Philosophy: "Calm Control"

### 1.1 Positioning

> The product is an **IoT control system** for **operators / technicians / end users**,
> and using it must feel like **a professional measuring instrument with the finish of a premium product**:
> calm, clear, instantly responsive, trustworthy.

- [ ] Adjust the positioning statement for the specific customer / domain (BMS, HVAC, factory, smart home...)

### 1.2 Four principles

| # | Principle | In practice | Forbidden |
|---|---|---|---|
| 1 | **State is always clear** | Every device is readable at a glance: on/off, sending command, error, offline | State shown by color alone |
| 2 | **Instant feedback** | Touch down → visual feedback < 50ms; never wait for the network before updating the UI | UI "frozen" while waiting for the device |
| 3 | **Color has meaning** | Neutral background; accent for the primary action; red/yellow only for abnormal conditions | Decorative color, gratuitous gradients |
| 4 | **One geometric rule** | All spacing, radius and stroke come from one scale | Arbitrary values (13px, 7px...) |

### 1.3 What we do NOT want

- Not like an AI template (purple-blue gradients, rounded cards everywhere, icons mixed from several sets)
- Not "default Material", no 1:1 copy of iOS/Windows
- No blur/glass, no large shadows (expensive on an MCU, and not used on web either; see §12)
- No attention-grabbing animation, no blinking (except controlled critical alarms)

---

## 2. Reference sources (decided)

**Formula: ISA-101 as the backbone + Apple HIG for refinement + our own geometric identity.**

| Source | What we take | What we don't take |
|---|---|---|
| **ISA-101 High-Performance HMI** | Neutral background, color only for abnormal conditions, fast-to-read state | The "old" gray look of legacy HMIs |
| **Siemens iX** (open-source, industrial) | Device state, alarm and operations dashboard patterns | Siemens brand identity |
| **Material 3** | **State layer model** (pressed/disabled/selected via opacity overlay), tonal palettes | Default "Material look" |
| **IBM Carbon** | Token structure, how to write component docs | Desktop density too high for small screens |
| **Apple HIG** | Type hierarchy, whitespace, meaningful motion | Liquid Glass / blur; SF Pro font, SF Symbols (license limits) |
| **Material Symbols** (Google) | Starter icon set, Fill/Weight axes (§7) | Dynamic color, ripple, Android look |
| **Nothing OS** (as a method reference) | Building identity from just a few geometric rules | Copying the original dot-matrix |

Theoretical foundation: Dieter Rams' 10 principles ("less, but better"), Swiss grid, Fitts / Hick / Gestalt laws.

---

## 3. Organizing methodology

### 3.1 Method stack

| Layer | Method | Solves |
|---|---|---|
| UX process | **Double Diamond** | Get the problem right before getting the solution right |
| Structure | **Tokens – Widgets – Modules – Screens** (Atomic Design spirit) | Build small to large, boundaries by responsibility |
| Source of truth | **Token-first**: 3 tiers + modes, DTCG standard | One place for every number |
| Naming | **BEM** (Modifier separate from State) | Designers, web devs and embedded devs use the same names |
| Data | **OOUX** from the device data contract | Same data fields on every platform |
| Behavior | **Statechart** for every interactive widget/module | One diagram = design spec + dev logic + QA test cases |
| Documentation | **Docs-as-code** | Specs live next to code, versioned, readable by agents |
| Quality | **Automated audit + specimen + visual regression** | Machines catch deviations from the standard |
| Governance | **Design system as a product**: semver, changelog, RFC | Nobody invents their own components |

### 3.2 Four layers and their boundaries

Keep the **mindset** of Atomic Design (build bottom-up, upper layers only compose lower layers), **drop the names** atoms/molecules/organisms.

| Layer | Contains | May know | **Must not** | Atomic equivalent |
|---|---|---|---|---|
| **Tokens** | Color, spacing, radius, stroke, font, motion | Only numbers | Contain logic | (none) |
| **Widgets** | Button, toggle, slider, card, list item, icon | Tokens + props passed in | Know about devices, network, MQTT | Atoms + Molecules |
| **Modules** | HvacPanel, RelayGroup, AlarmCenter | Widgets + device data + statechart | Set their own colors/sizes | Organisms |
| **Screens** | Compose modules into a screen | Layout, navigation | Contain control logic | Templates + Pages |

**Golden rule: Widgets are "dumb", Modules are "smart".** If a widget needs splitting → use a BEM element, don't create a new layer.

### 3.3 Name & prefix architecture

The root name **NamNam** is neutral (no hardware, product type or customer in it), so it can be used for any future product.
Every extension gets a child name following a fixed rule:

```
NamNam                        ← design system (code prefix: nn)
│   Philosophy: "Calm Control" ← principles (§1), not the system name
├── NamNam Tokens             ← Tokens layer
├── NamNam Icons              ← icon set (§7)
├── NamNam Widgets            ← Widgets layer
├── NamNam Patterns           ← alarms, connectivity, empty, loading...
├── NamNam Shell              ← "OS" layer: status bar, navigation, control center, notifications
├── Platform adapters: NamNam for LVGL · NamNam for Web · (NamNam for Flutter...)
├── Themes: Dark / Light · per-customer theme (white-label) if needed
└── Generations: NamNam 1, NamNam 2  ← on major visual language changes
```

| Where | Rule | Example |
|---|---|---|
| CSS variable (token) | `--nn-<token>` | `--nn-bg-canvas`, `--nn-button-height-md` |
| Component-internal CSS variable | `--_<name>` (not exported) | `--_bg`, `--_height` |
| CSS class (BEM) | `nn-<block>[__element][--modifier]` | `.nn-button--danger`, `.nn-device-card__status` |
| Keyframes / global CSS names | `nn-<name>` | `nn-spin` |
| C macro (token) | `NN_TK_<TOKEN>` | `NN_TK_BG_CANVAS` |
| C header | `nn_theme.h`, `nn_theme_<theme>_<panel>.h` | `nn_theme_dark_7in.h` |
| C config macro | `NN_<NAME>` | `NN_THEME_LIGHT`, `NN_PLATFORM_7IN` |
| C function (LVGL widget) | `nn_<block>_<action>` | `nn_button_create()`, `nn_toggle_set_pending()` |
| JS library | `NN.<widget>()` | `NN.toggle({...})` |
| Package (when split out) | `@namnam/<part>` | `@namnam/tokens`, `@namnam/web` |

The prefix lives in **one place**: `SYSTEM` in `tools/tokens-build/build.mjs`.
Public token names (`button.height.md`) carry no prefix; the prefix is only added when generating code.

---

## 4. Design Tokens

### 4.1 Three tiers + modes

```
Primitive  →  Semantic  →  Component
(raw value)   (role)        (local decision)
        ▲ modes layered over Semantic/Component:
          theme:    dark | light
          platform: web | embedded-7in | embedded-4.3in
```

| Tier | Example | Who may use it |
|---|---|---|
| Primitive | `color.gray.900 = #121417`, `color.red.500 = #EF4444`, `size.12 = 12px` | **Only** referenced by semantic/component tokens; code does not use them |
| Semantic | `bg.surface.card = {color.gray.900}`, `status.critical = {color.red.500}` | Web + embedded code |
| Component | `component.card.padding = {space.md}` | That widget's code |

Rules:
- Code **uses only semantic/component tokens**. No raw hex, no raw px in UI code.
- Platform differences are handled by **modes**; do not create a separate "platform" tier:
  `component.card.padding`: web = 24 | embedded-7in = 16 | embedded-4.3in = 12
- Padding/spacing may shrink per mode; **touch targets must not shrink** (computed in mm, §5).
- Name by role, not by value (`text.primary`, not `gray-900-text`).

### 4.2 Format (DTCG)

```json
{
  "color": {
    "gray": {
      "50":  { "$type": "color", "$value": "#F7F8F9" },
      "900": { "$type": "color", "$value": "#121417" }
    },
    "red":  { "500": { "$type": "color", "$value": "#EF4444" } }
  },
  "bg": {
    "surface": {
      "card": { "$type": "color", "$value": "{color.gray.900}" }
    }
  },
  "status": {
    "critical": { "$type": "color", "$value": "{color.red.500}" }
  }
}
```

- Design colors in OKLCH (perceptually even lightness), store/export as sRGB hex so every tool can read them.
- Files are split by tier and mode:

```
tokens/
  primitive.json
  semantic/  dark.json  light.json
  component/ *.json
  modes/     web.json  embedded-7in.json  embedded-4.3in.json
```

### 4.3 Pipeline

```
tokens/*.json (repo — primary source)
   │
   └── tools/tokens-build/build.mjs  (zero dependencies; `npm run tokens`)
         ├──► web:      build/web/tokens.css (--nn-* custom properties per theme x platform), tokens.js
         ├──► embedded: build/embedded/nn_theme.h + nn_theme_<theme>_<panel>.h
         │              (LVGL hex/RGB565 colors, px per mode, lv_opa_t, font macros, lv_anim paths)
         └──► build/audit.md (contrast report; `npm run tokens:check` fails the build on a miss)
```

- The build is in-house on purpose (small, no dependencies). Style Dictionary remains an option if more output formats are needed.

- The LVGL transform **must be written in-house** (RGB565, px per mode, fonts, `lv_anim` paths). Nothing off the shelf.
- Never hand-edit generated files. Change a token → run the pipeline → commit both.

### 4.4 Figma (currently on the free plan)

- **The repo `tokens/` is the primary source; Figma follows** (the free plan limits Variables modes and MCP calls).
- **Figma is generated, not hand-synced**: the NamNam Figma plugin (`tools/figma-plugin/`, built to `build/figma/`)
  creates or updates the Variables (collections NN · Primitives / Base / Theme / Platform / Components, aliases kept,
  WEB code syntax `var(--nn-*)`, primitives hidden) and regenerates the "NamNam · Foundations" page.
  Change tokens → `npm run tokens` → run the plugin again. Never edit the generated variables by hand.
  If the plan limits modes, the plugin splits Theme/Platform into one collection per mode.
  `npm run test:figma` runs the plugin against a fake Figma API in CI. Phase 2 (planned): components from `<block>.spec.json`.
- Designers change tokens via PR into `tokens/`, then re-run the plugin.
- Screen handoff to devs/agents: **PNG at native resolution (1x) + short notes** (sizes, spacing, touch behavior).
- Figma MCP: only for complex screens that need exact measurements (the free plan has only a few calls per month).
- When upgrading to paid Figma: Figma Variables + Tokens Studio can become the source, with two-way sync to the repo.

### 4.5 Versioning

- [ ] Tokens follow **semver**: rename/remove a token = major; add = minor; change a value = patch
- [ ] `tokens/CHANGELOG.md` for every release

---

## 5. Technical standards (decided numbers)

Physical unit conversion: **px = mm × DPI / 25.4**
Example: a 7" 1024×600 display ≈ 170 DPI; a 4.3" 800×480 display ≈ 214 × 226 ppi (the second embedded target, §13.2).
Chosen panel (§13): common 7" 1024×600 glass is **169 ppi horizontal × 177 ppi vertical**. Its pixels are not square (aspect ≈ 1.052), so a millimetre rule gives a different pixel count per axis. The mode token `display.pixel-aspect` carries the ratio (§13).

| Item | Rule | Starting value (7" ~170 DPI) | Status |
|---|---|---|---|
| Grid | Multiples of 4, layout in multiples of 8 | 4 / 8 / 12 / 16 / 24 / 32 / 48 | [ ] |
| Touch target | ≥ 9mm (recommended), minimum 7mm | ≥ 60px (minimum 48px) | [ ] |
| Font size | 1.25 ratio scale, max 6 sizes | 16 / 20 / 24 / 30 / 38 / 48 | [ ] test on board |
| Font | One family, full Vietnamese diacritics coverage (localized UI, see below), subset for LVGL | <choose font> | [ ] |
| Radius | Fixed scale | sm 8 / md 12 / lg 20 / pill | [ ] |
| Nested radius | **outer radius = inner radius + padding** | card 20, padding 8 → button 12 | [ ] |
| Border | Hairline; prefer separating areas with background | 1px | [ ] |
| Icon stroke | ≈ text stroke weight at the same size | 2px @24; 2.5–3px @32–48 | [ ] |
| Depth | No shadows; use layered backgrounds + borders | surface-0 / 1 / 2 + 1px | [ ] |
| Color | 1 neutral ramp + 1 accent + 4 status (success/warning/critical/info) | — | [ ] |
| Theme | Dark + light built from the start (separate mappings, no auto-invert) | — | [ ] |
| Contrast | WCAG 2.2 AA, measured with a tool | text ≥ 4.5:1, UI ≥ 3:1 | [ ] |
| Motion | See §10 | 100 / 150 / 200 / 300ms | [ ] |
| Reduced motion | Mandatory | opacity/instant fallback | [ ] |

Localization: product UI copy is localized; launch locales are English (default) and Vietnamese. Specimens use English sample copy plus Vietnamese stress cases (diacritics, longest strings). Numbers and units are formatted per locale (`Intl.NumberFormat` on web, the equivalent in firmware); never hard-code decimal separators.

---

## 6. State model (applies to EVERY widget)

### 6.1 Interaction states

| State | Visual rule | Behavior | Web | Embedded |
|---|---|---|---|---|
| Default | Per component tokens | | ✓ | ✓ |
| Hover | State layer 8% | Only with a mouse | ✓ | ✗ |
| **Pressed** | State layer **12%** (the component's "on" color) | Shown on **touch down**, action on **release** | ✓ | ✓ |
| Focused | 2px ring, 2px offset | Required if there is a keyboard / rotary encoder | ✓ | if physical input exists |
| Selected / On | Accent background, on-accent text; **filled** icon | | ✓ | ✓ |
| **Disabled** | Content at **38%** opacity, no touch response | Still readable (≥ 3:1), with a reason if needed | ✓ | ✓ |
| **Loading** | **Keep the same size**, spinner replaces the label | Blocks repeat taps | ✓ | ✓ |
| **Error** | Critical border + icon + descriptive text | Never color alone | ✓ | ✓ |

LVGL: use the built-in states (`LV_STATE_PRESSED`, `LV_STATE_DISABLED`, `LV_STATE_CHECKED`, `LV_STATE_FOCUSED`).

### 6.2 IoT device state (desired vs reported)

The **desired** state (what the user just tapped) and the **actual** state (what the device reports) are always kept separate.

```
        tap
 off ────────► pending ──ack────────► on
  ▲              │
  │              ├── timeout / error ──► off + short error toast
  │              │
  └──────────────┘
 * ──device offline──► disabled + label "Offline"
 * ──device online───► back to reported state
```

- Pending: switch immediately to the new state in an "in progress" form (e.g. "Turning on…") + a small indicator; default timeout: [ ] <decide, e.g. 5s>.
- Every module that controls a device **must** include this statechart in its spec.

---

## 7. Icon system

### 7.1 Geometric rules

- 24×24 grid; keylines: circle 20, square 18, rectangle 20×16.
- Even stroke (per §5), 2px corners, round caps, prefer 90° and 45° angles.
- **Outline = default; Filled = on/active.** This is a meaningful rule, not decoration.
- One single set: bootstrap from **one** open-source set, then adjust to the rules. No mixing sets.

**Proposed starter set: Material Symbols (Google)**

| Criterion | Why |
|---|---|
| Built-in **Fill** axis (0 ↔ 1) | Matches the rule outline = default, filled = active exactly |
| **Weight** axis | Tune stroke weight to match §5 (e.g. heavier strokes on 32–48 icons on low-DPI displays) |
| **Grade** + **Optical size** (20–48) axes | Fine-tune visual weight by size and by dark/light background |
| Large library | Many device, system and IoT icons available |
| Open license (Apache 2.0) | Usable in commercial products — [ ] re-confirm the license before release |

- Choose **one style** only: [ ] Outlined / [ ] Rounded / [ ] Sharp. Suggestion: Rounded (soft, fits "Calm"), or Sharp for a more technical feel.
- Decide **one parameter set** for the whole system: Weight = [ ] (e.g. 400 @24, 500 @32–48), Grade = [ ] (e.g. 0 on light, −25 on dark), Optical size = per display size.
- **LVGL does not use variable axes at runtime** → pre-export each variant (outline/filled × each size) as static SVG, then build bitmap/font.
- Missing domain icons → draw them on **the same grid + parameters** as Material Symbols so the set stays consistent.
- Fallback if the look doesn't fit: Lucide / Phosphor / Tabler (also open license, but no Fill axis).

### 7.2 Source and output

```
icons/src/*.svg (source, viewBox 24, SVGO-optimized)
   ├──► web:      SVG sprite / component
   └──► embedded: icon font (lv_font_conv) or bitmap per size 24 / 32 / 48
```

- LVGL icon fonts are **bitmaps at fixed sizes** → each size costs its own flash; only generate sizes actually used.
- Naming: `<category>/<name>[-<variant>]` (e.g. `system/wifi-off`, `device/fan-filled`).

### 7.3 Starter set (~20 icons)

| Group | Icons | Status |
|---|---|---|
| Navigation | back, home, menu, close | [ ] |
| System | wifi (3 levels + off), power, settings, cloud-off | [ ] |
| Status | success, warning, critical, info | [ ] |
| Action | add, edit, delete, refresh | [ ] |
| Domain | <project devices: fan, relay, thermostat, sensor...> | [ ] |

---

## 8. Widget & Module spec

### 8.1 Template (one `*.spec.md` file per widget/module, next to the code)

**Widgets use a machine-readable spec: `design/specimen/components/<block>.spec.json`.** It is the single description of a
widget (block, elements, modifiers, defaults, state hooks, token prefixes, behavior, a11y, LVGL notes) and is consumed by
the design lint (cross-checked against the CSS), and later by the LVGL implementation and the Figma generator.
Change the spec and the CSS in the same commit; `npm run lint` fails when they disagree.
The prose template below is still the checklist of what a spec must cover, and is used as-is for modules.

```md
### <Name>  (BEM block: <block-name>)

Layer: Widget | Module
Purpose: <one sentence>
Anatomy (BEM elements): <block>__<element>, ...
Modifiers (static variants): <--variant / --size>
States: per §6.1 (+ statechart §6.2 if it is a device-control module)
Props / Data: <name, type, default>  (module: map to fields in the data contract)
Behavior: <tap, long-press 500ms, loading blocks tap, keyboard/encoder>
Tokens: <bg, fg, border, radius, padding, motion>
Content rules: <length, casing, localized copy (en default, vi), longest string + Vietnamese diacritics stress case, locale number/unit format>
Accessibility: <hit area, contrast, focus order, label>
Edge cases: <long text, empty value, offline, error>
Platform notes: <web vs embedded>
Specimen: <link to screenshots of every modifier × state>
```

### 8.2 Example: Button (Widget)

```md
### Button  (BEM: button)

Layer: Widget
Purpose: primary/secondary action within an area.
Anatomy: button__label, button__icon (optional)
Modifiers: --primary | --secondary | --ghost | --danger ; --sm | --md | --lg
States: default / pressed / focused / disabled / loading (+ hover on web)
Behavior: feedback on touch down, action on release; loading keeps the same width
Tokens: component.button.bg = {accent}, .fg = {on-accent}, .radius = {radius.md}
Content: sentence case, max 2 lines; icon-only requires an a11y label
Accessibility: touch target ≥ 60px (7"), disabled still ≥ 3:1
```

### 8.3 Example: DeviceCard (Widget) and HvacPanel (Module)

- `device-card`: elements `__header`, `__icon`, `__control` (a toggle) or `__chevron` (interactive), `__title`, `__value`, `__unit`, `__status`; modifiers `--compact`, `--interactive`.
  A card is **either fully tappable or not at all**. Abnormal conditions only change `__status` / the icon, never the color of the whole card.
- `hvac-panel` (module): composes `device-card` + `slider` + `toggle`; data: current temperature, setpoint,
  fan mode (per the data contract, **identical on web and embedded**); has the §6.2 statechart.

### 8.4 Minimum list

The [production checklist](PRODUCTION.md) records the P0 LVGL baseline, 4.3-inch coverage gaps, and the remaining ports.
The [panel data contract](../design/contracts/panel-data.spec.md) supplies the composed panel with typed mock data and command outcomes.

Widgets (web specimen in `design/specimen/`; LVGL in `ui-embedded/` where noted; none reviewed on the board yet):
- [~] TranscriptBubble (RFC 023), Progress / Spinner / Skeleton (006), EmptyState (008), SegmentedControl (009), QrCode (021): Gate 2 approved 2026-12-17; LVGL ports approved, board review pending.
- [~] [Home-clock weather icons](../design/specimen/foundations.html#weather-icons). Nine Material Symbols Rounded glyphs, with a fixed LVGL icon face and a localized condition label. T5b, Gate 2 approved 2026-12-17; board review pending.
- [~] Button / IconButton: web specimen (2026-11-15); LVGL widget, simulator specimen and behaviour tests (2026-12-13); board review pending
- [~] Toggle: web specimen; LVGL widget, simulator specimen, behaviour tests and parity (2026-12-13); board review pending. Checkbox: web specimen (RFC 011, 2026-12-15), Gate 2 pending; Radio not needed yet (Nam)
- [~] Slider + Setpoint: web specimen; LVGL widgets, simulator specimens, behaviour tests and parity (2026-12-13); board review pending. Arc (270° gauge + dial): web specimen (RFC 017, 2026-12-15), Gate 2 pending. Stepper (a local number, not a device target): web specimen (RFC 012, 2026-12-15), Gate 2 pending
- [~] ListItem + List header: web specimen; LVGL widgets, simulator specimen, behaviour tests and parity (2026-12-13); board review pending. Status (warning / critical / info / offline) on the web, 2026-12-15; LVGL later (`lvgl.todo`)
- [~] DeviceCard: web specimen; LVGL widget, simulator specimens, behaviour tests and parity (2026-12-13); board review pending. StatTile: web specimen (RFC 015, 2026-12-15), Gate 2 pending. Sparkline: web specimen + StatTile trend slot (RFC 016, 2026-12-15), Gate 2 pending
- [~] Tabs / SegmentedControl: one SegmentedControl widget for both (RFC 009, 2026-12-15); Gate 2 approved 2026-12-17, including LVGL port
- [~] Input / Select: Input (text field) web specimen (RFC 013, 2026-12-15), Gate 2 pending; typed with the Keyboard (RFC 014: text layout + numeric keypad, 2026-12-15, Gate 2 pending) on the panel. Select = Picker widget (RFC 019, 2026-12-15), Gate 2 pending. Date: Calendar widget (month grid, single date or range; RFC 020, 2026-12-15), Gate 2 pending
- [~] Progress / Spinner / Skeleton: web specimens (RFC 006, 2026-12-15); Gate 2 approved 2026-12-17, including LVGL ports
- [~] Badge / StatusDot: web specimens (RFC 007), LVGL ports and simulator specimens at 7" and 4.3"; board and Gate 2 reviews pending

- [~] VideoCard and ChannelTile (RFCs 028, 029 and 033): web and LVGL, Gate 2 pending.
- [~] Chips and MediaAction (RFCs 031 and 032): web and LVGL with parity, Gate 2 pending.
- [~] CaroBoard (RFC 034): web and LVGL with parity, Gate 2 pending.

Modules / Patterns:
- [~] Player (RFC 030): YouTube and TV overlay with an ordered media adapter and pure JS/C statecharts. Gate 2 pending.
- [~] AppShell (status bar: time, Wi-Fi, alarms; navigation): StatusBar widget (RFC 004) and the AppShell module (RFC 005) as web specimens with a scenario test, 2026-12-15; Gate 2 pending. Navigation: NavRail widget (RFC 010, 2026-12-15, Gate 2), run by the AppShell module (`nav` option: alarm badge in step with the status bar, `navigate(id)`)
- [~] StatusBar / NavRail: LVGL widgets, behaviour tests, and native 7" and 4.3" simulator specimens with parity. LVGL AppShell integration follows in P4.
- [~] Dialog: web and LVGL specimens at 7" and 4.3" (RFC 001, Gate 2 pending). Sheet: web specimen (RFC 018, 2026-12-15); Gate 2 pending, LVGL when the firmware needs it
- [~] Banner + Toast: web and LVGL specimens at 7" and 4.3" (RFC 002, Gate 2 pending). AlarmDialog = Dialog with status critical (RFC 001)
- [~] AlarmCenter (alarm pattern: levels, latching, queue, priority, history): web module + specimen + scenario test (RFC 003, 2026-12-15); Gate 2 pending, LVGL after it
- [~] AlarmCenter, ConnectionState and AppShell: web and LVGL modules with scenario checks at 7" and 4.3" (RFCs 003 and 005, Gate 2 pending). OTA is a feature (§16.14), not started
- [~] Home: LVGL AppShell and read-only area overview with P1 transport and web parity at both panel sizes. Configuration loading, empty and retry views belong to Home until the shared widget ports.
- [~] IdleFace widget and Idle Display module (day clock, scheduled night clock, optional screen-off): web specimens at 7" and 4.3" + scenario test (RFC 022, 2026-12-15); Gate 2 pending
- [~] EmptyState / ErrorState: one widget, kinds empty / error / loading (RFC 008, 2026-12-15); Gate 2 approved 2026-12-17, including LVGL port
- [~] QrCode (support cases and product guides): web specimen (RFC 021, 2026-12-15), Gate 2 approved 2026-12-17, including LVGL port; encoder checked against lv_qrcode (`npm run test:qr`)
- [~] QuickSettings / ControlCenter · [T16 assistant navigation](../design/features/assistant-navigation.spec.md), Gate 2 approved
- [ ] Domain modules: <HvacPanel, RelayGroup, ...>

---

## 9. Event & alarm patterns

| Level | Form | Dismissed when | Sound/vibration |
|---|---|---|---|
| Info | Toast 3s | Auto-dismisses | No |
| Warning | Persistent banner at the top | The issue is resolved | Optional |
| Critical | Screen-blocking dialog + **requires acknowledgment** | User acknowledges | Yes (buzzer if available) |

- Every alarm: **icon + color + text** + timestamp; stored in the event history.
- Several alarms at once: sort by level → time; never stack dialogs.
- Connection state (Wi-Fi via ESP-Hosted can drop) is its own pattern: indicator in the status bar + affected modules switch to disabled.

---

## 10. Motion

### 10.1 Personality: **Snappy** (100–200ms, little spring) — suits control UIs and saves CPU.

### 10.2 Tokens

| Type | Duration | Easing (web) | LVGL path | Used for |
|---|---|---|---|---|
| Micro | 100ms | ease-out | `lv_anim_path_ease_out` | press, toggle |
| Enter | 200ms | cubic-bezier(.2,.8,.2,1) | `lv_anim_path_ease_out` | sheet, dialog |
| Exit | 150ms | cubic-bezier(.4,0,1,1) | `lv_anim_path_ease_in` | close, dismiss |
| Emphasis | 300ms | gentle spring | `lv_anim_path_overshoot` (sparingly) | screen transitions |
| Ambient | 1–2s loop | linear | `lv_anim_path_linear` | spinner |
| Dwell | 3s | – | – (an `lv_timer`) | how long an info toast stays (§9); not an animation |

- LVGL **has no physics spring** → map to path + duration as in the table above.
- Animate only position/opacity; avoid animating size/layout on embedded.
- Exit is 20–30% faster than enter; never let 2 animations compete for the same area.
- [ ] Measure real FPS on the board for 5 flows: open screen, switch tab, open sheet, toggle, alarm.

---

## 11. Naming conventions (adapted BEM)

### 11.1 Rules

1. **Block** is named by function (`device-card`), not by appearance (`blue-box`).
2. **Only one element level** (`card__title`, not `card__header__title`); need deeper → split into a widget.
3. **Modifier = static variant** chosen at design time (`--primary`, `--compact`, `--lg`).
4. **State is NOT in the name** (no `button--pressed`, `card--offline`); state is governed by §6.
5. **Modules** are named by domain (`hvac-panel`, `relay-group`, `alarm-center`).
6. **Every exported name carries the `nn` prefix** (§3.3). Specs and Figma use unprefixed names (`device-card`); generated/hand-written code always has the prefix.

### 11.2 Mapping table (one name, consistent everywhere)

| Part | Figma | Spec / token | Web | LVGL (C) |
|---|---|---|---|---|
| Block | `DeviceCard` | `device-card` | `.nn-device-card` / `NN.deviceCard()` | `nn_device_card_create()` |
| Element | `DeviceCard/Title` | `device-card__title` | `.nn-device-card__title` | `nn_device_card_title` (part pointer) |
| Modifier | property `Size=Compact` | `device-card--compact` | `.nn-device-card--compact` | `NN_DEVICE_CARD_SIZE_COMPACT` |
| State | property `State=Pressed` | (per §6) | `:active` / `[data-state]` / `aria-*` | `LV_STATE_PRESSED` |
| Focus ring | property `State=Focused` | `focused` | `:focus-visible` | `LV_STATE_FOCUS_KEY` (keypad / encoder focus only; a tap also sets `LV_STATE_FOCUSED`) |
| Busy | property `State=Loading` | `loading` / `pending` | `aria-busy="true"` | `nn_<block>_set_loading()` / `_set_pending()` |
| Token | variable `device-card/padding` | `component.device-card.padding` | `--nn-device-card-padding` | `NN_TK_DEVICE_CARD_PADDING` (compile time) / `nn_ui_tokens()->device_card_padding` (run time) |

---

## 12. Web vs Embedded: "Embedded-first, web enhanced in a controlled way"

**Strictly shared:** tokens (differing via modes), visual language (flat + 1px borders), icons, BEM names,
data model (OOUX), state model + statecharts, alarm patterns.

**Allowed to differ:**
- Web has **hover** and keyboard focus; embedded has no hover.
- Web has large screens → different layout/density (e.g. bento grid); embedded 4.3" uses lists or one card per page.
- Web may have smoother motion, but with **the same personality** (§10).

Goal: a user moving from the control panel to a laptop sees **the same product**, not a pixel-identical copy.

---

## 13. Embedded constraints (Hardware budget)

Status: [x] decided · [~] proposed, confirm on the board · [ ] open.

| Item | Value | Status |
|---|---|---|
| SoC / module | **ESP32-S31** (in-package PSRAM). Replaces the earlier ESP32-P4 + ESP32-C5 assumption (§19, 2026-12-13) | [x] |
| Display | **7" 1024×600 TFT, parallel RGB (TTL), RGB565** | [x] |
| Display interface | 16-bit RGB straight from the S31 LCD peripheral, frame buffer in PSRAM. ESP-IDF recommends PCLK < 40 MHz at 16 bit, so the panel refreshes at about 47–58 Hz depending on its minimum porches (estimate). Route every RGB signal to the S31's dedicated IO MUX LCD pins (ESP-IDF "RGB LCD" guide: higher pixel clocks are more robust there). Fallback if full-screen 60 fps is ever required: an external display controller with its own frame memory | [~] |
| Actual DPI | Common 7" 1024×600 glass, active area 154.21 × 85.92 mm: pixel 0.1506 × 0.1432 mm → **169 ppi horizontal, 177 ppi vertical**. Pixel aspect ≈ **1.052**: a d × d circle looks like a flat ellipse on the glass. Confirm with the chosen panel's datasheet (§18 Q9) | [~] |
| Touch | Capacitive, I2C controller; gloves not assessed | [~] |
| Physical input | **None for the UI: touch only** (§18 Q2, 2026-12-15) | [x] |
| Environment | <indoor / outdoor / dark control room> → decides default dark/light | [ ] |
| Flash for UI (fonts + icons + images) | <MB>; fonts: one converted face per entry in `npm run sim`'s `fonts.json` (§13.1) | [ ] |
| PSRAM for frame buffer | 1.2 MB per RGB565 frame buffer; Espressif's reference configuration for this panel size uses about 3.7 MB. Choose an S31 part with ≥ 16 MB PSRAM | [~] |
| Target FPS | Espressif's LVGL benchmark, S31 + 1024×600 RGB panel: **43 fps RGB565**, 34 fps RGB888 → use RGB565. Budget: 0 frames at rest, animate small regions, no continuous full-screen animation. Measure every widget and transition on the board | [~] |
| Vietnamese font | Glyph subset fixed: 240 glyphs (Basic Latin, all 134 precomposed Vietnamese letters, 11 symbols; `tools/fonts/glyphs.mjs`), only the faces the code asks for (§13.1). Font family open (§18 Q5). **For now the panel uses LVGL's built-in Montserrat, English only** (no Vietnamese glyphs) | [~] |
| LVGL version / ESP-IDF version | LVGL 9.6.0 (simulator pin; `idf_component.yml` ^9.6.0) / ESP-IDF 6.1, where `esp32s31` is still a preview target (`idf.py --preview set-target esp32s31`). `ui-embedded` compiles and links for it (2026-12-13); not yet run on a board | [~] |

Consequences carried into the tokens and code (Stage 2, §16.8):
- **Touch size per axis.** On this glass 48 px is 7.2 mm wide but **6.9 mm tall**, below the 7 mm minimum in §5; 60 px is 9.0 × 8.6 mm. Still open (§18 Q10).
- **Round and square shapes.** Done: the mode token `display.pixel-aspect` (1.052 on `embedded-7in`, provisional until §18 Q9; 1 on the web) and `nn_square_width()` in C. A shape that must look square or round is drawn `round(h / pixel-aspect)` px wide by h px tall; text and lines stay in native pixels. Used by Button (icon-only and minimum width); Toggle thumb, status dot and radio follow with their LVGL code.
- **Opaque, pre-blended state colors on embedded.** Done in code: LVGL styles blend the state layer into one opaque color when they are built (`nn_color_over`), so no alpha layer is drawn per frame. No extra tokens: the audit composites the same way (§19).
- **RGB565.** The contrast audit also checks every pair as the panel shows it: 5-6-5 bits, with either wiring of a 24-bit panel's unused low data lines (to the channel's top bits, or to ground, which caps white at 248, 252, 248). All pairs pass both ways (`build/audit.md`).

### 13.1 Fonts on the panel

LVGL draws pre-converted bitmap fonts: one C file per size × weight, holding only the glyphs it needs. Every face costs
flash, so the set is derived, not guessed:

- **Glyphs:** `tools/fonts/glyphs.mjs` is the single list: Basic Latin, all 134 precomposed Vietnamese letters (device
  and room names come from users, not only from our copy) and the symbols UI copy uses. `node tools/fonts/glyphs.mjs`
  prints it as lv_font_conv ranges. `npm run lint` (rule `glyphs`) fails when UI copy uses a character outside the
  list, or Vietnamese that is decomposed (NFD): the panel font has no combining marks, so copy must be NFC.
- **Faces:** `npm run sim` records every role × size × weight the LVGL code asks for and writes
  `ui-embedded/sim/out/fonts.json`. Convert exactly those, e.g. for Button + specimen today: text 16/500, 20/400,
  20/600, 24/600 and icons 20, 24, 28 at `icon.weight`.
- **Convert** (once the font is chosen, §18 Q5; one font file per weight):
  `npx lv_font_conv --font <Family-SemiBold.ttf> --size 20 --bpp 4 --format lvgl -r <ranges> --lv-font-name nn_font_text_20_600 -o nn_font_text_20_600.c`,
  then register a resolver with `nn_ui_set_font_resolver()` that maps (role, size, weight) to the converted fonts and
  falls back to `nn_ui_builtin_font()`.
- **Text that people wrote** (video titles, channel and programme names) can be Vietnamese in an English UI. Until the
  product font exists, take its font from `nn_content_font(size, weight)`. It takes every letter from one
  face of Montserrat Medium that ships with the component (16, 18, 20, 22 or 28 px, the largest that is not larger than
  the style), so plain and accented letters have one size, weight and baseline. The host font only adds LVGL symbols.

---

### 13.2 Second target: 4.3" 800×480 (mode `embedded-4in3`)

Added 2026-12-15 (§16.15) for a 4.3" development board that shares the S31. Same rules as the 7"; only the budget differs.

| Item | Value | Status |
|---|---|---|
| Display | 4.3" 800×480 TFT, 16-bit parallel RGB (RGB565), on a subboard over the main board | [x] |
| Actual DPI | Common 4.3" 800×480 glass, active area about 95.0 × 53.9 mm: **214 ppi horizontal, 226 ppi vertical**, pixel aspect ≈ **1.059**. Confirm with the panel's datasheet | [~] |
| Touch | Capacitive, I2C controller | [~] |
| Physical input | Four keys on one ADC input (play, set, volume down, volume up); **not used by the UI**: touch only (§18 Q2) | [x] |
| Frame buffer | 750 KB per RGB565 frame (62% of the 7"); 16 MB PSRAM on the module | [x] |
| Mode values | `tokens/modes/embedded-4in3.json`: hit area and control sm 64 px (7.2 × 7.6 mm), md 72, lg 80; body text 22 px; status bar 64 px tall (13% of the screen, against 8% on the 7") | [~] |

Consequences:
- Touch targets keep their size in millimetres, so a 4.3" screen holds far less than a 7" one (480 px tall ≈ 7.5 control
  heights). Screens put fewer things side by side and scroll more; each screen spec records it in its *Platform notes*.
- Every specimen is audited in this mode too (`npm run test:browser`: 3 platforms). The LVGL tables are generated;
  the simulator still runs the 7" screens only.

## 14. Repo structure

```
design/
  DESIGN.md                ← condensed version of this playbook
  decisions/               ← ADRs / detailed decision log
  requests/                ← brief per request: <YYYY-MM-DD>-<slug>.md (§16.18)
  rfcs/                    ← RFCs for new widgets / patterns or breaking changes
  features/                ← <feature>.spec.md: flow, data contract, statechart
  screens/                 ← <screen>.spec.md + <screen>.html (compose widgets only, layout CSS only)
  specimen/                ← specimen page per layer/widget (exists)
    components/            ← <widget>.css (BEM nn-, var(--nn-…) only) + widgets.js (NN.* factories)
tokens/                    ← source of truth (§4)
  primitive.json  base.json  semantic/  component/  modes/  CHANGELOG.md
build/                     ← GENERATED, do not hand-edit: web/tokens.css|js, embedded/nn_theme*.h (macros),
                             embedded/nn_tokens.h + nn_tokens_<theme>_<panel>.c (run-time tables), audit.md
icons/
  src/*.svg   build/        ← generated for web + LVGL
tools/
  tokens-build/build.mjs   ← dependency-free build (DTCG → CSS/JS/LVGL + audit); may move to Style Dictionary later
  design-lint/lint.mjs     ← static design lint (§15.1)
  design-lint/browser-audit.mjs ← geometry audit of every specimen via DS.audit() (§15.1)
  sim/sim.mjs              ← builds and runs the PC simulator with the installed CMake + compiler (`npm run sim`)
  sim/parity.mjs           ← web ↔ LVGL parity of the cases the simulator measured (`npm run test:parity`, §15.2)
  fonts/glyphs.mjs         ← the embedded font's glyph subset (§13.1)
ui-embedded/               ← LVGL 9 (exists for Button, Toggle, Slider, Setpoint, List, DeviceCard); an ESP-IDF component (CMakeLists.txt + idf_component.yml)
  core/nn_ui.c|h           ← runtime: active token table, run-time theme switch, fonts, pre-blended state colors,
                             CSS line boxes (nn_line_box), the shared spinner, numbers with the locale's decimal mark
  core/nn_audit.c|h        ← geometry audit of an LVGL tree: hit area, overlap, containment, overflow (§15.1)
  widgets/<name>/          nn_<name>.c  nn_<name>.h (the contract stays design/specimen/components/<name>.spec.json)
  modules/<name>/          nn_<name>.c  nn_<name>.h  <name>.spec.md (with statechart)
  screens/
  mock/                    ← fake device data for demo/PoC
  specimen/                ← one screen per widget: every modifier × state at the panel's real size
    nn_specimen_kit.c|h    ← shared page parts: header + theme switch, sections, forced states, simulated device
                             command (ack / error / timeout, same timing as NN.command() on the web)
  sim/                     ← PC simulator: headless PNG renders + behaviour tests; a window on Windows
    sim_parity.c           ← the parity cases of every widget with LVGL code (§15.2)
ui-web/
  tokens.css  components/  (same BEM names)
```

---

## 15. Quality: automated audit & Definition of Done

### 15.1 Audit rules (design-lint, runs in CI)

`[x]` = enforced automatically. Commands: `npm run check` (token build + contrast + static lint), `npm run test:browser`
(geometry audit of every specimen in 2 themes x 2 platforms x 2 locales), `npm run verify` (both). CI: `.github/workflows/check.yml`.

- [x] No raw hex / px / ms / em in widget CSS; in LVGL C (`ui-embedded/`) no hex colors, `lv_color_hex(literal)`, or number literals in size/style setters and animation times (`lint: raw-value`). Web-app code is not covered yet.
- [x] LVGL widget headers export only `nn_<block>_*` names; a spec with `lvgl.source` matches the C code: create function, one enumerator per modifier, a hook per state (`lint: naming`, `lint: spec`)
- [x] LVGL widget behaviour (taps, loading and pending block activation, a toggle set from code sends no change and does not slide before its first draw, slider drag / snap / clamp / keys and one commit on release, setpoint debounce (one commit 600 ms after the last tap), bounds and error cleared by the next tap, list rows (one tap target, static rows pass taps through, dividers follow deletes and moves, centered content, capitals incl. Vietnamese), device cards (the desired state at once and one change event per tap, none for a revert from code, a failed command critical through status updates until the next command, pending locks the toggle, offline disables it, status and value wrap, the same header height with or without a control), pre-blended pressed colors, disabled, run-time theme switch, hit area, ellipsis, number format) is tested headless with a scripted finger (`npm run sim`: `ui-embedded/sim/test_widgets.c`)
- [x] **Geometry audit on LVGL** (`ui-embedded/core/nn_audit`): every specimen screen, both themes, is checked for hit area (size + extended click area ≥ `hit-area.min`), overlapping touch areas, containment (parts inside the content box) and overflow (nothing, focus ring included, past an ancestor that clips it, or past the redraw area an overflow-visible ancestor reports with `LV_EVENT_REFR_EXT_DRAW_SIZE`). Runs in `npm run sim`; the same call runs on the board
- [x] **Web ↔ LVGL parity** (`npm run test:parity`): the same cases of every widget with LVGL code (Button, Toggle, Slider, Setpoint, List, DeviceCard) rendered on both platforms match per part (BEM element) in position, size (widths, and x positions that follow text, excepted), radius, border and focus ring, and within one RGB565 step in the colors at sample points (fill, edge, ring, thumb, halo, normal band, state layer, divider, status dot) and of text (faded layers included)
- [x] Every `var(--nn-*)` in `design/` exists in the built tokens (`lint: token-ref`)
- [x] BEM with the `nn-` prefix; no state words in class names (`lint: naming`)
- [ ] Radius only from the §5 scale; check the concentric radius rule
- [x] Touch targets ≥ the mode's threshold (`test:browser: hit-area`)
- [x] Text/background color pairs meet AA, as specified and as the RGB565 panel shows them (automated in `build.mjs`; `npm run tokens:check` exits with an error on failure)
- [x] UI copy only uses characters the embedded font subset has, and Vietnamese is precomposed (NFC) (`lint: glyphs`, §13.1)
- [x] Every widget has a `<block>.spec.json` that matches its CSS, tokens, factory and specimen (`lint: spec`)
- [ ] Every device-control module has a statechart
- [x] **No overflow**: the visible part of a control stays inside its container's padding box; only the extra touch area (hit-area − visible size) may extend into the padding. The overflow amount is computed from tokens, never hard-coded. *(Learned from the 2026-11-15 bug: toggle overflowed the device-card border.)* (`test:browser: containment`)
- [x] **No line-height bump**: smaller inline text (units, badges) must not increase the height of its line (`line-height: 1`). *(Bug 2026-11-15: value rows misaligned between cards with/without a unit; the audit then found the same bug in Setpoint.)* (`test:browser: line-box`)
- [x] Docs and code are English; Vietnamese only in locale catalogs (`lint: english`)
- [x] **Contrast is audited as composited**: pressed state layers under text, disabled content on the surface it sits on, status colors used as text at 4.5:1, indicators against their real neighbour (`AUDIT` in `build.mjs`). A new color role used as text or as an indicator gets an audit pair in the same commit.
- [x] A widget's CSS never uses another widget's component tokens (`lint: layering`); hover / pressed / focused each have a forced `[data-state]` hook (`lint: spec`)
- [x] Every theme file and every platform mode file define the same token names; no two tokens export under the same name (`build.mjs`)
- [ ] **Screens are layout only**: CSS in `screens/` may only use grid/flex/gap/area sizes via tokens; no colors, borders, radii or custom states.
- [ ] **All screen states**: every screen has loading / empty / error / offline (+ long-running operation if any)
- [ ] **Longest localized string** (Vietnamese stress cases: diacritics, longest strings) does not break the layout (truncate with "…" or wrap per spec); numbers/units are formatted per locale, with no hard-coded decimal separators

### 15.2 Visual regression

- Specimen runs on the PC simulator → screenshot → compare against approved baseline → report differences.
  Done so far: `npm run sim` renders every embedded specimen to `ui-embedded/sim/out/*.png`, deterministically
  (simulated time, RGB565 like the panel); CI keeps them as the `lvgl-specimens` artifact. Stored baselines are not
  kept: renders are not guaranteed bit-identical across compilers, so a baseline diff would flake.
- Instead, **parity between the platforms** is the regression check: `npm run test:parity` renders the cases the
  simulator measured (`out/parity-<widget>-<theme>.json`, cases in `ui-embedded/sim/sim_parity.c`) with the web
  factory and compares geometry and pixel colors after RGB565 quantization, allowing one RGB565 step per channel
  (LVGL blends some layers, e.g. `opa_layered`, already in RGB565). Text button widths wait for a shared font
  (§18 Q5). Known accepted difference: a pressed ghost button tints its 1 px transparent border on LVGL (LVGL has no
  background clip), the web tints only inside it.
  A widget joins by adding its cases to `sim_parity.c` and an adapter (factory + BEM part selectors) to
  `tools/sim/parity.mjs`; a widget that fills its container's width (Slider, Setpoint, List, DeviceCard) is marked `stretch` and gets
  the simulator's width. Pseudo-elements (the slider's halo, spinners) are not parts: color samples cover them.
- Web: same approach with Playwright.

### 15.2.1 On the board

The board run is the last gate of a widget (§15.3 step 5). With the specimen app flashed:
1. **Audit:** after the screen is built, call `nn_audit(lv_screen_active(), report, NULL)` and log each problem
   (debug builds); expect none, as in the simulator.
2. **Frame rate:** enable `CONFIG_LV_USE_SYSMON` and `CONFIG_LV_USE_PERF_MONITOR` in menuconfig; note the FPS and
   CPU while pressing, while a spinner turns and while switching theme (§13 budget: 0 frames at rest).
3. **Look:** photograph the panel next to the simulator PNG of the same specimen and theme; check colors, the
   pressed tint, the focus ring, round and square shapes (`display.pixel-aspect`) and text sharpness.
4. **Touch:** tap the smallest control at its edges with a finger; record misses (§18 Q10).

### 15.3 Definition of Done for a widget/module

1. Complete spec per the §8.1 template
2. Code uses tokens only
3. In the specimen with **every modifier × every state**
4. Audit green, visual regression approved
5. Reviewed on the **real board** (color, touch, FPS)
6. Designer approval + changelog entry

---

## 16. Design team (people + AI agents)

### 16.1 Human roles

| Role | Responsibilities | PoC phase |
|---|---|---|
| **Design lead** | Guards the philosophy, final approval, owns tokens + playbook | Nam / lead designer |
| **Product designer** | Flows, screens, Figma, specs | 1 person (may double as design lead) |
| **Design engineer (embedded UI)** | LVGL widgets/modules, token pipeline, specimen | 1 embedded dev |
| **Web UI dev** | Web components with the same BEM names | when web work starts |
| **QA / reviewer** | Tests on the real board, approves visual regression | part-time |

### 16.2 AI agents

| Agent | Owns | Output | Reviewer |
|---|---|---|---|
| Token agent | `tokens/`, `tools/tokens-build/` | tokens + `nn_theme.h` + `tokens.css` | Design lead |
| Icon agent | `icons/` | SVGs per the rules, web + LVGL builds, preview page | Designer |
| Widget agent | `ui-embedded/widgets/`, `ui-web/components/` | spec + code + specimen | Design engineer |
| Module agent | `ui-embedded/modules/` | spec + statechart + code + mock | Design engineer |
| Audit agent | `tools/design-lint/` | violation report, image diffs | Design lead |

Rules for agents:
- Each agent **only edits its own directories**; token/data contract changes must go through the design lead.
- Agents read the specs in the repo (docs-as-code); they do not guess from images when a spec exists.
- Pin versions (LVGL, ESP-IDF) in the agent definition to avoid invented APIs.
- Skills that may be used (re-check against the installed version): `ecc:design-system`, `make-interfaces-feel-better`, `accessibility`.

### 16.3 RACI

| Activity | Design lead | Designer | Design engineer | Agent |
|---|---|---|---|---|
| Philosophy / playbook | A/R | C | C | — |
| Tokens | A | R | C | R (code generation) |
| Icons | A | R | C | R (build) |
| Widget/module spec | A | R | C | support |
| Implement | C | C | A | R |
| Audit / visual regression | A | C | R | R |
| Review on real board | A | R | R | — |

R = responsible (does the work), A = accountable (final say), C = consulted.

### 16.4 Workflow for one widget/module

Summary (details per request type in §16.6–§16.19):

```
Short RFC (what is needed, why) → design lead approves
→ designer: Figma + spec.md (BEM, states, tokens)
→ agent/dev: tokens + CSS + specimen (+ statechart if it is a module)
→ strict build + audit + visual regression
→ review on the real board
→ design lead approves → merge → changelog
```

### 16.5 Cadence

- **Daily, 15 minutes:** simulator next to Figma, note deviations.
- **Weekly:** review on the real board; update the decision log.
- **Every token / name / data contract change:** via PR reviewed by the design lead.

### 16.6 Intake & request classification (mandatory, do this first)

Every request goes through **one entry point**: create `design/requests/<YYYY-MM-DD>-<slug>.md` using the brief template in §16.18.
The first step is always **classification**: the type determines the workflow, the number of review gates and the version bump.

| Type | Example | Workflow | Review gates | Version |
|---|---|---|---|---|
| **A. Design bug fix** | Toggle overflows the card, misaligned value row | §16.7 | 1 (after fix) | patch |
| **B. Token change** | Change the accent color, increase body font size | §16.8 | 1 | patch / minor / major |
| **C. Add icon** | "Air purifier" icon | §16.9 | 1 | minor |
| **D. Modify existing widget** | Add size `xl` to Button, add a state | §16.10 | 2 | minor (breaking = major) |
| **E. New widget** | ProgressBar, Dialog, RadioList | §16.11 | 2 | minor |
| **F. New pattern / module** | Toast/Banner/Alarm, ConnectionState | §16.12 | 2 (+3 if it touches devices) | minor |
| **G. New screen** | Settings screen | §16.13 | 1 → 2 → 3 | minor |
| **H. New feature** | On/off schedules, OTA firmware update | §16.14 | 1 → 2 → 3 → 4 | minor |
| **I. New platform / mode** | 4.3" 480×272 display, mobile web | §16.15 | 2 + 3 | minor |
| **J. Removal / deprecation** | Drop `button--ghost` | §16.16 | 1 | major |

**5 classification questions** (answer them in the brief):

1. Does it change **token values or names**? → if yes, B; renaming/removing also adds J.
2. Does it need a **widget that does not exist yet**? → do E/F **first**; never improvise one inside a screen.
3. Does it change **device data / the backend contract**? → it is H; tech lead/firmware/backend must be involved from gate 1.
4. How **many screens / platforms** are affected? → ≥ 2 requires an impact analysis.
5. Is there **safety risk / irreversibility** (device control, reset, OTA, data deletion)? → statechart + confirmation dialog + approval by the design lead **and** the tech lead are mandatory.

**Size** (record in the brief for planning):

| Size | Time | Approach |
|---|---|---|
| S | ≤ 2 hours | One PR, one gate |
| M | ≤ 2 days | Full workflow for the type |
| L | > 2 days | Split into batches; independent batches go to several agents in parallel |

A request is often a **combination of types** (e.g. Settings screen = G + 4×E + 1×F). Always work **bottom-up**: B/C → D/E → F → G → H.

### 16.7 A. Design bug fix

1. **Reproduce**: screenshot + theme + platform + frame size + page/screen.
2. **Find the root cause**, don't patch the symptom. Ask: wrong token? wrong layout formula? missing rule?
   *Real example:* the toggle overflowed the card because of a hard-coded 16px negative margin, while the horizontal touch area had **no slack**. The correct fix is to compute the overflow from tokens `(hit-area − width) / 2`, not to change 16 to 8.
3. **Fix at the lowest layer that has the bug**: token > widget CSS > screen layout.
4. **Re-measure with a script** everywhere the widget is used (specimen + screens + 7" frame), across both themes × platforms.
5. **Turn the bug into a rule**: if it can recur, add it to §15.1 (and to the automated audit when possible).
6. Changelog (patch). Record the "root cause" in one line.

### 16.8 B. Token change

1. **Pick the right tier**, change the **narrowest** tier that achieves the goal:

   | Want to | Change in |
   |---|---|
   | Change the brand color | primitive |
   | Change a role (e.g. accent uses a different blue) | semantic (`semantic/<theme>.json`) |
   | Change only one widget | component (`component/<widget>.json`) |
   | Change only one platform | mode (`modes/<platform>.json`) |

2. `npm run tokens:check`: the contrast audit **must pass**. If it fails, adjust again; do not lower the threshold.
3. **Impact analysis**: search for the variable names (`--nn-x-y`, `NN_TK_X_Y`) in `design/` and the LVGL code; open every affected specimen in both themes × platforms.
4. **Compare before/after images** (visual regression).
5. **Version**: value change = patch; new token = minor; rename/remove = major with an old → new name table.
6. Update Figma Variables to match (the repo is the source, §4.4).

Rule: **do not add a token for a single use** in one screen. Use an existing token, or explain in the PR why a new token is needed.

### 16.9 C. Add icon

1. Look in **Material Symbols** first, in the chosen style and parameter set (§7).
2. If it's not there, **draw it on the 24 grid** + keylines, same weight/grade; both outline and filled versions are required.
3. Name it `<category>/<name>`; add it to the foundations page (Icons section).
4. **View it at real sizes** 24/32/40 on the board: thin strokes get lost on low-DPI displays.
5. Build LVGL bitmap/font **only for sizes actually used** (flash budget §13).

### 16.10 D. Modify existing widget

1. **Short RFC** (template §16.18): what changes, why, who needs it, **is it breaking**.
2. **List where the widget is used** (screens, modules, specimen).
3. Update in order: spec → tokens → CSS → `widgets.js` → specimen (add rows/columns to the matrix) → LVGL.
4. **Keep the old behavior by default**: new modifiers/props must not change the look where it is already used. Breaking = major + migration guide.
5. Gate 2 (specimen review) → update affected screens → compare images.

### 16.11 E. New widget

**Check first: is a new widget really needed?**

- Can it be composed from existing widgets? (RadioList = List + ListItem + radio icon)
- Is it just a **modifier** of an existing widget? (icon-only = `button--icon`, not a new widget)
- Is it used in **≥ 2 places**? If only 1, keep it at the screen/module level first; promote it to a widget when a second use appears.

**Steps:**

1. **RFC** (template §16.18): purpose, BEM anatomy, modifiers, states, behavior, a11y, platform notes, why existing ones don't fit.
2. **References**: see how ISA-101 / Siemens iX / Material 3 / HIG solve it (per §2).
3. **Tokens** `tokens/component/<widget>.json`: reference semantic/mode tokens only. Sizes that differ per platform → add to `modes/*.json` (both files, same names).
4. **CSS** `specimen/components/<widget>.css`: BEM, `var(--…)` only, no state in class names.
5. **Factory** in `widgets.js`: DOM + behavior only; the widget does not know about devices.
6. **Specimen** `<widget>.html`:
   - Matrix of **every modifier × every state**, in both themes × platforms.
   - Edge cases (long text, empty, boundary values).
   - Token table (`DS.tokenTable`).
   - 7" frame if it helps show context.
   - Add to `PAGES` in `specimen.js` + `index.html`.
7. **Audit**: `npm run tokens:check`; new status indicator colors → add the pair to `AUDIT` in `build.mjs`; measure no-overflow + touch targets with a script.
8. **AI self-review** against the §16.17 checklist → **Gate 2**.
9. LVGL widget + LVGL specimen → board.
10. Update playbook §8.4, the widget table in the README, changelog (minor).

### 16.12 F. New pattern / module

*Pattern* = how a recurring situation is handled (alarms, offline, empty, loading).
*Module* = widgets + device data + statechart (e.g. HvacPanel).

1. **Statechart first**: every state, transition, timeout, error, offline. Draw it as text in the spec.
2. **Data**: which fields, where from (data contract), **who is the source of truth** (desired vs reported, §6.2).
3. **Priority rules**: what happens with several events at once (e.g. critical blocks the screen, warnings queue).
4. **Compose existing widgets only**; anything missing → do E first.
5. The specimen has **buttons to simulate each statechart branch** (like the device-card page: success / error / timeout / offline).
6. **Test behavior with a script**: each branch produces the correct UI (state, text, controls locked/unlocked).
7. Gate 2; add Gate 3 if it controls real devices.

### 16.13 G. New screen (7 steps, 3 gates)

```
1 Brief → 2 Have/missing analysis → 3 Screen spec ──► GATE 1
→ 4 Build missing widgets/patterns (E/F) ──► GATE 2
→ 5 Compose screen (specimen + 7" frame) → 6 LVGL + board ──► GATE 3
→ 7 Done
```

1. **Brief** (template §16.18): who uses it, purpose, sections, constraints.
2. **Have / missing analysis**: table "part of screen → widget needed → exists / missing".
   *Settings example:* List, ListItem, Slider, danger Button exist; missing RadioList (language), Sheet + Input + on-screen keyboard (Wi-Fi), ProgressBar (firmware), critical Dialog (reset), ConnectionState.
3. **Screen spec** `design/screens/<screen>.spec.md` (template §16.18):
   - Screen level per ISA-101 (1 overview / 2 area / 3 detail / 4 diagnostics).
   - Structure, navigation, data, **screen states**, statecharts for long flows, safety rules.
   - **GATE 1**: changes are cheapest here.
4. **Missing widgets/patterns**: per §16.11 / §16.12, can be assigned in parallel. **GATE 2** for each one.
5. **Compose the screen** `design/screens/<screen>.html`:
   - Compose existing widgets only; CSS is layout only, via tokens (§15.1).
   - Mock data + **buttons to simulate every screen state** (loading / empty / error / offline / long-running operation).
   - View in the 7" frame at 1x and in the web version (if web also needs this screen).
   - AI self-review (§16.17).
6. **LVGL**: build on the PC simulator, put screenshots next to the specimen to compare, then flash the board: real colors, touch, FPS, on-screen keyboard. **GATE 3**.
7. **Done** per §15.3 + changelog + decision log.

Hard rules for screens:

- **No improvised widgets, colors or px.** If something is missing, go back to step 4.
- **One touch target per row/card** (§8.3).
- **Dangerous actions always go through a critical Dialog** (reset, delete, system shutdown).
- **Long-running operations lock other actions** and show progress (e.g. while updating firmware, lock back/power).

### 16.14 H. New feature

*Feature* = several screens + new data + usually touches firmware/backend. Example: **on/off schedules for devices**.

1. **Feature brief**: user problem, main scenarios (Given / When / Then), **measurable acceptance criteria**.
2. **Short discovery** (condensed Double Diamond): who, where, when (dark control room? gloves? outdoors?) → settle the problem.
3. **Overall flow**: diagram of screens + navigation + entry/exit points (where the feature is opened from, where it exits to).
4. **Data contract, decided BEFORE detailed design**:
   - New fields, MQTT topics/schema, APIs, units, limits.
   - Owner: tech lead; firmware + backend confirm.
5. **Feature statechart** (e.g. schedule: draft → saved → syncing → running | conflict | error).
6. **Decompose** into B/C/E/F/G, plan in batches; independent batches run in parallel.
7. **Clickable prototype across screens** with mock data (HTML), running through every Given/When/Then scenario.
8. **GATE 4: demo to the product owner / customer** → only then build LVGL + connect the real backend.
9. **Done**: every screen Done + acceptance scenarios run on the board (real or simulated data).

### 16.15 I. New platform / mode (e.g. 4.3" 480×272 display)

1. Fill in the **hardware budget** (§13) for the new platform: resolution, actual DPI, touch, physical input.
2. Create `tokens/modes/<platform>.json` with **the same token names** as the existing modes; recompute sizes in mm (formula in §5). **Touch targets must not shrink.**
3. Add the platform to `PLATFORMS` in `build.mjs` → the new LVGL header is generated automatically; add a label to the `specimen.js` toolbar.
4. **Run every specimen in the new mode** → list broken widgets/screens → fix per A/D.
5. Screen layouts may differ (4.3": a list or one card per page instead of a grid) → record in the *Platform notes* of each screen spec.
6. Board test (Gate 3).

### 16.16 J. Removal / deprecation

1. Mark as **deprecated** in the spec + specimen (label) + changelog, naming the replacement.
2. Find and migrate every usage to the replacement.
3. Remove it entirely in the next **major version**; build/audit clean, no remaining references.

### 16.17 Review gates & self-review before a gate

| Gate | What is reviewed | Reviewer | Key questions |
|---|---|---|---|
| **1. Spec** | brief + screen/feature spec | Design lead (+ tech lead if data/safety is involved) | Right problem? All states? Safe? |
| **2. Specimen** | widget/pattern on the specimen page | Design lead + design engineer | Follows §5–§11? Every modifier × state? |
| **3. Board** | screen/widget on the real device | Design lead + QA | Color, touch, FPS, readable at real distance? |
| **4. Demo** | feature runs through all scenarios | Product owner / customer | Solves the right problem? Meets acceptance criteria? |

**AI self-review before every gate** (attach results to the PR / message):

- [ ] `npm run tokens:check` passes (contrast OK)
- [ ] No hex / px in `specimen/components/*.css` and `screens/*` (grep)
- [ ] Every modifier × state is in the specimen, checked in both themes × platforms
- [ ] No overflow, touch targets ≥ threshold, no line-height bump (measured with a script)
- [ ] No errors in the browser console
- [ ] Every statechart branch can be simulated and produces the correct UI
- [ ] Longest localized string (incl. Vietnamese stress cases) does not break the layout; numbers/units formatted per locale
- [ ] Spec, README (widget table), playbook (§8.4, decision log) updated

### 16.18 Document templates

**Brief** (`design/requests/<YYYY-MM-DD>-<slug>.md`):

```md
# <Request name>
Requested by: <who>        Date: <YYYY-MM-DD>
Type: <A–J, may be several>   Size: <S/M/L>
Problem / purpose: <1–3 sentences>
Who uses it, where: <role, environment: dark room, gloves, outdoors...>
Scope: <parts that are needed>
Out of scope: <what will NOT be done this time>
Constraints / safety: <confirmation, action lock, value limits...>
Data: <fields needed, available yet?>
Platform: <embedded-7in / web / both>
Done criteria: <measurable>
5 classification questions (§16.6): 1.<> 2.<> 3.<> 4.<> 5.<>
```

**Widget / pattern RFC** (`design/rfcs/<NNN>-<name>.md`):

```md
# RFC <NNN>: <Widget/Pattern>
Status: draft | approved | rejected      Type: E (new) | D (modify) | F (pattern)
Problem: <why it is needed>
Why not use an existing one: <...>
Where it is used (≥ 2 places): <...>
Anatomy (BEM): <block>, <block>__<element>...
Modifiers: <--a | --b>          States: <per §6.1 + custom if any>
Behavior: <touch, drag, keys, timeout...>
New tokens: <component/... ; mode/... if platform-specific>
A11y: <role, label, touch target, contrast>
Platform notes: <web vs embedded; how LVGL does it>
Breaking change: <no / yes → migration plan>
References: <ISA-101 / iX / M3 / HIG...>
```

**Screen spec** (`design/screens/<screen>.spec.md`):

```md
# Screen: <Name>
ISA-101 level: <1 overview | 2 area | 3 detail | 4 diagnostics>     Platform: <...>
Purpose: <1 sentence>
Structure: <AppShell › area › module/widget...>
Navigation: <entered from → exits to; child sheets/dialogs>
Data: <field → source (data contract); desired/reported>
Screen states: loading | empty | error | offline | <long-running operation>
Long-flow statechart: <e.g. FW: idle → downloading(%) → verifying → installing → rebooting | failed>
Safety rules: <confirmation dialog, action lock...>
Widgets used: <list, mark which are new>
Content: <labels (en default + vi), longest string (vi stress case), units, number format per locale (Intl.NumberFormat / firmware equivalent)>
Platform notes: <7" vs 4.3" vs web>
Done criteria: <...>
```

**Feature spec** (`design/features/<feature>.spec.md`):

```md
# Feature: <Name>
User problem: <...>
Scenarios (Given / When / Then):
  1. Given <...> When <...> Then <...>
Acceptance criteria: <measurable>
Flow: <screen A → screen B → ...; entry/exit points>
Data contract: <topic/API, fields, types, units, limits>   Owner: <tech lead>
Feature statechart: <...>
Decomposition: B <...> | E <...> | F <...> | G <...>
Batch plan: <batch 1 in parallel: ...; batch 2: ...>
Risks: <...>
```

### 16.19 Assigning work to AI (sample prompts)

| Type | Prompt |
|---|---|
| A | "Fix bug: <description + image>. Per §16.7: find the root cause, fix at the lowest layer, re-measure everywhere it is used, propose an audit rule." |
| B | "Change <token> to <value> per §16.8. Report impact + audit results before committing." |
| C | "Add icon <name> per §16.9, with outline + filled." |
| D | "Modify widget <x>: <change>. Per §16.10, write a short RFC first, stop at gate 2." |
| E | "Build widget <x> per §16.11. First check whether a new widget is needed. Stop at gate 2." |
| F | "Build pattern <x> per §16.12, statechart first, with buttons simulating every branch." |
| G | "Build screen <x> containing <...>, constraints <...>, per §16.13. Stop at gate 1 (spec) for my review." |
| H | "Feature <x>: <problem + scenarios>. Per §16.14, produce brief + flow + data contract, stop at gate 1." |
| I | "Add platform <x> (<resolution>, <size>) per §16.15, report the list of broken widgets." |
| J | "Deprecate <x>, replace with <y>, per §16.16." |

General principles when assigning work:

- Always state the **type** and **which gate to stop at**: AI never passes a gate without human approval.
- Give **specific** feedback: point to the spot, the number, a reference image. Never "make it nicer", "make it classier".
- **One screen or one small batch** at a time. Never assign "build the whole app".

---

## 17. PoC roadmap (2 weeks)

| Day | Work | Output |
|---|---|---|
| 1 | Decide §13 (display, input, environment) + positioning §1.1 | Hardware budget, decision log |
| 2–3 | Tokens + pipeline + specimen on the simulator | `tokens/`, `nn_theme.h`, specimen |
| 2–4 | 20 icons (in parallel) | `icons/` + preview |
| 4–7 | State model + 5 core widgets: Button, Toggle, Slider, ListItem, DeviceCard | spec + code + specimen |
| 8–9 | Patterns: AppShell, ConnectionState, Toast/Banner/AlarmDialog, pending | modules + statecharts |
| 10–12 | 3–4 demo screens + mock data + customer demo script | board build + video |
| 13–14 | Audit, real board testing, bug fixing | report + fix list |

---

## 18. Open questions

1. ~~Target display: 4.3" or 7"?~~ **Answered 2026-12-13:** 7" 1024×600 parallel RGB on ESP32-S31 (§13, §19).
2. ~~Is there a rotary encoder / physical keys? (decides the focus state)~~ **Answered 2026-12-15:** touch only for now. The 4.3" board's keys are not used by the UI; no encoder (§13, §19).
3. Device installation environment → dark or light as default?
4. Specific device domain for the PoC (HVAC, relay, BMS...)?
5. Which font (full Vietnamese diacritics coverage for the vi locale, commercial license)? **Deferred 2026-12-15; reaffirmed 2026-12-17:** keep LVGL's built-in Montserrat for now. Assistant firmware keeps English chrome and adds Vietnamese message bodies with scoped Montserrat subsets. Full Vietnamese chrome remains open. Choose one product font later for all products.
6. Which framework for the web app (to choose the token output: CSS vars / Tailwind)?
7. When to upgrade to paid Figma (move the token source to Figma)?
8. Who is the official design lead?
9. Exact panel model? Its datasheet confirms the pixel aspect (≈ 1.052 on common 7" glass) and the minimum pixel clock, which must work at ≤ 40 MHz from the S31 (§13).
10. Touch targets on non-square pixels: 48 px is 6.9 mm tall on this glass, below the 7 mm minimum (§5). Raise `hit-area.min` / `control.height`, or define targets in millimetres per axis? (Stage 2 token change, §16.8)
11. Device commands (§6.2): the control already switches at once to the new state in an "in progress" form with a small indicator. Keep that indicator, or show the commanded value plainly and only revert with a message on refusal? And the default timeout, still open in §6.2: one value, or per transport (a fast local link in seconds, a slow radio link in minutes)?

---

## 19. Decision log

| Date | Decision | Rationale | Decided by |
|---|---|---|---|
| 2026-12-18 | F19 defaults to Dark and offers Light and local-time Auto in Settings and Quick controls. Auto is dark from 18:00 to 06:00. | Firmware persists and reports the mode and appearance. NamNam restyles live objects with the chosen panel tokens. | Nam |
| 2026-12-21 | Chat preview places the standard small Interrupt Button in the voice status row and reports stop failures as an error Toast. | Align the status and control at standard size, and keep failures out of the row. The transcript still extends to navigation. | Nam, preview |
| 2026-12-21 | Assistant network reports update visible controls in place, and page rebuilds retain open overlays. | Signal changes were replaying the confirmation dialog's enter animation. | T22a |
| 2026-11-15 | "Calm Control" philosophy: ISA-101 + Apple HIG + our own geometric identity | IoT control UI needs clear state and must be light on the MCU | Nam |
| 2026-11-15 | Tokens – Widgets – Modules – Screens structure (keep the Atomic spirit, drop the names) | Boundaries by responsibility, matches LVGL | Nam |
| 2026-11-15 | 3-tier tokens (Primitive/Semantic/Component) + modes for platform/theme | DTCG standard, avoids a separate "platform" tier | Nam |
| 2026-11-15 | Repo `tokens/` is the primary source, Figma follows | Currently on Figma free | Nam |
| 2026-11-15 | BEM for naming; Modifier ≠ State | Avoids name explosion, matches LVGL states | Nam |
| 2026-11-15 | Icons: SVG as source → web SVG + LVGL font/bitmap | One source, correct format for each platform | Nam |
| 2026-11-15 | Embedded-first; flat + 1px borders; no blur/large shadows | Consistent experience, light on the MCU | Nam |
| 2026-11-15 | Desired/reported statechart for every control module | IoT state always clear, shared by design/dev/QA | Nam |
| 2026-11-15 | Starter icon set: Material Symbols (one style, one parameter set); static export for LVGL | Fill axis matches the outline/filled rule, open license, many device icons | Nam |
| 2026-11-15 | Every request enters via a brief + A–J classification (§16.6); work bottom-up; 4 review gates | One workflow for every size of work, AI never skips a gate | Nam |
| 2026-11-15 | Screens may not improvise widgets/colors/px; screen CSS is layout only | Keeps the system consistent as the number of screens grows | Nam |
| 2026-11-15 | Design bugs must be fixed at the root cause and turned into audit rules (§15.1) | So the card-overflowing toggle / misaligned row bugs don't recur | Nam |
| 2026-11-15 | Design system name: **NamNam** (prefix `nn`); "Calm Control" kept as the philosophy name | Neutral root name for extension (Tokens/Icons/Widgets/Shell/adapters); "Keel" collides with many other design systems | Nam |
| 2026-11-15 | Every exported name is prefixed: `--nn-*`, `.nn-*`, `NN_TK_*`, `nn_theme.h`, `NN.*` (§3.3) | Embeddable in other apps/LVGL projects without conflicts; cheapest to add with only 5 widgets | Nam |
| 2026-11-15 | All documentation in English; UI copy localized (en default, vi at launch) | Repo is international; Vietnamese kept as a localization stress test | Nam |
| 2026-11-15 | Widget specs are machine-readable (`<block>.spec.json`), checked against CSS by the lint | One description feeds specimen, LVGL and the future Figma generator | Nam |
| 2026-11-15 | Quality gates automated: `npm run verify` + GitHub Actions (static lint + browser geometry audit) | Rules that are not checked by a machine drift; the audit immediately found a line-box bug in Setpoint | Nam |
| 2026-11-15 | Filled buttons use a dark state layer (`state.layer-fill`); secondary/ghost keep the content-color layer | A white layer on a blue fill dropped white text to 4.0:1 when pressed; found by an external review | Nam |
| 2026-11-15 | Light `status.warning` is amber.700; status colors used as text are audited at 4.5:1 | Warning text on a white card was 3.99:1 | Nam |
| 2026-11-15 | Slider track is a recessed well (`bg.canvas`) with a `border.strong` outline | Track was 1.7:1 against the card; an outline keeps the fill distinct from the track | Nam |
| 2026-11-15 | A failed device command marks the status row critical (`data-error`); pending adds a spinner and keeps the status dot | Playbook 6.1 error treatment and ISA-101 "state always visible" | Nam |
| 2026-11-15 | CSS tokens fall back when an attribute is missing: theme → dark, platform → web | A web app that set only `data-theme` got no tokens at all | Nam |
| 2026-11-15 | Not changed after review: secondary button boundary contrast (label identifies the control), RGB565 truncation (matches LVGL), disabled slider focusability | Judged design choices, not defects; revisit after the real-board review | Nam |
| 2026-11-22 | Figma is generated from tokens by an in-repo plugin (tools/figma-plugin), not drawn by AI or synced by hand | Deterministic and re-runnable at zero AI cost; keeps Figma identical to code across partners | Nam |
| 2026-12-13 | Target hardware: **ESP32-S31 + 7" 1024×600 parallel-RGB panel (RGB565)**, replacing the ESP32-P4 + C5 assumption; closes §18 Q1 | Hardware design choice. The S31's in-package PSRAM has enough bandwidth to drive a 1024×600 RGB panel directly (Espressif's LVGL benchmark: 43 fps RGB565) without an external display controller; the S3 could not | Nam |
| 2026-12-13 | LVGL widgets read a **run-time token table** (`nn_tokens_t`, one const table per theme × panel, generated next to the `NN_TK_*` macros) through `ui-embedded/core/nn_ui`; `nn_ui_set_tokens()` rebuilds the shared styles in place and refreshes every object | The product switches dark / light at run time; macros fix one theme at compile time. Shared styles keep the per-object cost at zero | Proposed by Claude, pending Nam's review |
| 2026-12-13 | LVGL **pressed state = the state layer pre-blended into the background** (`nn_color_over`); ghost keeps a translucent layer in the content color | Same pixels as the web's `::after` layer without a second draw on the MCU (§13). Stage 2 may move the blended colors into tokens | Proposed by Claude, pending Nam's review |
| 2026-12-13 | LVGL **focus ring on `LV_STATE_FOCUS_KEY`**, not `LV_STATE_FOCUSED` | A tap also focuses in LVGL; `FOCUS_KEY` is keypad / encoder focus, the web's `:focus-visible`. §18 Q2 answered (touch only): the ring stays, for the web keyboard and any later key input, and never shows on a tap | Proposed by Claude, pending Nam's review |
| 2026-12-13 | LVGL code uses only the **public LVGL 9.6 API**; widget data rides on the widget's own event callback; the simulator pins LVGL v9.6.0 (RGB565, software render) | No private headers to break on LVGL updates (9.6 already moved its public headers to `include/lvgl/`); `obj->user_data` stays free for apps | Proposed by Claude, pending Nam's review |
| 2026-12-13 | **Placeholder font on LVGL: built-in Montserrat** (one weight, no Vietnamese glyphs) behind `nn_ui_set_font_resolver()` | The product font is still open (§18 Q5); the resolver lets the real font drop in without touching widgets | Proposed by Claude, pending §18 Q5 |
| 2026-12-13 | Token **`display.pixel-aspect`** (1.052 on `embedded-7in`, provisional; 1 on the web): square and round shapes are `height / pixel-aspect` wide, on both platforms | The 7" glass has pixels about 5% wider than tall, so equal px look stretched. Setting it to 1 turns the correction off if the chosen panel has square pixels (§18 Q9) | Proposed by Claude, pending §18 Q9 |
| 2026-12-13 | The contrast audit also checks the **RGB565 panel colors**, taking the worse of the two wirings of the panel's unused low bits | The panel never shows the RGB888 token values; the wiring is a board decision, so the audit covers both | Proposed by Claude, pending Nam's review |
| 2026-12-13 | **Embedded glyph subset** fixed in `tools/fonts/glyphs.mjs` (all 134 Vietnamese letters + Basic Latin + used symbols) and enforced on UI copy, which must be NFC; font faces come from what the code requests (`npm run sim`) | A missing glyph on the panel is invisible in review until it ships; flash cost scales with glyphs × faces (§13.1) | Proposed by Claude, pending Nam's review |
| 2026-12-13 | Stage 2 scope: **no new tokens without a consumer** (§16.8). Pre-blended state colors stay computed in C (no tokens); text3, divider, tints, chart colors and layout chrome come with the widgets and modules that use them (Stage 4: AppShell, Banner, charts); stale / pending data quality comes with the ConnectionState pattern (statechart first, §16.12); no brand axis (one brand) | Keeps the token set honest: each token has a place it is used and audited | Proposed by Claude, pending Nam's review |
| 2026-12-13 | **Touch minimum wins over looking square**: a button is at least `max(height / display.pixel-aspect, hit-area.min)` wide | Found by the new LVGL audit: icon-only sm became 46 px wide on the 7" panel, below the 48 px minimum. A 2 px wider sm button is barely visible; a missed tap is not | Proposed by Claude, pending Nam's review |
| 2026-12-13 | Embedded verification = **geometry audit on the LVGL tree** (`nn_audit`, also usable on the board) + **web ↔ LVGL parity** for each widget with LVGL code; no stored screenshot baselines | Same rules on both platforms catch real bugs (the audit found two on its first run); pixel baselines would flake across compilers | Proposed by Claude, pending Nam's review |
| 2026-12-13 | **Toggle on LVGL is not `lv_switch`**: an `lv_button` with no look is the hit area, `max(toggle.hit-area, track)`, with the track and thumb as plain children and states passed down (state trickle) | Mirrors the web's DOM: the hit area is bigger than the drawn track, the focus ring belongs to the track and the pending spinner to the thumb, so `nn_audit` and parity measure the same parts on both platforms. `lv_switch` draws all of it in one object | Proposed by Claude, pending Nam's review |
| 2026-12-13 | **Toggle thumb = `toggle.thumb-size / display.pixel-aspect` wide** on both platforms, travel shortened so the gap to both ends stays equal | Follows the pixel-aspect rule for round shapes; no change on the web (aspect 1). Parity catches a travel that forgets the correction | Follows the pixel-aspect decision, pending §18 Q9 |
| 2026-12-13 | `nn_audit` overflow walks **every ancestor up to the first scrollable one**: past a clipping ancestor, or past the redraw area an overflow-visible ancestor reports (`LV_EVENT_REFR_EXT_DRAW_SIZE`), is a problem | LVGL only redraws an object's own area plus that margin: a focus ring drawn further out (the toggle's, on its track) leaves stale pixels or is cut. A widget whose parts draw outside it must report the reach | Proposed by Claude, pending Nam's review |
| 2026-12-13 | LVGL specimens share **`nn_specimen_kit`** (header + theme switch, sections, forced states, simulated device command at 900 ms, timeout ×3 like `NN.command()`); parity takes a case list per widget and compares colors within one RGB565 step | Every widget page shows desired vs reported the same way, and adding a widget to parity is a case list plus an adapter. One step: LVGL blends `opa_layered` in RGB565, the web in RGB888 | Proposed by Claude, pending Nam's review |
| 2026-12-13 | **Slider on LVGL is not `lv_slider`**: an `lv_button` with no look is the hit area (`slider.hit-area` tall, full width), with track (fill inside), normal band and thumb as plain children placed from the root's width with the web's formulas; the thumb is `thumb-size / display.pixel-aspect` wide | Same reasons as the Toggle: `lv_slider` draws everything in one object, so the audit and parity could not measure the parts the web has. Parity catches a thumb without the aspect correction | Proposed by Claude, pending Nam's review |
| 2026-12-13 | The slider's **pressed halo is the thumb's outline** at the pressed opacity, with the thumb's colors pre-blended, shown **without a fade** | Gives the same pixels as the web's disc over the thumb. LVGL would fade the outline from the focus ring's opacity on the way in, so the transition is left out; the web fades in 100 ms | Proposed by Claude, pending Nam's review |
| 2026-12-13 | LVGL value widgets report **`LV_EVENT_VALUE_CHANGED` while the value moves and `LV_EVENT_READY` when it is committed** (slider: finger lifted or a key step; setpoint: 600 ms after the last tap); a value set from code sends nothing | Matches the web's onInput / onChange / onCommit: the device gets one command per gesture, and a revert after an error does not loop back as a new command | Proposed by Claude, pending Nam's review |
| 2026-12-13 | The setpoint's **600 ms commit delay** is a constant in `nn_setpoint.c` mirroring `widgets.js`, not a token yet | Only one consumer so far; becomes a token (`motion.debounce.commit` or similar) when a second widget needs it (§16.8: no token without a consumer) | Proposed by Claude, pending Nam's review |
| 2026-12-13 | Shared runtime helpers in `nn_ui`: **`nn_line_box`** (CSS line-height on an LVGL label: half-leading as top/bottom padding), **`nn_spinner_create`** (the one spinner of Button, Toggle and Setpoint), **`nn_format_number`** with `nn_ui_set_decimal_mark` (fixed-point values, the locale's decimal mark, like `NN.num`) | Text rows get the web's heights without depending on the font's own line height; one spinner instead of three copies; no hard-coded "." in device values (rule 9). Button and Toggle renders are byte-identical after the change | Proposed by Claude, pending Nam's review |
| 2026-12-13 | Token **`setpoint.label-line`**; the Setpoint's pending spinner is `meta-size / display.pixel-aspect` wide on both platforms | The web label took the line height of the page around it, so the widget's height changed with its host; the spinner was round on LVGL but not on the web | Proposed by Claude, pending Nam's review |
| 2026-12-13 | LVGL Slider has **no encoder editing yet**: keys (arrows, Home / End) work, an encoder cannot enter an edit mode | §18 Q2 answered: touch only, so no encoder edit mode is built. The web has Page Up / Down; LVGL has no page keys | Decided 2026-12-15 (Nam: touch only) |
| 2026-12-13 | **List and ListItem share `ui-embedded/widgets/list/`**; a row's behavior is fixed at creation: interactive = `lv_button` (focus group, a control for `nn_audit`), static = `lv_obj` with no input | The web renders a `<button>` or a `<div>`; an LVGL object cannot change class later. As one module the list can keep the dividers right without the two widgets depending on each other | Proposed by Claude, pending Nam's review |
| 2026-12-13 | The **list keeps the dividers** (a top border on every row after the first) on `LV_EVENT_CHILD_CHANGED`, so adding, moving or deleting rows keeps them right; the row's content column spans its content height to center the texts | LVGL has no `* + .nn-list-item` selector, and it places the tracks of a content-sized flex row at the top, which left rows without a subtitle top-aligned | Proposed by Claude, pending Nam's review |
| 2026-12-13 | Token **`list.header-line`**; the ListItem trailing value uses `list-item.title-line` | Same host dependence as the Setpoint label: the header inherited 1.5 x its size from the page, the trailing value `normal` in a `<button>` row and 1.5 in a `<div>` row. The header is 2 px shorter in the specimens | Proposed by Claude, pending Nam's review |
| 2026-12-13 | **`nn_text_upper`** stands in for `text-transform: uppercase` on LVGL (Latin-1, Latin Extended-A and every precomposed Vietnamese letter, in place) | Copy stays in normal case in the catalogs on both platforms; the panel needs the capitals of Vietnamese letters, which ASCII toupper would break | Proposed by Claude, pending Nam's review |
| 2026-12-13 | A disabled row fades its icon, texts and trailing (`opa_layered`), not itself; a control placed in a row is the owner's to disable | The web fades the row's children (`> *`), so the divider keeps its color; the row cannot know what a nested control means | Proposed by Claude, pending Nam's review |
| 2026-12-13 | `nn_audit`: a ring reaches **`max(0, width + pad)`** past its object (it took `width + max(0, pad)`) | Found by the list row's inset focus ring (pad = -width, the web's `outline-offset: -width`), which the old formula counted 2 px outside the list that clips it | Bug fix in the audit tool |
| 2026-12-13 | The list's **trailing slot shows overflow** and redraws `stroke.focus + stroke.focus-offset` around itself | Found by a new test: a toggle in a row, focused from a keypad, lost the left and right sides of its ring to the slot. `nn_audit` sees a ring only in the state a specimen shows, so a control nested in another widget gets a focused case in that widget's tests | Bug fix |
| 2026-12-13 | A DeviceCard's **behavior is fixed at creation**: toggle (an `nn_toggle` in the header), read-only (no control, takes no input) or interactive (the whole card is an `lv_button` with a chevron: focus group, pressed state layer, ring outside the card) | The web renders a `<div>` with a toggle, a `<div>` or a `<button>`; §8.3: a card is one tap target or holds a control, never both | Claude (pending review) |
| 2026-12-13 | The **card owns its toggle**: a tap shows the desired state at once (toggle and icon), clears a failed command's message and sends `LV_EVENT_VALUE_CHANGED` to the card; the owner answers with `set_pending`, then `set_status` on ack or `set_active(previous)` + `set_error` on error or timeout. A status without text is logged as a warning | Same flow as `bindOnOff()` on the web; widgets never talk to a device (§3.2). The web falls back to its catalog's status name; LVGL widgets have no catalog, so the owner always passes localized text (never color alone) | Claude (pending review) |
| 2026-12-13 | A failed command's message **stays through status updates until the next command** (a toggle tap or `set_pending`); the status row shows the error first, then the pending message with a spinner after it, then the reported text | As the web's `data-error`: a report arriving after the failure must not hide why the command failed | Claude (pending review) |
| 2026-12-13 | Token **`device-card.chevron-size`**; the card's status dot and pending spinner are `dot-size / display.pixel-aspect` wide on both platforms | LVGL needs an explicit size, the web chevron took the icon font stylesheet's default; round shapes follow §13 | Claude (pending review) |
| 2026-12-13 | The DeviceCard **header is max(icon, control height) tall** on LVGL (the web's `min-height`), its track centered | Found by parity: LVGL puts the track of a content-sized flex row at the top, so the icon of a read-only or interactive card sat 2 px (6 px compact) above the web's and titles did not line up across cards; a test covers it now | Bug fix |
| 2026-12-13 | DeviceCard status text and value **wrap at a px max-width** the card computes from its width; no reading shows an em dash, or "-" where the font has none | LVGL ignores a percentage `max-width` on a content-width label; the simulator's built-in font has no em dash (the panel font's subset does, §13.1) | Claude (pending review) |
| 2026-12-13 | LVGL shows an active device by the **icon color only** (`icon-on`); the web also fills the glyph (`FILL 1`) | The built-in symbols have no filled variants; the icon font brings them | Pending §18 Q5 |
| 2026-12-14 | **Dialog** (RFC 001): a native `<dialog>` with no light dismiss; Esc is the dismissive action (Cancel); an alarm closes only through its action (`closedby="none"`); focus goes to the first action, the dismissive one by the order rule (dismissive first, confirming last) | An explicit choice on a touch panel; found by test: a `cancel` handler cannot hold an alarm open (the browser lets a second Esc through) and the browser's own close empties `returnValue`; an `autofocus` attribute took the page's focus where the specimen shows dialogs in place | Claude (pending Gate 2) |
| 2026-12-14 | Tokens **`bg.scrim`**, **`opacity.scrim`** (dark 0.6, light 0.4) and **`layout.dialog-width`** (web 480 px, 7" 560 px); the dialog's status colors only its icon, the surface is `bg.surface-2` with a 1 px border | A light screen reads as covered with less dimming; about 50 characters of body text per line on both platforms (20 px type on the panel); ISA-101: the title says the status in words, the color stays on the icon | Claude (pending Gate 2) |
| 2026-12-14 | **Banner** (RFC 002): in the screen's flow under the status bar; no close button (whoever raised it removes it when the cause clears, §9); one row tall (`control.row-height`) with or without its one action (a ghost sm button); the status colors only the icon and picks its shape; a critical alarm that was acknowledged but is still active shows as a critical banner | ISA-18.2: an acknowledged alarm stays in view until it clears; equal heights keep the screen from jumping; on the panel a two-line title still fits in the row | Claude (pending Gate 2) |
| 2026-12-14 | **Toast** (RFC 002): over the bottom edge, centered, at most `layout.toast-width` (web 480 px, 7" 640 px); hides itself after `motion.duration.dwell` (3 s, §9); one at a time, a new one replaces the old at once; no buttons, never takes a tap or the focus; statuses info and error (a failed command, critical color); `bg.surface-3`, which in light equals the canvas (border only there) | A timed control is hard to reach in time (WCAG 2.2.1); two fades never share one place (§10); found by measuring: on a 1260 px stage the toast never reached its 640 px cap, so the specimen stacks the samples | Claude (pending Gate 2) |
| 2026-12-15 | **AlarmCenter** (RFC 003, §9): a critical alarm latches (ISA-18.2): it waits for its acknowledgment even after it clears, and its dialog then says "Back to normal at HH:MM"; one dialog at a time, the oldest first, "1 of n" while others wait; the banner shows the most severe active alarm not waiting for the dialog, the newest first within a level, its action "View" or "n alarms"; an info event is a toast unless a dialog is up (then only a history line); a dialog removes the toast on screen at once; history keeps the last 50 lines, newest first, neutral icons and the level in words; a raise of an alarm already listed updates its words and writes no line; the buzzer sounds while a critical alarm waits | An operator never misses a critical alarm that came and went; one blocking dialog at a time (never stacked, §9); the banner says what is still wrong; the history keeps what the toast and dialog no longer show | Claude (pending Gate 2) |
| 2026-12-15 | **StatusBar** (RFC 004): one small control tall (`control.height.sm`: 48 px on the panel, the touch minimum), on the canvas with no border; the clock, then items; an item with a status colors only its icon and shows its words in the primary text color; a normal connection is an icon alone, anything abnormal has words or a count; the alarm count is a button; `update()` keeps an item's element (and focus) while its id stays. Lint: a forced state hook may sit on the element that takes the tap | The touch minimum without a hit area spilling out of the bar; ISA-101 (status always visible, never color alone); a clock that ticks must not steal the focus | Claude (pending Gate 2) |
| 2026-12-15 | **ConnectionState** (RFC 005): a drop shorter than 3 s shows nothing; after 3 s "Reconnecting…" (neutral icon) and the device controls lock, cards keep their last value and say why; after 30 s (counted from the first drop) "Offline" (warning icon) and the panel raises its own warning `panel.connection` in the AlarmCenter; back online clears it, nothing else announced. 3 s and 30 s are provisional | No flicker for a blip; a tap that cannot be delivered is not offered; the operator sees that values and alarms on screen may be old (ISA-101: state always visible) | Claude (pending Gate 2) |
| 2026-12-15 | **AppShell** (RFC 005): the frame of every screen (StatusBar, banner slot, content, alarm overlay, toast layer); the alarm count shows the number of alarms in the list with the most severe level's icon, hidden when empty, and opens the alarm list; the app calls `tick(at)` every second, the modules hold no timers | One place wires the patterns, so a screen only lays out slots; a fake clock tests every timed branch | Claude (pending Gate 2) |
| 2026-12-15 | Screen templates **Home** (level 1: one interactive DeviceCard per area, three columns on the panel, no device control, worst status per area) and **Alarms** (active list sorted like the banner, then the history; acknowledgment only in the dialog): specs at Gate 1 in `design/screens/`, brief in `design/requests/` | Show how the patterns compose and what is still missing before any screen is built (§16.13) | Claude (pending Gate 1) |
| 2026-12-15 | **Screens composed** in `design/screens/panel.html`: Home, Alarms, Area (level 2), Devices, Settings in the AppShell with the NavRail, mock data (six areas), a simulation for every screen state, `panel.test.mjs` (57 checks); the lint and the browser audit cover `design/screens/`. Area order on Home changes only when Home is opened again; Home after 5 minutes without a touch; a tap on the current rail item goes to its top level (`onReselect`); Settings switches the theme and language for real | Nam asked to build everything, taken as the Gate 1 go-ahead for Home and Alarms; Area, Devices and Settings were specified and built together | Claude (Nam to review the screens and their open points) |
| 2026-12-15 | Figma plugin: **component sets for every widget a screen needs** (Toggle, Badge, StatusDot, ListItem, DeviceCard, SegmentedOption + SegmentedControl, NavItem + NavRail, StatusBar, Banner, Progress, EmptyState), built from a small declarative description per widget; every size, color, radius and opacity bound to a variable, except values the CSS computes (toggle thumb inset, NavRail item width = item-size + item-extra) and sample widths. Icons use Material Symbols Rounded when installed, else named placeholders. Checked against the fake Figma API only | Lets Nam sketch screens in Figma with the real parts | Claude (not yet run in real Figma) |
| 2026-12-15 | **AppShell runs the NavRail**: the shell renders the rail into a `nav` slot, puts the alarm count on the Alarms item (critical tone when one is critical, else neutral: no warning badge tone) and exposes `navigate(id)`; the count's tap and the banner's action open the Alarms screen; navigation stays usable offline (it is local) | One count, two places, never out of step; the screen manager stays a screen concern | Claude; rail accepted with Nam's "oke", confirm at Gate 2 |
| 2026-12-15 | **Keyboard** (RFC 014): one widget for the on-screen keyboard and the keypad (`--numeric`); keys never take the focus; three text pages hold all printable ASCII; shift once / double tap = caps lock, latched shown inverted; keys `hit-area.min` tall. **On 4.3" a text-entry screen is one field + the keyboard** (the keyboard is 60 % of the height). Vietnamese typing (Telex) not in yet | Touch only, no system keyboard; LVGL's `lv_keyboard` has the same text / number split | Claude (pending review, Gate 2; Telex: Nam) |
| 2026-12-15 | **Input** (RFC 013): label always above (no floating label; a placeholder is an example), field fill `bg.canvas` with a `border.strong` rim, error = rim + icon + words in `status.critical`; password show / hide, clear; **no system keyboard on the panel** (`inputmode=none`): the Keypad or Keyboard types into the focused field | Wi-Fi join needs it; a label that never hides is clearer and cheaper on the MCU | Claude (pending review, Gate 2) |
| 2026-12-15 | **Stepper** (RFC 012): a local number in steps for settings and forms, **a widget of its own, not a Setpoint modifier**: no debounce, pending or context line; reports every tap; the number keeps one width for the range; md buttons; no hold-to-repeat | The Setpoint is a device target (§6.2); a modifier would remove half its behavior. Same split as Checkbox / Toggle | Claude (pending review, Gate 2) |
| 2026-12-15 | **Checkbox** (RFC 011): any number of options in a form or a filter; **no pending state** (a device on/off stays the Toggle); box + words one tap target, as wide as its content; mixed for a parent; the empty rim is `text.secondary` (`border.strong` is 2.81:1 under the pressed halo, dark). **No Radio** for now | Schedules (repeat days) and the alarm history filter need it; Radio not needed yet (Nam, 2026-12-15) | Claude (pending review, Gate 2) |
| 2026-12-15 | **NavRail** (RFC 010): top-level navigation as a **rail on the left**, not a bottom tab bar; four destinations (Home, Alarms, Devices, Settings); current = accent pill behind the icon; the Alarms item carries the count as a Badge | Both panels are landscape and short: a rail costs spare width and no height (a bottom bar would take another 12–17 % of the height) | Claude (pending Nam's review: rail vs bottom bar is a taste call) |
| 2026-12-15 | **SegmentedControl** (RFC 009) serves both a device choice and a view switch; **no separate Tabs**. Selected = accent fill (a neutral segment does not reach 3:1 on the panel). Device choices follow §6.2 (pending option with a spinner, revert on error; `NN.bindChoice`) | One way to do one thing; the bigger tap target on a small panel | Claude; Gate 2 approved by Nam 2026-12-17 |
| 2026-12-15 | **EmptyState** (RFC 008): one widget for empty, error (`data-status="error"`) and loading (`aria-busy`); empty stays neutral even for good news; error colors only the icon and offers one action; it replaces one area, the status bar and title stay | Home and Alarms specs need it; error and loading are states, not modifiers (§3.3) | Claude; Gate 2 approved by Nam 2026-12-17 |
| 2026-12-15 | **Badge, StatusDot** (RFC 007): badge tones neutral / accent / critical, **no warning tone** (dark text on amber would need a new `on.warning` color); count above 99 shows "99+", zero shows nothing. StatusDot = dot + words, the words colored for warning and critical as on the DeviceCard | Navigation tabs, detail screens and history rows need them; no new semantic tokens | Claude (pending review, Gate 2) |
| 2026-12-15 | **Progress, Spinner, Skeleton** (RFC 006): progress determinate / indeterminate / error, the fill jumps between values; a neutral spinner; **static skeletons (no shimmer)**, a text skeleton on its type role's line box so a placeholder card is as tall as the loaded one (measured equal on all platforms when the status fits one line) | The screens need loading states (Home spec); a whole-screen shimmer is a continuous redraw on the MCU | Claude; Gate 2 approved by Nam 2026-12-17 |
| 2026-12-15 | **ListItem status** (`data-status` = warning / critical / info / offline): only the leading icon takes the status color, offline greys the title; the words stay neutral. Web only for now; the spec lists the states in `lvgl.todo` | The Alarms and device lists need a row status. Coloring the subtitle failed contrast under a pressed row in light (critical 4.26), and the words already say what is wrong | Claude (pending review, Gate 2) |
| 2026-12-15 | **`lvgl.todo`** in a widget spec: states the web has and the LVGL code does not yet. The lint skips their LVGL check (and rejects names that are not states), so web work goes ahead and the port list stays written down | Nam: LVGL port waits until the firmware needs it, then runs in parallel | Nam (direction), Claude (mechanism) |
| 2026-12-15 | **No Vietnamese font on the panel for now**: firmware starts on LVGL's built-in Montserrat (enable the sizes `fonts.json` lists), English copy. The web keeps EN / VI, and the glyph lint and catalog stay, so Vietnamese can come back with a converted font (§13.1) | Not needed for the first firmware; saves the font choice and the conversion. User-typed names with diacritics would show missing glyphs on the panel until then | Nam |
| 2026-12-15 | **Touch only** on the panels for now (§18 Q2): no key or encoder navigation, focus order or edit modes on embedded. Focus rings stay in the widgets (web keyboard; key focus only, never on a tap) | The 4.3" board's keys stay for their own functions; less work per screen | Nam |
| 2026-12-15 | Second embedded platform **`embedded-4in3`** (4.3" 800×480 parallel RGB, §13.2): touch targets keep their millimetres (64 px, 7.2 mm), type one step smaller (body 22 px), pixel aspect 1.059. Specimen frames take the panel's size from the platform; every specimen audited in all three platforms, 0 problems. Screen specs got 4.3" platform notes | Nam develops the UI on a 4.3" board too; one token source serves both panels (§16.15) | Claude (pending review; values to confirm on the board) |
| 2026-12-15 | Figma plugin: a **Components** page generated from the widget specs: the Button as a component set (variant × size × state: default, pressed, focused, disabled; hover and loading stay in the specimen), every size, color, radius and stroke bound to a component variable; a spec sheet per widget (purpose, elements, modifiers, states, its variables). Figma has no outline offset, so the focus ring is an outside stroke. Other widgets' component sets next, one by one | Designers get real components that follow the tokens, from the same source as the code; tested against the fake Figma API, not yet in Figma itself | Claude (pending review) |
| 2026-12-15 | Modules live in `design/specimen/modules/<name>.js` as a pure part (`initial`, `reduce(state, event)`, `view(state)`, no DOM) and a renderer that composes widgets; a pattern's scenario test (`tools/patterns/`) runs in `npm run verify`; Toast `show({ host })` shows it inside a given element (a screen that is not the whole page) | The same reducer ports to C for LVGL and can be tested without a screen; every statechart branch is checked on every commit (§16.12) | Claude (pending Gate 2) |
| 2026-12-15 | **StatTile** (RFC 015): one measured, read-only value (`type.display` default, `type.headline` `--compact`, `type.label` header); tile stays neutral; status row (`StatusDot --wrap`) shown only when abnormal, stale or offline; stale/offline dims the last reading (or shows an em dash when absent); `--aligned` uses CSS subgrid; `--interactive` when `onPress` is given | Separates pure telemetry from DeviceCard (no icon, no toggle, no desired/reported statechart); keeps dashboards quiet per ISA-101 | neon-nn (pending Gate 2; provisional choices in RFC 015) |
| 2026-12-15 | **Sparkline** (RFC 016) + StatTile `__trend`: bare single-series SVG measured in real pixels via `ResizeObserver` (no axes, gridlines or tooltips); neutral 2 px line and `bg.surface-3` normal band; warning/critical color only the end dot; `null` breaks the line; stale/offline dims the graphic | Shows recent trend in StatTile and list rows without colored direction arrows or stroke distortion across widths; maps to `lv_chart` on LVGL | neon-nn (pending Gate 2; provisional choices in RFC 016) |
| 2026-12-15 | **Arc** (RFC 017): 270° circular gauge (`role="meter"`) and interactive dial (`--interactive`, `role="group"` + `role="slider"` with −/+ secondary `sm` icon buttons alongside drag-on-ring); real-pixel SVG scaled by `display.pixel-aspect` (`control.arc-size`: 220/300/292 px); mirrors Slider/Setpoint semantic roles and shares `NN.bindSetpoint` desired/reported statechart | Circular sibling of Slider/Setpoint for climate detail screens (maps to `lv_arc`); Nam decided (2026-12-15) that the dial has −/+ step buttons too | neon-nn (pending Gate 2; −/+ buttons decided by Nam, sizes provisional in RFC 017) |
| 2026-12-15 | The on-screen Keyboard stays ASCII only: **no Vietnamese input method** (Telex / VNI). Closes RFC 014 open item 1 | Not needed on the panel; names typed there are unaccented. Vietnamese UI copy is unaffected | Nam |
| 2026-12-15 | **Sheet** (RFC 018): non-critical modal panel sliding from the bottom edge (default, max height `0.85`) or trailing edge (`--end`, width `layout.sheet-width`) on `<dialog>` + flat `bg.surface-2` + 1 px exposed border; fixed header/footer + scrollable body; `dismissible: false` locks scrim/Esc for forms | Supports richer secondary flows (schedules, mode pickers, filters) without diluting Dialog's critical alarm / destructive confirmation role; `7"` uses `--end`, `4.3"` uses `bottom` | neon-nn (pending Gate 2; widths/max-height/drag-to-dismiss open in RFC 018) |
| 2026-12-15 | **Picker** (RFC 019): single-choice field (`Input` look, `<button aria-haspopup="dialog">`) opening an `NN.sheet` (`present`/`dismiss`) holding `NN.list` + `NN.listItem` rows (`role="radiogroup"` / `role="radio"`); shares `NN.bindChoice` desired/reported statechart (`pending`/`error`/`timeout`/`offline`); recommends Sheet + `lv_list` over `lv_dropdown` for LVGL | Handles lists over ~4 options and long labels without bloating `SegmentedControl`; keeps touch targets `>= hit-area.min` and shows disabled reasons clearly | neon-nn (pending Gate 2; truncation vs wrap and >15-item search open in RFC 019) |
| 2026-12-15 | **Calendar** (RFC 020): month grid widget, `mode` single / range, ISO `YYYY-MM-DD` dates in and out (date-only, no time zone shift); six week rows always (like `lv_calendar`); week start from `Intl.Locale` week info (VI Monday, EN Sunday, `firstDay` overrides); disabled days stay focusable (`aria-disabled`, APG grid); day cell `control.height.sm`; `--side` layout puts title and summary beside the grid so six 64 px rows fit the 4.3" screen under the status bar | Schedules (exception days), away mode (from-to) and alarm history need dates; one widget for all three, sized by touch rules, not shrunk | coord (Claude), written directly while the agy worker was out of quota; Gate 2 pending (open questions in RFC 020) |
| 2026-12-15 | **QrCode** (RFC 021): own QR encoder in `widgets.js` (byte mode, versions 1-40, L/M/Q/H, auto mask) checked module for module against the qrcodegen that LVGL 9 ships (`npm run test:qr`, 197 codes, 0 mismatches); dark modules on a light plate in both themes (new semantic `scan.*`); whole pixels per module; always a caption and a typed fallback; loading and expired states | Support cases and product guides use scannable links. Matching `lv_qrcode` exactly means the panel and the web show the same code, and no dependency is added | coord (Claude), written directly while the agy worker was out of quota; Gate 2 approved by Nam 2026-12-17 |
| 2026-12-15 | **Idle Display** (RFC 022) composes IdleFace and StatusDot for a localized clock with a wake cover, scheduled dark night mode, and optional screen-off. Unacknowledged alarms take priority. Backlight duty uses provisional `display.backlight.*` tokens. | Reduce display brightness when unattended while keeping alarms and control access visible when needed | codex-nn, pending coord and Gate 2 review |
| 2026-12-16 | **Nested display scopes** (RFC 022): generated explicit theme/platform selectors omit `:root` (specificity `0,3,0` → `0,2,0`). Specimen frame-size rules also accept nested platform attributes, lowering the 4.3" override's specificity from `0,2,0` to `0,1,0`. | Each night frame can use dark tokens and its native panel dimensions on a page displaying other frames and themes | codex-nn, pending coord and Gate 2 review |
| 2026-12-16 | **Production baseline (P0)**: record the 7" LVGL baseline and open 4.3" coverage in `docs/PRODUCTION.md`. Write the configured LVGL source path for the QR reference check. | Preserve repeatable evidence for the remaining ports and match the QR reference to either simulator dependency setup | codex-nn, pending coord review |
| 2026-12-16 | **Panel data contract (P1)**: device and area reports, availability, command results and alarm events share a JSON Schema and generated C model. The panel consumes them through a mock transport. | Preserve existing screen fields and command feedback while defining the firmware boundary | codex-nn, pending Gate 1 review |
| 2026-12-16 | **LVGL status widgets (P2)**: Badge, StatusDot, StatusBar and NavRail share the web tokens and run at both native simulator sizes. StatusBar preserves focus by item ID and can shorten long labels. NavRail reports selection and reselection and composes Badge. | Provide the navigation and status widgets that the LVGL AppShell will compose | codex-nn, pending coord and board review |
| 2026-12-16 | **LVGL feedback widgets (P3)**: Banner stays in flow. Toast and Dialog use `lv_layer_top()`. Toast passes input through and replaces the previous timed message. Dialog blocks underlying input, focuses Cancel when present and restores focus to the opener. | Match the RFC behaviour with token-driven, flat surfaces at both simulator sizes | codex-nn, pending coord, Gate 2 and board review |
| 2026-12-16 | **LVGL modules (P4)**: AlarmCenter, ConnectionState and AppShell consume the P1 records in pure C reducers. LVGL companions compose widget slots. The simulator compares the compiled C and browser scenario lists. | Verify first-out critical latching, control lock and local navigation before composing production screens | codex-nn, pending coord and Gate 2 review |
| 2026-12-16 | **HAL and Home (P5)**: transport exchanges typed P1 records. The app borrows session text, correlates configuration requests, and keeps reported readings and stable area order during live updates. C readings and control quantities use single precision. | Exercise the same Home composition on the simulator and firmware while keeping panel driver details in the host | codex-nn, pending coord and board review |
| 2026-12-16 | **Chatbot screens (T3)**: propose a chatbot shell with StatusBar and a three-item NavRail (Home, Chat, Settings) on `embedded-4in3`. Wi-Fi setup is a Settings child and the first-run entry when required. Home-clock stays interactive at fixed backlight. Show Wi-Fi association and assistant reachability separately. | Preserve transcript and control height, keep local settings available during assistant outages, and accommodate the Korvo board backlight | Owner approved Gate 1 on 2026-12-16 |
| 2026-12-16 | **T5, size L (C/D/E/F/G)**. Build the approved T3 parts and four review compositions together for the 4.3-inch simulator. Keep the chatbot adapter separate from P1. | Exercise T4/T6/T7 inputs and guards before hardware integration. No change to the building-control contract or product defaults. | Nam, Gate 2 approved 2026-12-17 |
| 2026-12-16 | **T5 review implementation**. Keep both locales in web artifacts; render English only in chatbot firmware with the built-in font resolver. Use a session buffer of 12 messages with 384 UTF-8 bytes each, configurable idle and command deadlines and correlated provisioning outcomes. | Limit memory and reject late results. Simulator timing and glyph coverage need product and board review. | Nam, Gate 2 approved 2026-12-17 |
| 2026-12-16 | **T5b Home-clock (A/C)**. Resolve the 4.3-inch `type.idle-clock` token at 88 px with a Montserrat SemiBold subset using tabular digits. Label the Vietnamese lunar date and format its day, month and leap marker for the selected locale. The Vietnamese lunar caption has a small Montserrat glyph subset. | The built-in Montserrat sizes stopped at 48 px and omit Vietnamese diacritics. Keep the existing family while the product font choice stays open in §18 Q5. | Nam, Gate 2 approved 2026-12-17 |
| 2026-12-16 | **T5b weather icons (C)**. Use Material Symbols Rounded at weight 500, grade 0 and fill 0. Project Open-Meteo `weather_code` and `is_day` into the Home weather condition. Keep the icon and label neutral. | Match the NamNam icon direction and make fog, rain severity and nighttime clear weather legible at a glance. | Nam, Gate 2 approved 2026-12-17 |
| 2026-12-17 | **Gate 2 approval (T5c)**: approve RFCs 023 TranscriptBubble, 024 chatbot shell and Home-clock, 025 chat session, 026 local preferences, and 027 Wi-Fi setup; approve the LVGL ports of Progress / Spinner / Skeleton (RFC 006), EmptyState (008), SegmentedControl (009), and QrCode (021); approve the four chatbot screens. Keep the built-in Montserrat for now; chatbot firmware renders English only. | Record the owner's review decisions and keep the known Vietnamese diacritic gap visible for the later product-wide font choice in PLAYBOOK section 18 Q5. | Nam |
| 2026-12-21 | F21 uses the media v1.1 contract with host-owned image handles and a transparent shared Player. YouTube reuses Slider for seek and TV preserves playlist order. | Keep decoding and video composition in the owner adapter. | T26 coordinator design, Gate 2 pending |
| 2026-12-21 | F21 places search in the YouTube header and uses compact player scrims. Controls auto-hide only while playing. | Show at least half of the second card row at 800 × 480 and keep playback controls legible over white video. | T26 coordinator review, round 1 |
| 2026-12-17 | **T5d (H/F/D)**. Assistant uses on-device Wi-Fi selection and keyboard entry under chatbot contract v2. Use Montserrat 20 and 22 for Vietnamese transcript bodies. Device chrome stays English. | Owner chose touch entry and Vietnamese assistant replies. Keep P1 unchanged and retain both design locales. | Coordinator Gate 3 pending |
| 2026-12-17 | **T5d round 1 (J/F)**. Assistant provisioning is standalone. Both renderers use the on-panel keyboard and network list. The browser preview uses local fixtures only. | Remove superseded routes and strings. Limit the generic QR examples to support and documentation. | Owner decision, coordinator Gate 3 pending |
| 2026-12-17 | **T16 proposal (H/G/F)**. [Assistant navigation](../design/features/assistant-navigation.spec.md) uses a top overlay, a full-width two-page Home and a filtered launcher. Reserve the month table for month swipes and the footer for page swipes. Reuse T5d Wi-Fi confirmation and propose v3 local reports. | Keep conversations in place, avoid competing gestures and fit six weeks with full-size controls. No firmware change at this gate. | Gate 1 approved with unified bottom navigation |
| 2026-12-17 | **T16 navigation decision**. Full-width Home, Calendar, Chat and Settings share the bottom bar and Apps. Setup keeps its own guarded actions. | Keep one navigation model throughout the assistant. | Owner, Gate 1 approved |
| 2026-12-17 | **T16 contract v3**. Alias gesture edge, travel and cross to space.lg, hit-area.min and space.xl. Use the project’s T4 lunar computation locally, with UTC+7 civil boundaries. Append preferences and four dated readings to chatbot only. | Share touch thresholds across renderers and avoid a second calendar provider. | Gate 2 approved |
| 2026-12-17 | **T16 native assistant**. Use one bottom bar, an ordered built-in launcher registry and a quick controls overlay on the display top layer. Share v3 report and pending IDs with Settings. Gate 2 uses [native frames](../design/screens/review/t16/lvgl.md) and simulated pointer contacts. | Keep Chat and Settings full width, preserve scroll position and keep the keyboard and sliders in control of local gestures. | Gate 2 approved |
| 2026-12-17 | **T16 review**. Keep Wi-Fi available from quick controls during a voice turn and reuse an open setup. Capitalize the calendar heading in both languages. | Give the Wi-Fi tile its normal navigation appearance and preserve lowercase Vietnamese month names within dates. | Owner, Gate 2 approved |
| 2026-12-22 | **T27b player on hardware**. The Player root can move to a transparent plane that the host blends over video, and it reports the blocks it painted. Reduced motion replaces the zoom with cuts on panels that cannot scale images smoothly. Images arrive after the cards and update them in place. | Plain playback must cost nothing extra, and a list must keep its scroll position. | Pending Gate 2 |
| 2026-12-22 | **T27b quick controls above media**. The top edge opens quick controls over the YouTube and TV lists and, on the video plane, over playback. There the panel has no scrim and no brightness control. The buffering spinner turns in steps on the plane. | Volume must be reachable while watching, and every painted pixel or redraw over video costs memory bandwidth that the receiver needs. | Pending Gate 2 |
| 2026-12-22 | **T27b content font**. Media text uses `nn_content_font()` with Vietnamese-only subsets at 18 and 28 px. | Vietnamese letters in the 28 px title fell back to a 20 px face. Complete faces would cost about 14 KiB more flash and duplicate Basic Latin. | Pending Gate 2 |
| 2026-12-22 | **T27b play while loading**. A video that was paused before a seek reports paused with `buffering` set until its new picture is there. Play stays visible in place of the spinner. | One press must mean play when ready, and the icon must show what the next press does. | Pending Gate 2 |
| 2026-12-23 | **T32 one app header**. Apps, YouTube and TV share back, title, slot, clock, network and quick controls. | The media screens looked foreign and hid the clock and the controls. | User approved the design |
| 2026-12-23 | **T32 TV controls**. Labelled actions at the bottom, a channel drawer that stays open, popovers for volume and more, and a banner after a swipe. The full-panel switching shade is gone. | Channels must be changed while watching. Each part is one small rectangle, because the host blends every painted one over the video. | User approved the design, Gate 2 pending |
| 2026-12-23 | **T32 the channel drawer scrolls**. The mode that moved by whole pages is removed with its option. The drawer creates rows for one view and reuses them. | Measured on the board, scrolling over live TV at 25 fps: no dropped frame, 8 to 10 ms per blend. A second mode would need its own tests and controls. | Board measurement |
| 2026-12-23 | **T32 no brightness over video**. More has a brightness row only when the host sets `video_brightness`, instead of a row that says it is not available. | The software dimmer sits below the video, so the row could never work on this board. | Code review |
| 2026-12-23 | **T32 new widgets**. Chips and MediaAction are added, and ChannelTile gets a square logo with card and row layouts. | SegmentedControl cannot scroll, Button cannot stack its label or keep scrim colours, and logos are square. | Pending Gate 2 |
| 2026-12-23 | **T32 data lifetimes**. `nn_media_app.h` lists what each call borrows and what releases it. A failed TV list during play is refused, and hide drops the TV state. Widgets, rows and panels keep positions, copies or keys, never pointers into a borrowed list, and the feed and the channels are separate borrows. `test_media_lifetime.c` moves released data out of reach and drives every input. | Two reviews found reads of freed lists. | Code review |
| 2026-12-23 | **T32 style tables on the heap**. `nn_style_table` allocates the shared styles of a widget family on first use, and content font faces are allocated one by one. Without memory a widget shows without its look and the next one tries again. New widgets use it instead of a static array. | Static data takes internal SRAM, which is scarce while video plays. `lv_malloc` can use PSRAM. | Coordinator request |
| 2026-12-23 | **T32 video controls**. YouTube gets topics, a recent list, watched bars, steps and play in the middle, Previous, Next, Up next, Autoplay and three notices. The host owns queue, positions and timers. Choosing a video closes the drawer, unlike choosing a channel. The watched bar uses the accent colour instead of the red of the mockup. | A viewer picks one video but tries several channels. Red is kept for abnormal states (§2). | User approved the design, Gate 2 pending |
| 2026-12-23 | **T32 one face per content style**. Content 16, 18 and 28 are complete, and `nn_content_font()` takes every letter from one of them. This replaces the subsets of T27b. | The host face is the largest enabled built-in size, which can be smaller than the style. Accented letters then looked larger than the plain ones beside them. It costs about 36 KiB of flash. | Pending Gate 2 |
| 2026-12-23 | **T32 taps outlive rebuilds**. A rebuild waits while a finger is down (`core/nn_press.h`), for at most 5 seconds, and runs right after the release: assistant screens, player controls, schedule and alarm banner. Lists and chips keep the pressed card or chip as an object and build the others around it. | LVGL sends a click only to the object that got the press. On the simulator with the real firmware 2 of 102 taps were lost to a rebuild of Home. A list cannot wait, because its host may free the old one when the call returns. A drawer row that got another item under the finger chooses nothing. | Coordinator request |
| 2026-12-23 | **T32 rounded pictures in the video drawer stay**. Square corners without a plate were tried and taken back. | They were cheaper in the simulator, but on the board a redraw took 45.9 ms instead of 46.3 ms, at the same 20 redraws per second. | Board measurement |
| 2026-12-23 | **T32 lists scroll from their gaps**. A box that scrolls is set up with `nn_scrolls()`, which lets it take the press as well. | LVGL looks for the list from the pressed object upwards. A list that takes no press lost every drag that started between its cards. | Found in the PC simulator |
| 2026-12-23 | **F23a Caro takes two taps for a move**. Touching the board only aims: a ring, a pale X and two lines beside the finger. A second tap on the same cell or the Play button plays it. | A cell is 27 px, less than half of the smallest hit area, and a wrong move cannot be taken back without Undo. Playing at the first tap or zooming in were rejected: the first plays wrong cells, the second hides the rest of the board. | F23a |
| 2026-12-23 | **F23a the board is one object** (RFC 034). It draws its own cells, keeps one byte for each and repaints only those that changed. | 225 objects cost memory that the panel does not have, and a full repaint of the board for each move is not needed. | F23a |
| 2026-12-23 | **F23a colours of a game**. X has the accent colour, O is neutral, and the winning line is filled with the accent, also when the machine wins. | Red and amber stay reserved for abnormal states (ISA-101), and losing a game is not one. | F23a |
| 2026-12-24 | **F23d the game opens at once**, without a question. Its screen gives only keys, their areas and their pictures. | The game runs beside LVGL and needs the draw memory of LVGL, so LVGL draws the screen once and then rests. | Coordinator request |
| 2026-12-24 | **F23d the Game tile is hidden, not disabled**, until the host has the game. | A disabled tile promises something that the user cannot fix on the panel. | F23d |
| 2026-12-24 | **F23d pressed game keys are filled with the accent**, not covered by the usual state layer. | A thumb hides most of the key, and the light layer cannot be seen around it. | Pending Gate 2 |
| 2026-12-23 | **F23d the tile of Caro is named after the game**. It was Games. The ID `NN_CHAT_APP_GAMES` stays. | Games and Game side by side mean the same. | F23d |
| 2026-12-23 | **F23a no games list**. Games in the launcher opens Caro directly. | A list with one entry is an extra tap. Add it with the second game. | F23a |

---

## 20. Glossary

- **Design token**: a named design variable; 3 tiers primitive / semantic / component.
- **Mode**: a set of replacement token values per theme (dark/light) or platform (web/embedded).
- **DTCG**: the token format of the W3C Design Tokens Community Group.
- **Widget**: a UI component that knows nothing about devices/data; it only receives props.
- **Module**: composes widgets + binds device data + statechart.
- **BEM**: Block – Element – Modifier, a naming convention.
- **State layer**: an opacity overlay expressing pressed/hover/selected.
- **Statechart**: a component's state diagram; it is the spec, the logic and the test cases at once.
- **Desired / reported state**: the state the user wants vs the state the device reports.
- **Specimen**: a screen/page showing every widget × modifier × state for review and screenshot comparison.
- **Visual regression**: comparing screenshots against baselines to catch unintended changes.
- **OOUX**: Object-Oriented UX — designing around data objects (devices) shared across all platforms.
- **ISA-101**: the industrial standard for high-performance HMI design.
- **Keyline**: icon construction shapes (circle/square/rectangle) that keep visual weight even.
- **RFC**: a short written proposal before adding a new component.
