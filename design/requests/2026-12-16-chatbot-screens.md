# T3: ESP32-S31 chatbot screens

Requested by: firmware plan, milestone M1 (F1, F6, F9)

Date: 2026-12-16

Type: G (four new screens) · Size: M · Status: Gate 1 approved by the owner on 2026-12-16

**Problem and purpose.** Give the owner a glanceable clock, visible feedback during a voice conversation, and a way to set up and maintain the device from its panel.

**Who uses it, where.** The owner first sets up Wi-Fi with a phone, then glances at the device from nearby and uses touch or voice for everyday interaction.

**Scope.** [Home-clock](../screens/home-clock.spec.md), [Chat](../screens/chat.spec.md), [Chatbot Settings](../screens/chatbot-settings.spec.md), and [Wi-Fi setup](../screens/wifi-setup.spec.md), including their shared frame, data needs, and missing parts.

**Out of scope.** Screen compositions, widget and module implementation, LVGL ports, token edits, and firmware or server contract changes. OTA appears only as status for a firmware-initiated operation.

**Constraints and safety.** Confirm re-provisioning because it can interrupt the current connection. During a provisioning attempt, activation, or upgrade, show progress or the current phase and lock conflicting actions. Local settings remain usable during an ordinary network outage.

**Data.** Sources are the firmware repo's `docs/PLAN.md` (T4, T6, T7), `docs/HARDWARE.md`, and draft `docs/ARCHITECTURE.md`, plus the task brief for the assistant phases. The specs describe needed UI inputs and intents. The firmware lead confirms available events, timeouts, provisioning outcomes and settings persistence at review.

**Platform.** ESP32-S31-Korvo-1, native 800×480 landscape (`embedded-4in3`), touch navigation, no software backlight control. PLAY requests push-to-talk, SET requests Wi-Fi setup, and VOL− / VOL+ change device volume. The firmware owns key gestures. The keys send product intents without moving UI focus, in keeping with PLAYBOOK §18 Q2.

**Done criteria.** All four specs cover the §16.18 fields and both locales. Each entry and exit has a destination, each long-running state has an outcome, and each missing part has a follow-up path. Submit the brief and specs to the design and firmware leads at Gate 1.

## Classification (§16.6)

1. **Tokens.** Existing mode, type, spacing, status and QR roles cover the proposed layouts. The bubble widget may need component aliases at its own review.
2. **Missing parts.** Yes. The impact table records new widgets and modules (E/D/F), icon work (C), and existing widgets awaiting LVGL ports.
3. **Data contract.** The building-control P1 contract stays out of this flow. The firmware lead reviews the chatbot data dependencies at Gate 1. Any new or changed firmware/server contract goes through H separately.
4. **Impact.** Four screens, one platform. Shared concerns are routing, connection and assistant status, locale, and operation locks. Existing building-control screens keep their own frame.
5. **Risk and reversibility.** Re-provisioning can interrupt service and replace saved credentials. It has a confirmation Dialog and statechart. The design and firmware leads review replacement, cancellation and recovery. Upgrade is read-only in this UI.

## Shared frame and navigation

Use existing StatusBar and NavRail in a chatbot shell. The fixed top bar shows Wi-Fi status in words and an icon. On other screens it can show the short clock when valid. Home-clock carries the only clock on its screen. The rail has three destinations, **Home / Trang chủ**, **Chat / Trò chuyện**, and **Settings / Cài đặt**. The rail preserves height for the transcript and settings rows. With current tokens, the top bar uses 64 of 480 pixels, leaving 416. The rail takes about 121 of 800 pixels including padding and border, before content padding. Three items plus padding and gaps fit under the bar. These are layout estimates from tokens for review.

The existing AppShell demonstrates persistent slots. Its LVGL destination list, AlarmCenter and controller-link lock are building-control specific. Reuse the presentation widgets and ConnectionState's labeled reconnecting/offline presentation. The chatbot shell owns routing and projects separate Wi-Fi association, assistant reachability, and provisioning/upgrade state. Wi-Fi can be connected while Chat is offline. Lock only the affected actions during an ordinary outage, and reserve the rail's disabled state for the guarded flows below.

Status labels (EN / VI) include “Wi-Fi connected” / “Đã kết nối Wi-Fi”, “Reconnecting…” / “Đang kết nối lại…”, “Wi-Fi offline” / “Wi-Fi ngoại tuyến”, “Activating…” / “Đang kích hoạt…”, and “Updating…” / “Đang cập nhật…”. Reuse the catalog where the meaning matches and add the remaining strings at composition. Check “Đang kết nối lại…” alongside the localized short date without truncating the connection state.

