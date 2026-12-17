# RFC 027 · Wi-Fi setup

Type F. Original Gate 2 approved 2026-12-17. T5d revises native provisioning under the owner's on-device entry decision, pending coordinator Gate 3.

The [screen statechart](../screens/wifi-setup.spec.md) replaces phone methods with scan, selection, hidden SSID entry and an Advanced endpoint editor. Reuse List, Button, Progress and EmptyState with a token-styled LVGL text field and keyboard. Keep the first-run lock and re-provisioning confirmation. Each command has an independent ID. Only matching firmware outcomes can commit the network or endpoint. The [v2 contract](../../ui-embedded/modules/chatbot/README.md) is breaking for T7. P1 is unaffected.

The original web prototype documents T3. Native simulator actions and screenshots cover the replacement, with cross-renderer checks for shared shell and feedback states.
