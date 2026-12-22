# T16 · Assistant navigation

Requested by the product owner on 2026-12-17. H + G + F, size M for Gate 1. Design lead and tech lead review pending.

People using the 4.3-inch landscape assistant at arm's length need to adjust audio without losing a conversation, check upcoming weather and lunar dates, and reach installed apps by touch. The design must work in a dark room and in daylight. Use the three requested interactions from the reference with original NamNam layouts, icons and copy.

Scope covers the [feature and proposed data contract](../features/assistant-navigation.spec.md), quick controls, Home clock and calendar, and launcher. Deliver a clickable local HTML study and native-size dark and light captures. Stop for review. Firmware, LVGL, hardware tuning, real services and a working screen-off command stay outside this batch.

## Classification and impact

1. No existing token changes. Bind the preview's edge and travel distances to spacing and touch tokens. Review dedicated gesture aliases before the port.
2. Reuse widgets below. The missing shared gesture and routing policy is a pattern. The month is read-only and needs no date selection widget.
3. Yes, additive chatbot v3. Tech lead and firmware review units, limits, capability reports, request outcomes and the lunar provider. P1 and its backend stay unchanged.
4. Four views on embedded-4in3. Chat, Settings, launcher and provisioning must retain their state under the panel. The existing T5 preview, 7-inch UI and firmware remain available unchanged.
5. Volume, mute and brightness are reversible local preferences. Firmware must enforce a readable backlight floor. Keep the T5d connection interruption warning and operation locks. No power or destructive action.

| Part | Have | Missing or proposed |
|---|---|---|
| Controls over the current route | Slider, Toggle, ListItem, StatusDot, Button, v2 preference and provisioning flows | Top overlay arbitration, capability and mute reports. Existing Sheet opens at bottom or end. |
| Home 1 | T5b clock, date, lunar, weather, voice and Wi-Fi projections | Four dated forecast entries and shared navigation |
| Home 2 | Month navigation Buttons, type roles, single lunar record | Month snapshot and two-number table. Calendar (RFC 020) is an interactive date picker. |
| Launcher | Button with icon and label, route guards | Filtered registry, paging and origin retention |
| Shared touch | GT1151 single-contact target, token scales | Edge ownership, scroll exclusions and hardware validation |

Done at Gate 1 when the feature scenarios can be reviewed at 800×480 in both themes, with English chrome, Vietnamese content, localized stress cases, 64 minimum targets, screenshot evidence and verification results.
