# RFC 023: Expressive layer (assistant character, app icons, launcher)

Status: draft (Gate 1: direction review by the product owner)      Type: D (modify philosophy, §1) + F (pattern)

**Problem.** NamNam now ships on a consumer voice assistant (ESP32-S31-Korvo-1, 7" 800×480), not only on control
panels. The product owner finds the current UI correct but plain: every launcher app is the same neutral button with
a one-colour glyph and a label, the assistant has no face, and nothing feels alive. References the owner pointed at:
Loa Ting (tinggg.app: a mascot whose face reacts while listening/thinking/speaking, a launcher grid, a now-playing
pill, a night clock) and a phone-style home screen on a small ESP32 panel (tinted squircle app icons with white
glyphs, page dots, a dock). Calm Control (§1.3) forbids decorative colour, attention-seeking animation and
glass, so these cannot be added without changing the philosophy.

**Why not use an existing one.** There is no assistant character, no app-identity colour and no launcher pattern in
the system. Reusing `nn-button` for app tiles is what makes the launcher look like a settings panel.

**Decision proposed: keep Calm Control, add a bounded expressive layer.**

1. **Positioning (§1.1), added for the assistant product line:** "a friendly, calm, trustworthy assistant". The
   instrument positioning stays for control and alarm surfaces.
2. **The four principles stay unchanged** (clear state, instant feedback, meaningful colour, one geometric rule).
3. **Where expression is allowed (and only there):** the launcher and app icons, the Home pages, the assistant
   character (Chat, splash, wake, a few event moments), the now-playing pill, the night clock.
   Everywhere else (settings, controls, device state, alarms) stays exactly as today.
4. **What the layer may use that §1.3 forbids elsewhere:** app-identity colours, one soft gradient per surface,
   character animation tied to voice state, a translucent dock. Still forbidden everywhere: real blur, large
   shadows, blinking (except critical alarms), copying another product's icons, mascot or trade dress.
5. **Status colours keep their meaning:** red and yellow are never app-identity colours.

**Where it is used (≥ 2 places).** Launcher, Home, Chat (assistant), splash/wake, now-playing pill, night mode.

## Parts

### A. App icon (`nn-app-icon`)
- Anatomy: `nn-app-icon` (squircle tile), `__glyph` (Material Symbols Rounded, **filled**, white), `__label` (below,
  max 2 lines, centred), optional `__badge` (count, uses the existing badge).
- Size: 7" tile ≈ 96 px (target ≥ 64 px, label below), radius from the scale (`radius.xl` or a new `radius.app`),
  glyph ≈ 50% of the tile.
- Colour: one `app.<id>` identity token per app from a new **app palette** (8–10 hues, tuned for white-glyph contrast
  ≥ 3:1 in both themes; no hue reused for status red/yellow). Optional subtle top-to-bottom tint (same hue, ±6% L)
  as the one allowed gradient.
- States: pressed = scale 0.96 + state layer (§6.1, 100 ms), disabled = 38% opacity. No hover on embedded.

### B. Launcher pattern
- 7": 5 columns × 2 rows per page, page dots below (current page filled), swipe between pages (already in T16).
- **Dock** (optional, 4 favourite apps) at the bottom: translucent surface = `bg.surface` at ~70% opacity + 1 px
  light border (fake glass, no blur), fixed across pages.
- **App list clean-up:** Volume, Brightness and Mute leave the launcher (they live in the pull-down panel). Real apps
  only: Chat, Weather, Calendar, Clock/Alarm, Settings, Wi-Fi, plus Music/Timer when they exist.
- Background: NamNam dark gradient by default; a user photo is a later option and must get a dark scrim so labels
  keep 4.5:1.

### C. Assistant character (`nn-assistant`)
- An original NamNam character (to be designed; not Ting, not Siri/Gemini orbs copied 1:1): a simple geometric face
  or orb built from the geometric scale, so it can be drawn with LVGL primitives (arcs, rounded rects), no bitmaps.
- States mapped 1:1 to device voice state: idle (slow breathe, ≤ 1 cycle / 4 s), listening (reacts to mic level),
  thinking (gentle loop), speaking (reacts to TTS level), error/offline (static, with text: state never by animation
  alone, principle 1).
- A few expressions (happy, sorry, sleepy) chosen from the reply sentiment the server already has.
- Motion budget: ≤ 30 fps, partial redraw of the character area only; stops when the screen dims.

### D. Now-playing pill and night clock
- Pill: floating at the top edge for music, timer, FM; tap opens the source. Uses the app's identity colour.
- Night clock: large dim clock (warm, low luminance) + next alarm only; entered by schedule or ambient rule.

## New tokens
App palette `color.app.*` (primitive + per-theme semantic), `radius.app`, `size.app-icon` (mode: 7in / 4in3 / web),
`opacity.dock`, `motion.assistant.*` (breathe, listen, think, speak).

## A11y
Labels always visible under icons; glyph + label, never colour alone; white glyph on tile ≥ 3:1, label on background
≥ 4.5:1 in both themes; touch target ≥ 64 px on 7"; reduced-motion setting turns the character into static states.

## Platform notes
LVGL: tiles are rounded rects + a font glyph (cheap); gradient via `bg_grad`; dock = opacity + border; character =
primitives animated with `lv_anim`, invalidating only its area. Photo wallpapers: JPEG decode to PSRAM once.
Web: same tokens; may add hover.

## Breaking change
Launcher look changes (behaviour and routes unchanged). Firmware follows after Gate 2 via the usual sync.

## Plan (after approval of the direction)
1. Gate 1 (this RFC): owner approves the direction and the scope list above.
2. Specimens: launcher current vs new (light + dark, 7"), app palette sheet, assistant character state board.
3. Gate 2: owner reviews specimens; then LVGL widgets + sim tests; then firmware sync (T18/T21).

## Open questions for the owner
1. Character: face (eyes/mouth) or abstract orb/waveform?
2. Dock: yes or no?
3. Wallpaper: gradient only for now, photo later?

## References
Calm Control (§1), ISA-101 (status colour), Apple HIG (icon grid, legibility), Material Symbols (filled axis),
Loa Ting screens (tinggg.app/screens, pattern reference only), owner's screenshot of a phone-style ESP32 launcher
(pattern reference only).
