# T16 · Assistant navigation

Gate 1 approved with unified bottom navigation · [Brief and impact](../requests/2026-12-17-assistant-navigation.md) · [HTML review](../screens/assistant-nav.html)

Keep the current task visible while changing a setting. Keep both dates and the forecast within a single swipe of Home. Show only apps that can open.

## Additive chatbot contract proposal

Tech lead owns the interface. Firmware confirms the hardware ranges and T4 data. This is a design for v3 of [nn_chatbot.h](../../ui-embedded/modules/chatbot/nn_chatbot.h). The checked-in header stays at v2 for review. Append enum values and fields, preserve old values and entry points, rebuild both sides together. No new transport, topics, credentials or network lookup.

Use the v2 event entry point as the setter. Call event and poll on the UI task under the same LVGL lock as v2. Producers queue snapshots. Copy borrowed arrays and pointed-to text synchronously before returning unless the v2 field already requires session lifetime. Copy outbound requests synchronously. Keep secrets out of logs. Use config.assistant_name (up to 32 UTF-8 bytes excluding NUL, fallback Assistant). Device chrome stays English. Vietnamese content and localized design fixtures are independent.

| Request or setter | Proposed payload and rule |
|---|---|
| Volume | Reuse NN_CHAT_VOLUME via NN_CHAT_SAVE and NN_CHAT_REPORT. Integer percent 0–100 with reported min, max and positive step. Respect the narrower device range. Share pending and reported values with Settings. |
| Brightness | Append NN_CHAT_SET_BRIGHTNESS with the same integer percent and report shape. Map zero to a readable minimum in firmware. No report on fixed-backlight hardware means unavailable. |
| Mute | Append NN_CHAT_SET_MUTE. Boolean carried as value 0 or 1, reported through NN_CHAT_REPORT. Mute affects output only. Keep the stored volume through mute and unmute. |
| Command outcomes | Extend the save guard to the open panel for these three keys. Reserve independent pending slots without indexing the existing three-slot array by new enum values. Nonzero unique request ID, monotonic start and request_ms deadline. NN_CHAT_RESULT returns ID, success and applied value. Ignore late or unmatched IDs. |
| Wi-Fi | Append bars to NN_CHAT_NETWORK with existing link enum, session-lived SSID (up to 32 UTF-8 bytes), saved and independent online flag. 1–4 bars when known, 0 unknown. Omit current SSID when offline. Reuse NN_CHAT_ASK → DECLINE or CONFIRM → T5d setup. No second setup request. |
| NN_CHAT_FORECAST | Source state, local YYYYMMDD base date, updated_ms, count 0–4 and copied forecast[4]. Each record has a distinct local date in base + 1…4 days, short day label (up to 12 UTF-8 bytes excluding NUL, derive from date if absent), nn_chat_sky_t icon code and integer min/max in tenths °C like v2. INT_MIN is missing. Reject reversed ranges. Match by date across midnight. |
| NN_CHAT_LUNAR_MONTH | T4 computes locally. No conversion routine was found in NamNam. On entry or month change request NN_CHAT_GET_LUNAR_MONTH with nonzero ID and Gregorian YYYYMM in value. Reply with ID, YYYYMM, source state, count and up to 31 copied nn_chat_lunar_t records keyed by local solar date. Lunar day 1–30, month 1–12, year and leap flag. Require unique dates in that month. Missing entries stay blank. Ignore superseded IDs. On failure or request_ms timeout keep the solar grid. |

Validate before applying. A missing report never implies zero or false. Keep v2 NN_CHAT_CLOCK and NN_CHAT_WEATHER independent. Invalidate wrong-day data after a time correction. The HTML uses illustrative month tables, local reports and review buttons in place of hardware.

## Flow and touch ownership

Background → retained route (Home, Chat, Settings or setup) → optional launcher → quick controls → shared confirmation or keyboard. This borrows the layer separation and visible app registry from ESP-Brookesia Super. It uses no external runtime. Home starts on Clock. An accepted voice session routes to Chat. Preserve T5d first-run, cancellation and success destinations.

| Start and direction | Destination |
|---|---|
| Any route or launcher, top edge down | [Quick controls](../screens/quick-controls.spec.md). The keyboard owns every contact while editing. A modal confirmation stays foremost. |
| Panel up, outside tap, Back or close | Pop only the panel. Preserve launcher page, month, scroll offset and pending requests. |
| Home, Chat or Settings, bottom edge up or Apps | [Launcher](../screens/assistant-launcher.spec.md). Interior down or Back returns to the origin. Top edge down still opens controls. |
| Clock left, Calendar footer right, or opposite page button | [Home pages](../screens/assistant-home.spec.md). Stop at page boundaries. |
| Month table left/right or next/previous arrow | Next/previous month only. Today resets the month. |

One detector for the 800×480 GT1151 coordinate space. Proposed gesture.edge = space.lg (24), gesture.travel = hit-area.min (64), gesture.cross = space.xl (32). Read tokens at contact start. The origin assigns one owner. An editor, scrollable list, transcript, slider or switch retains its contact. Reserve the top edge for the system, then the open overlay, then the bottom edge, month table or page. Require travel on the intended axis and at most cross travel on the other. Commit once on release, suppress the associated click, discard canceled, multi-contact and ambiguous drags. A short tap still activates its button. Confirm thresholds and bezel reach on glass later.

Preference statechart per key: unknown → reported → local preview → pending on release or toggle → matching report or successful result → reported. Refusal, dispatch failure or expiry restores the latest report with a message. Dismissing controls never cancels a request. During activation or upgrade the panel is informational. Keep provisioning and active-turn route guards on Wi-Fi. Link loss alone does not prevent local audio changes.

## Acceptance scenarios

1. Given Home or a scrolled Chat, pull down, change a value and dismiss. The original page and position survive. Reopen and accept, reject or expire the request. Only the relevant value changes or reverts.
2. Given Settings, setup or a keyboard draft, scroll a list, drag a slider or type. No shell navigation occurs. Wi-Fi from either entry point uses the same confirmation and setup flow.
3. Given a valid local clock, see both dates and four upcoming days. Swipe to a full month, cross a year boundary, then return to Clock. Verify six weeks, today, first lunar day, missing data, stale weather and offline recovery.
4. Given either Home page, open Apps by tap and by swipe. Four entries route correctly, no placeholder is focusable. Nine visible registrations create pages of eight and one. Back restores the origin.
5. Check dark and light at native size, minimum 64 in both axes for actions, no clipping of dates or temperatures, long SSID, Vietnamese text, no console errors.

Batch order after review is gesture tokens and shared policy, additive contract, quick controls, Home, launcher, then simulator and board checks. Risks include a fixed backlight, incomplete glyph coverage and accidental activation during touch scrolling. No LVGL or hardware approval is implied.
