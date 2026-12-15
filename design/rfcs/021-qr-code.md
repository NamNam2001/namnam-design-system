# RFC 021: QrCode

Status: draft (Gate 2: specimen review)      Type: E (new widget)

**Problem.** Pairing the panel with the phone app, joining its setup Wi-Fi and opening a support page all start with "scan this". Typing a long link or a Wi-Fi password on a phone is slow and error-prone; a QR code is the standard bridge.

**Why not use an existing one.** No widget draws a machine-readable code. An image made elsewhere would not follow the theme rules, would not change with the data (one-time pairing codes) and would not match what the panel draws with `lv_qrcode`.

**Where it is used (≥ 2 places).** Settings → Connect the app (pairing), first-run setup (join the panel's setup Wi-Fi), About → support page.

**Anatomy (BEM).** `nn-qr-code` (`<figure>`):
- `__plate`: the light square, `qr-code.size` (mode token `control.qr-size`: 176 / 264 / 256 px), square on the glass, a 1 px `border.default` edge, `radius.md`. The 4-module quiet zone is inside it.
- `__code`: `<svg role=img>` named by `label`; `__modules`: one path of the dark modules.
- `__text` (`<figcaption>`): `__caption` (what scanning does) and `__meta` (the same thing to type by hand).
- `__action`: the Refresh button (secondary, sm), only when expired.

**States.** `[aria-busy='true']` (loading: a Spinner on the plate, the code hidden), `[data-expired]` (dimmed code, the caption says it expired, meta hidden, Refresh shown). No interaction states: the code itself is not a control.

**Behavior.**
- **Encoder:** written from ISO/IEC 18004 in `widgets.js` (`NN.qrEncode`): byte mode (UTF-8), versions 1–40, error correction L / M / Q / H (default M, raised when it costs no extra modules), the mask with the lowest penalty. `npm run test:qr` builds the qrcodegen that LVGL 9 ships (the encoder inside `lv_qrcode`) and compares 197 codes module for module (every level, versions 1–40, UTF-8 Vietnamese, Wi-Fi join strings): 0 mismatches. LVGL ships an older qrcodegen whose finder-like penalty differs from today's upstream; the web follows LVGL's, so both pick the same mask and draw the same code.
- **Colors:** dark modules on a light plate in **both** themes (new semantic `scan.plate` = white, `scan.module` = gray 950). Many phone scanners do not read inverted (light-on-dark) codes.
- **Whole pixels per module:** the code is drawn at the largest multiple of (modules + 8) that fits the plate, centered, `shape-rendering: crispEdges`, like `lv_qrcode_set_size` with an integer scale. A longer text means more, smaller modules on the same plate.
- **Never the code alone:** a caption says what scanning does; meta gives the same thing to type (a pairing number, a network name).
- **Expired:** one-time pairing codes expire. The code is dimmed (not audited on purpose: it must not be scanned), the caption says "This code has expired", Refresh calls `onRefresh(el)`; the caller shows loading, then `setData` / `setMeta` / `setState('ready')`.
- **Too long:** text that does not fit version 40 draws an empty plate and warns in the console: a programming error, not a user state.

**A11y.** `<figure>` + `<figcaption>`; the code is `role=img` named by `label` (default "QR code" / "Mã QR"). The meta text carries the same information for anyone who cannot scan.

**New tokens.** Semantic `scan.plate`, `scan.module` (both themes); mode `control.qr-size`; component `qr-code.*`. 5 contrast pairs (modules on the plate ≥ 7:1, caption and meta text on surface and canvas), all pass.

**Platform notes (LVGL).** `lv_qrcode` (same encoder, so the same modules): `lv_qrcode_set_size` to a whole multiple of (modules + 8), `lv_qrcode_set_dark_color` / `set_light_color` from `scan.*`, `lv_qrcode_set_quiet_zone(true)`; two labels under it; an `lv_spinner` while loading. `lv_qrcode` encodes with `qrcodegen_encodeBinary`, the same byte mode.

**Open for review (provisional choices).**
1. **Plate size:** 176 / 264 / 256 px. Big enough for version ≤ 6 at arm's length; should pairing links be kept short to stay there?
2. **A white plate on the dark theme** is bright at night. Keep it (scanners need it), or dim the screen's other content while the code is shown?
3. **Wi-Fi password in the meta line** (the specimen shows it in clear text). Show it, hide it behind a "Show" button, or leave it to the code only?
4. **Expired code:** dimmed in place (now), or replaced by an empty plate with the Refresh button on it?