| From | Event | Destination or visible result |
|---|---|---|
| Boot | Saved network available or reconnecting | Home-clock. On ordinary link loss, keep Home-clock and let the user open Settings. |
| Boot | Firmware requires first-run provisioning | Wi-Fi setup, with Settings selected and the rail locked until setup completes. |
| Home-clock, Chat, Settings | Tap a rail destination while navigation is allowed | Open that destination. Opening Chat from the rail leaves the microphone in the firmware-reported state. |
| Any unlocked screen | Accepted wake word or PLAY input | Chat when the firmware starts a session. Setup and upgrade have priority. |
| Home-clock, Chat, Settings | SET provisioning gesture accepted by firmware | Open the same re-provision confirmation used by Settings. Decline returns to the initiating screen. |
| Settings | Confirm Wi-Fi setup | Wi-Fi setup, with Settings selected. Back or Settings reselect returns to Settings when the attempt can be left. |
| Chat | Inactivity deadline while Idle | Home-clock. During a turn or interrupt in flight the rail is locked. |
| Wi-Fi setup | Continue after confirmed join | Home-clock on first run, Settings after re-provisioning. Cancel after firmware confirms teardown returns to the initiating screen for re-provisioning. |
| Any screen | Firmware reports activation or upgrade | Keep current route and show the operation's status in the shell. Disable conflicting navigation, voice and setup intents until it settles. If setup is active, its local progress area carries the operation. |

Use the token-based minimum hit area and control heights, with one target per row. Keep normal surfaces neutral in both themes. Show abnormal state in the affected status icon and an adjacent label. Keep persistent feedback outside scroll areas when it governs an available action.

## Have / missing impact analysis

| Screen part | NamNam has | Missing or follow-up after Gate 1 |
|---|---|---|
| Shared frame and routing | StatusBar, NavRail and the AppShell slot pattern (RFCs 004/005/010). StatusBar and NavRail have P2 LVGL ports. | F: chatbot shell, route guards, and network projection for Wi-Fi and assistant service. Confirm behavior with T6/T7. |
| Connection and operation feedback | ConnectionState (P4, controller model), StatusDot, Banner, Dialog and Toast (P2/P3). Progress, Spinner and EmptyState web specimens (RFCs 006/008). | F: bind product connectivity without coupling local settings to the assistant. P6/T5: ports for Progress, Spinner and EmptyState. |
| Home time, date, lunar date and weather | `type.idle-clock`, title/body/caption roles, StatusDot and standard layout tokens. IdleFace (RFC 022) demonstrates clock typography. | F: Home data projection from T4. Compose read-only clock/weather text and icon rows with existing tokens. IdleFace's full-frame wake cover and backlight lifecycle are outside this composition. |
| Chat transcript and turn status | List as a scroll reference, StatusDot, Button and Banner as shipped patterns with ports. Existing semantic surface, spacing, radius and body roles. | E: transcript bubble with role, wrapping and partial/interrupted presentation. F: Chat session and transcript model, including update ordering and inactivity. T5 ports the approved widget. |
| Settings rows and controls | List/ListItem, Slider, Dialog and Toast have ports. SegmentedControl is available on web (RFC 009). | P6/T5: SegmentedControl port. F: preferences binding, desired/reported values and rollback, including physical volume changes. |
| Wi-Fi setup | QrCode, Progress, Spinner and EmptyState have web specimens. Button and Dialog have ports. Existing `scan.*`, `control.qr-size` and feedback tokens. | P6/P8/T5: ports for feedback widgets and QrCode. F/T7: softAP/BluFi flow, method switching, cancellation and firmware-confirmed results. |
| Icons | Material Symbols Rounded on web and embedded placeholders for system icons. | C: embedded chat, microphone and stop glyphs. Weather glyphs for clear, partly cloudy, cloudy, rain, storm, fog, snow and unknown conditions. Confirm the condition mapping with T4. Verify Home, Settings, back, Wi-Fi/reconnecting/offline and feedback glyphs for the chosen embedded icon export. Use text for BLE. |
| Typography and tokens | Theme and `embedded-4in3` tables, EN/VI glyph inventory (§13.1) and token roles for all four layouts. | Vietnamese faces and the idle-clock face need conversion/measurement. Verify tabular digits and coverage for dynamic text. Evaluate component aliases in the transcript widget RFC. |

Port and review status follows [PRODUCTION](../../docs/PRODUCTION.md). The specs are the Gate 1 deliverable. Composition and browser simulation of the four screens belong to §16.13 step 5.
