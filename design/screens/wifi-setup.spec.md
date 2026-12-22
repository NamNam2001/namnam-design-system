# Screen · Assistant Wi-Fi setup

T5d owner decision, 2026-12-17. Standalone embedded-4in3 flow with a local browser simulation. See [brief](../requests/2026-12-17-on-device-setup.md), [RFC 027](../rfcs/027-wifi-setup.md) and [contract v2](../../ui-embedded/modules/chatbot/nn_chatbot.h).

## Navigation and statechart

- Boot without saved credentials → scan automatically. Hold navigation until success → Continue → Home.
- Settings Wi-Fi row or SET → confirmation Dialog → scan. Decline preserves the origin. Continue after a successful replacement goes to Settings.
- Scan → network list, possibly empty. Refresh starts another scan. Keep Other network and Advanced reachable with no results. The list scrolls independently of the actions.
- Select secured SSID → password. Select open SSID → connect with an empty password. Other network → enter SSID → password (empty allowed for an open hidden network). Cancel in an editor discards the draft and returns to the list.
- Advanced → edit the confirmed or default server URL → Save → pending → confirmed URL and list. Firmware validates and persists the endpoint. The editor supports printable ASCII including URL punctuation.
- Connect → joining → optional saving → confirmed joined and saved → Continue. Errors include wrong password, timeout, save failure and general failure. Retry opens a fresh password field, repeats an open join, reopens the confirmed URL or retries the scan or cancellation. Back returns to the list.
- Cancel at list or failure during replacement → wait for cancellation acknowledgement → origin. Ignore stale IDs, duplicate taps and backwards phases. Operation locks take priority. T7 owns timeouts. Internet loss alone never completes a request.

## Composition and data

StatusBar, full-width provisioning actions with global navigation suspended, ListItem with literal SSID, one to four Wi-Fi bars and lock for secured networks, Buttons, Progress and EmptyState. The full-panel editor temporarily replaces the shell to keep four keyboard rows at the platform minimum. Show the selected network, mask passwords immediately and offer Show / Hide. Use the Input and Keyboard tokens, lower and upper case, numbers, punctuation, space and backspace. Discard secrets after dispatch. Firmware owns the radio.

T7 returns up to 16 visible, named networks per scan. Names occupy up to 32 bytes, passwords 64 and server URLs 255. Copy results on arrival. Firmware provides the default address at boot. Keep the reported network separate from the selected network and from assistant reachability.

| English | Vietnamese |
|---|---|
| Scanning for Wi-Fi / No networks found | Đang quét Wi-Fi / Không tìm thấy mạng |
| Refresh / Other network / Advanced | Làm mới / Mạng khác / Nâng cao |
| Network name / Password / Server URL | Tên mạng / Mật khẩu / URL máy chủ |
| Show / Hide / Connect / Save | Hiện / Ẩn / Kết nối / Lưu |
| Incorrect Wi-Fi password / Setup timed out | Sai mật khẩu Wi-Fi / Thiết lập đã hết thời gian |
| Retry / Cancel / Continue | Thử lại / Hủy / Tiếp tục |

Device UI is English. Exercise EN and VI design copy in simulation. Check both themes, long names and URLs, keyboard targets, hidden and open networks, stale responses, cancellation and both return paths. Coordinator reviews touch, readability, persistence and live T7 events on glass at Gate 3.
