# Production checklist

The release target is the complete panel UI packaged as the [`ui-embedded` ESP-IDF component](../ui-embedded/). It includes LVGL widgets, modules and screens, a shared data contract, and the hardware interfaces the firmware implements. [PLAYBOOK §13 and §15–16](PLAYBOOK.md) define the platform constraints, audits, and review gates.

## P0 baseline

Starting revision: `6235307`. The commands below use Node.js 18 or later, CMake, a C compiler, and installed Chrome with the repository's Playwright dependency. The simulator uses LVGL v9.6.0. Run the simulator before parity and QR so the reference data and configured LVGL source are available.

| Check | Baseline evidence |
|---|---|
| `npm run verify` | Strict token contrast, design lint, Figma sync, browser geometry across web and both embedded modes, and pattern scenarios. |
| `npm run sim` | 94 behavior and audit-rule checks passed. All 14 specimen/theme renders passed hit-area, overlap, containment, and overflow audits at 1024×600. PNGs and `fonts.json` are written to `ui-embedded/sim/out/`. |
| `npm run test:parity` | 128 cases across Button, Toggle, Slider, Setpoint, List, and DeviceCard, with zero differences under the audit tolerances. The web comparison uses the 7-inch mode and English. |
| `npm run test:qr` | 197 codes spanning QR versions 1–40, with zero differences against the encoder in LVGL. The simulator records the LVGL source used by the QR reference check for local and FetchContent builds. |

The 7-inch dark and light renders showed complete state tables, aligned Setpoint rows and List dividers, and status color limited to the DeviceCard status row. A separate 800×480 LVGL probe used the existing specimen layouts with the 4.3-inch token tables. Slider passed in both themes. Button, Toggle, Setpoint, List, and both DeviceCard pages reported clipping or containment findings. The Setpoint reading and live DeviceCard value suffix visibly clip, and lower specimen rows extend below the frame. Native 4.3-inch specimen layout and LVGL parity coverage are open before release.

## Implementation checklist

| Task | Acceptance evidence | Status |
|---|---|---|
| P0 | Baseline commands, dark/light render inspection, and this checklist | Done |
| P1 | [Device, area and alarm contract](../design/contracts/panel-data.spec.md) with JSON Schema, matching C model, mock web transport, and desired-to-reported command paths for acknowledgment, error, timeout and offline | Ready for review |
| P2 | LVGL Badge, StatusDot, StatusBar and NavRail with behaviour tests, geometry audits, and parity at 7" and 4.3" | Ready for review |
| P3 | LVGL Banner, Toast and Dialog with behaviour tests, geometry audits, and parity at 7" and 4.3" | Ready for review |
| P4 | LVGL AlarmCenter, ConnectionState and AppShell with pure C scenario coverage, web scenario drift check and audited dark/light specimens at both sizes | Ready for review |
| P5 | Generic display, touch, backlight, wall-clock and P1 transport HAL with a simulator mock. LVGL Home, both-size web parity and single-precision model sync | Ready for review |
| T5 | [Chatbot screens](../design/screens/chatbot.html), [adapter](../ui-embedded/modules/chatbot/README.md), TranscriptBubble, Progress, Spinner, EmptyState, SegmentedControl and standalone Wi-Fi setup | T5d pending Gate 3 |
| P6 | Remaining LVGL Skeleton, Checkbox and Stepper | Open |
| P7 | LVGL Input and Keyboard/Keypad | Open |
| P8 | Remaining LVGL Sheet, Picker and Calendar | Open |
| P9 | LVGL StatTile, Sparkline and Arc | Open |
| P10 | LVGL IdleFace and Idle module with backlight through the HAL | Open |
| P11 | LVGL Alarms, Area, Devices and Settings, with navigation through AppShell and every web panel scenario reproduced | Open |
| P12 | Measure memory and frame time against §13, check the ESP-IDF component with `idf.py` where available, finish C localization, verify error/offline paths, and close this checklist | Open |

For each port, record the actual LVGL source in the spec. Use runtime tokens and public LVGL APIs, add a specimen through `nn_specimen_kit`, and verify behavior and web parity. Record both panel sizes and both themes in the visual evidence. Before release, exercise native 4.3-inch geometry and parity and verify that Vietnamese copy fits in the simulator.

## Open decisions for Nam

| Decision | Provisional baseline |
|---|---|
| Device domain (§18 Q4) | Generic building and home control. HVAC power, mode, setpoint, fan and measured temperature. Lights with on/off and dimmer level, relays/switches, and temperature, humidity and CO₂ sensors grouped by area. |
| Default theme (§18 Q3) | Dark. Confirm against the installation environment. |
| 7-inch touch target (§18 Q10) | Keep `hit-area.min` at 48 px until board review. Confirm physical touch size and edge accuracy. |
| Command feedback (§18 Q11) | Keep the current pending indicator and timeout. Confirm whether the timeout should vary by transport. |
| Gate 2 follow-ups | Port pending widgets and modules from their current specs. Record any changes from review as follow-up work. |
| Font (§18 Q5) | LVGL's built-in Montserrat for English on the panel. Validate Vietnamese layout in the simulator and select and license the panel font before Vietnamese ships. |

## Hardware and release handoff

- [ ] Nam confirms the exact panel model and RGB timing for the production board.
- [ ] Nam brings up the ESP32-S31 and reviews color, readability, touch accuracy and frame rate against the simulator evidence.
- [ ] Nam selects the Vietnamese font and confirms its licence.
- [ ] Nam completes Gate 2 approvals and resolves the provisional decisions above.
- [ ] Firmware owners implement and validate the real device transport and protocol.
- [ ] The release owner pushes and merges the reviewed changes.
