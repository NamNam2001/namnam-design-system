# Quick controls

Gate 1 approved · ISA-101 level 2 · embedded-4in3 · [Contract, flow and gestures](../features/assistant-navigation.spec.md) · [Preview](assistant-nav.html?scene=Controls)

Adjust speaker and display without leaving the current task. The top panel covers part of the route with an inert, dimmed remainder large enough to dismiss. The header shows local time, assistant status and a close Button. No battery indicator. Two labeled Sliders show percent. A Toggle shows output mute independently. The Theme ListItem occupies the former Screen off position. It shows an icon and the reported mode, and Auto adds Dark now or Light now.

- Pull down from the top except during keyboard entry. The panel can cover either Home page, launcher, Chat, Settings or a setup list. Swipe up, tap the exposed area, use close or Back (Escape in HTML). Restore the same origin. Never act on the background tap.
- YouTube and TV lists behave like any route: the keyboard keeps its contacts, and closing returns to the same list, query and scroll position. Over playing video the panel replaces the player controls while picture and sound continue. The exposed video stays undimmed, because a scrim would have to be blended into every frame. Brightness shows Unavailable there, since the software dimmer does not reach the video. Wi-Fi leaves the media app.
- Render device reports from the feature contract. On drag preview a value, request once at release, show Saving and block repeat input for that key. An accepted report updates the value. Refusal or timeout restores the last report and shows an error. Unknown values show Unavailable and stay disabled. Fixed brightness stays unavailable. The panel owns no persistent state.
- Show signal, link state and literal SSID, with ellipsis for a long name. Test a 32-byte SSID. Reconnecting and offline use an icon and text. Local preferences still work. Tap Wi-Fi for the [T5d warning and setup](wifi-setup.spec.md). Keep the Wi-Fi tile enabled during a voice turn. If setup is already open, return to it without starting a second scan. Disable the tile during activation or upgrade.
- Tap Theme to request Dark → Light → Auto → Dark. Keep the reported mode
  visible and disable the tile while Saving. Unknown mode stays unavailable.
  The panel has no copy of the clock schedule or persisted mode. The software
  dimmer covers the panel and all other layers in both appearances.
- English device labels include Volume, Brightness, Mute and Theme. Vietnamese review labels include Âm lượng, Độ sáng, Tắt tiếng and Giao diện. Format percentages by locale.

Review open over Home and Chat, muted, offline, missing reports, save failure, timeout and dismissal in each theme. On 800×480 keep the sliders horizontal and all actions visible together.
