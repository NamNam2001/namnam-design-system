# Quick controls

Gate 1 approved · ISA-101 level 2 · embedded-4in3 · [Contract, flow and gestures](../features/assistant-navigation.spec.md) · [Preview](assistant-nav.html?scene=Controls)

Adjust speaker and display without leaving the current task. The top panel covers part of the route with an inert, dimmed remainder large enough to dismiss. The header shows local time, assistant status and a close Button. No battery indicator. Two labeled Sliders show percent. A Toggle shows output mute independently. Wi-Fi and Screen off are ListItems. Screen off stays marked unavailable and sends nothing.

- Pull down from the top except during keyboard entry. The panel can cover either Home page, launcher, Chat, Settings or a setup list. Swipe up, tap the exposed area, use close or Back (Escape in HTML). Restore the same origin. Never act on the background tap.
- Render device reports from the feature contract. On drag preview a value, request once at release, show Saving and block repeat input for that key. An accepted report updates the value. Refusal or timeout restores the last report and shows an error. Unknown values show Unavailable and stay disabled. Fixed brightness stays unavailable. The panel owns no persistent state.
- Show signal, link state and literal SSID, with ellipsis for a long name. Test a 32-byte SSID. Reconnecting and offline use an icon and text. Local preferences still work. Tap Wi-Fi for the [T5d warning and setup](wifi-setup.spec.md). Keep the Wi-Fi tile enabled during a voice turn. If setup is already open, return to it without starting a second scan. Disable the tile during activation or upgrade.
- English device labels include Volume, Brightness, Mute and Screen off. Vietnamese review labels include Âm lượng, Độ sáng, Tắt tiếng and Tắt màn hình. Format percentages by locale.

Review open over Home and Chat, muted, offline, missing reports, save failure, timeout and dismissal in each theme. On 800×480 keep the sliders horizontal and all actions visible together.
