# Screen: Wi-Fi setup

Status: Gate 1 approved by the owner on 2026-12-16

Brief: [T3 chatbot screens and shared navigation](../requests/2026-12-16-chatbot-screens.md)

ISA-101 level: 3 detail · Platform: embedded-4in3

**Purpose.** Help the owner join the device to Wi-Fi from a phone, via the device's temporary access point or BluFi over Bluetooth, with an explicit outcome on the panel.

**Structure.** Chatbot shell › StatusBar (setup status) › NavRail (Settings current) › Wi-Fi setup. Show the QrCode plate and scan caption on the left. On the right, show the setup network name, portal URL, short instructions and a “Use Bluetooth” Button. In the Bluetooth view, replace the QR plate with the Bluetooth instructions and use “Use QR code” to switch back. Keep one visible status area with Progress or Spinner and words. After a terminal result, use the content region for success or error and its next action.

**Navigation.** Enter automatically on first run when requested by firmware, or from the shared re-provision confirmation in Settings or via SET. During first run, keep the rail locked until join is confirmed. During re-provisioning, Back and Settings reselect can cancel while the setup is waiting for input and firmware permits teardown. During an active join, disable navigation, method changes and repeated submissions. Resume navigation when the attempt settles. Continue goes to Home-clock after first-run success and to Settings after re-provisioning success. After confirmed cancellation, return to the screen that opened the confirmation.

**Data.**

| Field | Source | Presentation |
|---|---|---|
| Active method and phase, attempt identity and timeout | T7 provisioning service | The selected method is desired until firmware reports it ready. Correlate outcomes to the active attempt only. |
| Valid softAP join payload, SSID and local portal URL | T7 softAP service | The QR joins the setup Wi-Fi. Show SSID for manual selection and the literal portal URL to open after joining if the phone presents no portal. Resolve any protected-AP manual join details with T7. |
| Supported companion app and BluFi discovery name or selection instructions | T7 BluFi service | Instruct the user to enable Bluetooth on the phone, open the provisioning app, select the reported device and send Wi-Fi credentials in the app. Product names and discovery steps require firmware confirmation. |
| Terminal reason and confirmed network outcome | T7 provisioning and network status | Show success only after station join and credential save are confirmed. Assistant server reachability is shown separately after setup. |

**Screen states.**

| State | Visible behavior |
|---|---|
| Starting / switching | “Starting setup…” while firmware starts the desired method. Hide QR and connection details until the corresponding service reports ready. |
| Waiting / empty | QR mode shows “Scan to join setup Wi-Fi”, SSID and URL, and waits for phone input. Bluetooth mode waits with app instructions and device identity. If details never arrive, resolve through the start failure or timeout state. |
| Joining / saving | Show “Connecting to Wi-Fi…” or “Saving network…”. Use indeterminate progress for phases without measurable completion. Retire old QR data once the softAP becomes invalid. |
| Success | Show “Connected to {network}” and Continue. The connection result is for the Wi-Fi network. |
| Failure / timeout | Give a reported reason such as “Incorrect Wi-Fi password” or “Setup timed out”. Offer Retry, which starts a fresh attempt, and allow a method switch when firmware is ready. A wrong password returns the user to the setup method so they can correct it on the phone. |
| Offline | A missing internet connection during setup is expected. Keep the local instructions visible while the method is ready. If the setup service itself drops, show its failure or timeout. |

**Long-flow statechart.**

```text
Enter → Start softAP → QR ready → Wait for phone credentials
Wait → Switch method → Tear down current method → Start new method → Ready → Wait
Wait → Credentials received → Joining → Saving → Success → Continue
Start / switch / wait / join / save → failure or timeout → Failure → Retry / switch
Wait or Failure (re-provisioning, if allowed) → Cancel → confirmed teardown → origin
```

T7 owns timeouts and method teardown. Keep progress visible until firmware reports an outcome. On a failed switch, render the method that firmware reports still active, or show the failure and Retry if neither is active. A phone losing the temporary access point during station join is expected and does not count as success or failure by itself. A fault during credential saving has its own failure path. If existing credentials can be retained on failure or restored after cancellation, reflect the confirmed network state after teardown.

**Safety rules.** Use the shared Dialog before re-provisioning a configured device. Block conflicting navigation and actions during a join or save. Enter credentials for the destination network on the phone. The panel shows setup access details for the current session. Show retries and success from correlated firmware outcomes. Hide the QR and portal URL when invalidated.

**Widgets used.** QrCode (RFC 021), Progress, Spinner and EmptyState have web specimens and pending LVGL ports. Button, Dialog, StatusBar and NavRail have ports. The provisioning module is new. Use the existing light QR plate, dark modules, quiet zone and integer module sizing in both themes.

**Content.**

| English | Vietnamese |
|---|---|
| Wi-Fi setup / Scan to join setup Wi-Fi | Thiết lập Wi-Fi / Quét để kết nối Wi-Fi thiết lập |
| Setup network / If setup does not open, visit {URL} | Mạng thiết lập / Nếu trang thiết lập chưa mở, truy cập {URL} |
| Use Bluetooth / Use QR code | Dùng Bluetooth / Dùng mã QR |
| Enable Bluetooth and open {app}. Select {device}. | Bật Bluetooth và mở {app}. Chọn {device}. |
| Starting setup… / Connecting to Wi-Fi… / Saving network… | Đang mở thiết lập… / Đang kết nối Wi-Fi… / Đang lưu mạng… |
| Connected to {network} / Continue | Đã kết nối với {network} / Tiếp tục |
| Incorrect Wi-Fi password / Setup timed out / Could not save the network | Sai mật khẩu Wi-Fi / Thiết lập đã hết thời gian / Không thể lưu mạng |
| Retry / Back / Cancel | Thử lại / Quay lại / Hủy |

Keep the actual SSID, device name and URL literal, and allow the URL to wrap at visible boundaries while remaining legible to type. Format any reported numeric progress for the locale. Stress-test the longest realistic URL and device name with the Vietnamese portal and Bluetooth instructions.

**Platform notes.** The tokenized 256-pixel QR plate fits in one column beneath StatusBar. Keep the plate and quiet zone visible with the primary method instructions. Give long instructions their own scroll area if needed so the QR and current action stay accessible. Verify phone scanning at 800×480 in both themes using the longest actual payload and on the physical glass. Confirm a protected-AP fallback if the chosen setup method requires one.

**Done criteria.** Gate 1 reviews QR versus BluFi instructions, first-run and re-provision return paths, method lifecycle, and the definition of success. Later verify both methods from a fresh device, manual portal entry, wrong-password retry, timeout and cancellation, matching success and persistence after reboot, and phone scans on the board.
