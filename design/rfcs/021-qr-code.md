# RFC 021: QrCode

Status: Approved (2026-12-17) Type: E (new widget)

**Problem.** A support case number or product guide link can be long and difficult to transcribe.

**Why a widget.** Generate a machine-readable code from the current value and match the LVGL encoder across themes.

**Examples.** A temporary support case link and a permanent product guide link.

**Anatomy (BEM).** `nn-qr-code` (`<figure>`):
- `__plate`: the light square, `qr-code.size` (mode token `control.qr-size`: 176 / 264 / 256 px), square on the glass, a 1 px `border.default` edge, `radius.md`. The 4-module quiet zone is inside it.
- `__code`: `<svg role=img>` named by `label`; `__modules`: one path of the dark modules.
- `__text` (`<figcaption>`): `__caption` (what scanning does) and `__meta` (the same thing to type by hand).
- `__action`: the Refresh button (secondary, sm), only when expired.

**States.** `[aria-busy='true']` (loading: a Spinner on the plate, the code hidden), `[data-expired]` (dimmed code, the caption says it expired, meta hidden, Refresh shown). No interaction states: the code itself is not a control.

**Behavior.**
- **Encoder:** written from ISO/IEC 18004 in `widgets.js` (`NN.qrEncode`): byte mode (UTF-8), versions 1–40, error correction L / M / Q / H (default M, raised when it costs no extra modules), the mask with the lowest penalty. `npm run test:qr` builds the qrcodegen that LVGL 9 ships (the encoder inside `lv_qrcode`) and compares 197 codes module for module (every level, versions 1–40, UTF-8 Vietnamese, support links): 0 mismatches. LVGL ships an older qrcodegen whose finder-like penalty differs from today's upstream; the web follows LVGL's, so both pick the same mask and draw the same code.
- **Colors:** dark modules on a light plate in **both** themes (new semantic `scan.plate` = white, `scan.module` = gray 950). Many scanners do not read inverted (light-on-dark) codes.
- **Whole pixels per module:** the code is drawn at the largest multiple of (modules + 8) that fits the plate, centered, `shape-rendering: crispEdges`, like `lv_qrcode_set_size` with an integer scale. A longer text means more, smaller modules on the same plate.
- **Never the code alone:** a caption says what scanning does; meta gives the same thing to type (a case number or short link).
- **Expired:** temporary support codes expire. The code is dimmed (not audited on purpose: it must not be scanned), the caption says "This code has expired", Refresh calls `onRefresh(el)`; the caller shows loading, then `setData` / `setMeta` / `setState('ready')`.
- **Too long:** text that does not fit version 40 draws an empty plate and warns in the console: a programming error, not a user state.

**A11y.** `<figure>` + `<figcaption>`; the code is `role=img` named by `label` (default "QR code" / "Mã QR"). The meta text carries the same information for anyone who cannot scan.

**New tokens.** Semantic `scan.plate`, `scan.module` (both themes); mode `control.qr-size`; component `qr-code.*`. 5 contrast pairs (modules on the plate ≥ 7:1, caption and meta text on surface and canvas), all pass.

**Platform notes (LVGL).** `lv_qrcode` (same encoder, so the same modules): `lv_qrcode_set_size` to a whole multiple of (modules + 8), `lv_qrcode_set_dark_color` / `set_light_color` from `scan.*`, `lv_qrcode_set_quiet_zone(true)`; two labels under it; an `lv_spinner` while loading. `lv_qrcode` encodes with `qrcodegen_encodeBinary`, the same byte mode.

**Open for review (provisional choices).**
1. **Plate size:** 176 / 264 / 256 px. Big enough for version ≤ 6 at arm's length; should support links be kept short to stay there?
2. **A white plate on the dark theme** is bright at night. Keep it (scanners need it), or dim the screen's other content while the code is shown?
3. **Expired code:** dimmed in place (now), or replaced by an empty plate with the Refresh button on it?
