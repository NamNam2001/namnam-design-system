# Screen: Chatbot Settings

Status: Gate 1 approved by the owner on 2026-12-16

Brief: [T3 chatbot screens and shared navigation](../requests/2026-12-16-chatbot-screens.md)

ISA-101 level: 3 detail · Platform: embedded-4in3

**T5d device profile.** Assistant ships English chrome and Vietnamese message support. The language selector remains in design previews only. Confirming the Wi-Fi row starts an on-device network scan. Advanced in that list opens the server URL editor.

**Purpose.** Let the owner inspect and re-provision Wi-Fi, adjust speaker volume, change the panel language and find the firmware version.

**Structure.** Chatbot shell › StatusBar › full-width Settings view › shared bottom bar with Chat, Home, Calendar and Apps. The top edge opens quick controls with the same reported volume and pending request as Settings. The middle column scrolls independently.

1. **Wi-Fi.** One interactive ListItem with network name, connection state and “Set up Wi-Fi” action label. The row is the target and opens the confirmation Dialog. The name identifies the current network while associated. If disconnected, label the last configured network explicitly.
2. **Volume.** Slider with the reported percentage beside its label. Keep the containing row passive so the slider is the only target.
3. **Language.** SegmentedControl with autonyms “English” and “Tiếng Việt”. It changes panel copy and formatting. Confirm any effect on speech locale with the product owner.
4. **About.** Read-only model and firmware version rows. Permit wrapping of long version identifiers.

**Navigation.** Open from the bottom bar or Apps. Home and Chat are sibling destinations. Confirm “Set up Wi-Fi” to open [Wi-Fi setup](wifi-setup.spec.md). Cancel keeps the current screen. The SET key can reach the same confirmation from the other unlocked screens. Wi-Fi setup returns to Settings after successful re-provisioning.

**Data.**

| Field | Source | Desired vs reported |
|---|---|---|
| Associated SSID, optional saved SSID, Wi-Fi phase | Firmware network status (T7) | Read-only here. A tap requests setup. The confirmed outcome changes the network report. |
| Speaker volume and allowed range/step | Firmware audio service | Slider preview is desired. A matching result or current authoritative report settles the displayed volume. VOL− / VOL+ and other firmware volume changes update the reported value. |
| Panel locale | Firmware preferences, EN default | Select a desired locale, then apply it across the shell and screen after confirmation. The saved locale is reported on the next boot. |
| Device name/model and firmware version | Local firmware build metadata | Read-only. Version is a literal identifier. |

**Screen states.**

- **Loading:** let independent sections settle. Keep pending metadata and preference rows labeled, with controls disabled until their reported values arrive.
- **Ready / empty:** show saved settings. Show “No network configured” if the saved SSID is absent. “Version unavailable” covers absent build metadata.
- **Pending:** keep the desired volume/locale separate from the reported value. Affected controls show “Saving…” and reject duplicate changes until settled.
- **Error or timeout:** restore the latest reported value and give localized feedback. Retrying uses the same control. Older replies cannot settle a newer action.
- **Offline:** show the Wi-Fi condition and any saved SSID. Volume, language, About and setup remain available from local services.
- **Long-running:** use the shell's status and locks for activation or upgrade. Wi-Fi provisioning has its own screen.

**Long-flow statechart.** Local preference: reported → completed touch intent → pending / desired → matching confirmation → reported. Refused or timed out → latest reported value + message. Keep the most recent reported volume as the rollback value if a hardware-key update arrives while a request is pending. The Wi-Fi flow is confirmation → setup, or cancel → original screen.

**Safety rules.** Confirm re-provisioning with a Dialog because the active connection can drop. Default focus where applicable goes to Cancel. Accept one completed slider change when a drag ends, with interim values shown as preview. Apply a range and step supplied by firmware. Recovery after a failed setting uses the latest reported value. About provides version information only.

**Widgets used.** List/ListItem, Slider, Dialog, Toast and the shared StatusBar and bottom bar (have with ports). SegmentedControl has a web specimen and a pending P6 port. The preferences binding is a follow-up in the brief.

**Content.**

| English | Vietnamese |
|---|---|
| Settings / Wi-Fi / Set up Wi-Fi | Cài đặt / Wi-Fi / Thiết lập Wi-Fi |
| Connected / Saved network / No network configured | Đã kết nối / Mạng đã lưu / Chưa thiết lập mạng |
| Volume / Language / About / Firmware version | Âm lượng / Ngôn ngữ / Giới thiệu / Phiên bản phần mềm |
| Version unavailable / Loading settings… | Chưa có phiên bản / Đang tải cài đặt… |
| Saving… / Could not save. Try again. | Đang lưu… / Không thể lưu. Hãy thử lại. |
| Set up Wi-Fi? / The current connection may be interrupted. / Cancel | Thiết lập Wi-Fi? / Kết nối hiện tại có thể bị gián đoạn. / Hủy |

Use locale-aware percentage formatting. Preserve SSID and version spelling and render them as plain text. Wrap them without disrupting neighboring targets. Test “Kết nối hiện tại có thể bị gián đoạn.” in the dialog and long saved network and build names in the list. EN and VI share the same language autonyms.

**Display → Theme (F19).** Use one full width SegmentedControl with Dark,
Light, and Auto. Select the reported mode. While saving, disable the options
and show Saving without moving selection. On refusal or timeout show the save
error and restore input. Auto shows Dark now or Light now below the control.
Dark is the default. Both appearances use their current semantic tokens.
Review in dark and light, including Auto with each effective appearance.

**Platform notes.** Keep StatusBar and bottom bar in place, with room for labeled controls beneath them. The Display and About sections can scroll into view. Software brightness remains in Quick controls. The language selector depends on converted Vietnamese faces.

**Done criteria.** Gate 1 reviews the settings groups, Wi-Fi confirmation, local availability and desired/reported behavior. Later verify persisted locale across reboot, volume changes from touch and keys, pending timeout and rollback, offline access, and fit with long identifiers in both languages at 800×480.
