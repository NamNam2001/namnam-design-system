# Screen: Home-clock

Status: Gate 1 approved by the owner on 2026-12-16

Brief: [T3 chatbot screens and shared navigation](../requests/2026-12-16-chatbot-screens.md)

ISA-101 level: 1 overview · Platform: embedded-4in3

**Purpose.** Show the local time, solar and Vietnamese lunar dates, current weather and today's range, and whether the assistant is ready.

**Structure.** Chatbot shell › StatusBar (Wi-Fi) › shared bottom bar and Apps › clock and dates in the main column, current weather in a side column, and the four-day forecast below. The assistant status shares the top row with Wi-Fi. The clock uses the `type.idle-clock` role with tabular digits. Weather shows a condition icon and its name, current temperature, and a labeled low/high for the local day. The status line uses StatusDot and text. Keep the healthy clock and weather neutral in both themes.

**Navigation.** Open at boot when setup is unnecessary, from Home in the bottom bar, after successful first-run setup, or when Chat times out in Idle. Chat and Settings stay reachable from the bottom bar. Accepted wake word or PLAY enters Chat through the firmware. SET follows the shared provisioning entry.

**Data.**

| Field | Source | Presentation |
|---|---|---|
| Valid wall time and local timezone, last successful sync | T4 `time_svc`, SNTP plus the firmware's local time policy | Display hours and minutes and the localized Gregorian weekday/date. Continue showing valid local time if the link drops. |
| Lunar day, month, year and leap-month flag | Local T4 calculation in `nn_chat_lunar` for the Gregorian date | Label as Vietnamese lunar date in either locale. Update with the solar date on local midnight or a timezone correction. |
| Condition, current temperature, today's min/max, local forecast date, last update and freshness | T4 `weather_svc` (PLAN F6 specifies refresh within 30 minutes) | Format Celsius and low/high in labeled order. Give each unavailable field its own fallback. Keep the source local date attached to the forecast. |
| Wi-Fi phase, assistant phase and service reachability | Firmware link and assistant facts | StatusBar reports Wi-Fi. The assistant line displays readiness, unavailability or the reported operation. |

**Screen states.**

| State | Visible behavior |
|---|---|
| Initial load | Reserve the clock/date area while time syncs, with “Syncing time…”. In the weather area show “Loading weather…”. The two sources resolve independently. |
| Ready | Display time and dates, weather and today's range. In Idle with the assistant available show “Say Hi ESP”. |
| Empty or unavailable | Show “Time unavailable” until time is valid, and “Lunar date unavailable” if computation is unavailable. With no weather data show “Weather unavailable”. A missing low/high keeps its label and uses a dash. |
| Weather stale or refresh error | Keep the last current observation with “Weather out of date” and its last update time. If the range belongs to a different local date, show today's range as unavailable. Recover on the next fresh report. |
| Offline or reconnecting | Keep valid local time and date, apply the weather freshness rules, and show the Wi-Fi phase in StatusBar. If the assistant is unreachable, replace its wake hint with “Assistant offline”, even when Wi-Fi is connected. |
| Assistant transition or fault | An accepted session moves to Chat. Activation and upgrade use the shell's operation status. A fatal failure shows “Assistant unavailable” in the status line. |

**Long-flow statechart.** Sources update independently. Clock: waiting for valid time → valid local time → update time and both dates on the next relevant clock or timezone change. Weather: waiting → fresh or unavailable, fresh → stale on expiration/failure, stale or unavailable → fresh on a successful refresh. Keep valid time and cached observations through link loss.

**Safety rules.** Home is read-only. Show the wake hint only when a voice start is available. The bottom bar reports navigation intent. See [T16](assistant-home.spec.md) for the forecast, second page and capability-dependent quick controls.

**Widgets used.** StatusBar, Button and StatusDot (have). Clock and weather are read-only composition using existing type roles. The Home data projection and embedded weather glyphs are follow-ups in the brief.

**Content.**

| English | Vietnamese |
|---|---|
| Say Hi ESP | Nói Hi ESP |
| Assistant offline / Assistant unavailable | Trợ lý ngoại tuyến / Trợ lý không khả dụng |
| Lunar date / Leap month / Lunar date unavailable | Âm lịch / Tháng nhuận / Chưa có ngày âm lịch |
| Low / High / Partly cloudy | Thấp nhất / Cao nhất / Có mây rải rác |
| Loading weather… / Weather unavailable | Đang tải thời tiết… / Chưa có dữ liệu thời tiết |
| Weather out of date / Updated {time} | Dữ liệu thời tiết đã cũ / Cập nhật lúc {time} |
| Syncing time… / Time unavailable | Đang đồng bộ giờ… / Chưa có giờ chính xác |

Use localized date order and names, 24-hour time, and locale-formatted numeric Celsius values (for example, `21.5 °C` in EN and `21,5 °C` in VI). Keep “Hi ESP” literal in both locales. Layout stress cases include “Thứ Tư, 30 tháng 12, 2026”, “Âm lịch: Ngày 29 tháng 12 nhuận, năm 2030” as a format fixture, and the stale weather label with its timestamp.

**Platform notes.** Keep the clock, both dates, weather and assistant status visible without scrolling at native 800×480. Permit the dates and weather label to wrap within their own columns. Redraw the clock on minute changes and dates on local day changes. No continuously animated backdrop. Check the larger clock face and Vietnamese coverage during the font port.

**Done criteria.** Gate 1 reviews the glance hierarchy, data ownership, freshness behavior and offline hint. Later verify midnight and timezone correction, leap-month fixtures and the 2026–2030 reference range (PLAN F6), cold boot without time or weather, stale recovery, and both locales/themes at native size.
