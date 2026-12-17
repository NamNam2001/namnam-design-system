# Assistant Home pages

Gate 1 approved with unified navigation · ISA-101 level 1 · embedded-4in3 · [Contract, flow and gestures](../features/assistant-navigation.spec.md)

Retain [Home-clock](home-clock.spec.md) data, boot, idle return, wake and offline behavior. Use full width on Home, moving direct Chat and Settings actions to a shared footer with a two-position page indicator, a labeled switch to the other page and Apps. The active mark changes shape. Chat and Settings use the same bottom bar and full-width content. The current destination gives its slot to Home, and the two page marks belong to Home only. During a voice turn, keep the bar disabled and Interrupt available. Setup owns its actions while navigation is locked. The top status area opens controls. No vertical scrolling or selectable dates.

## [Page 1 · Clock](assistant-nav.html?scene=Home)

Use the idle-clock type with tabular digits, local Gregorian date, Vietnamese lunar day, month, year and leap label, current condition glyph and name, Celsius reading and today's labeled low/high. Show voice readiness and Wi-Fi separately. Four equal columns show the next four local weekdays, condition glyphs with accessible names and low–high temperatures. Use locale formatting, including decimal current readings. Chat and Settings retain direct entry. Swipe left or tap Calendar to open page 2.

Time and weather resolve independently. Keep the existing loading and unavailable copy. Only show lunar and today's range for a matching solar date. Show a dash for missing readings. Mark stale observations with the update time. Keep dated cached forecasts through an outage. Indicate missing days and discard expired dates. Refresh on reports or midnight. Never present an assistant outage as a Wi-Fi outage.

## [Page 2 · Calendar](assistant-nav.html?scene=Calendar)

Show the month and year as “December 2026” or “Tháng 12 / 2026”. Place the previous and next Buttons, Today, time and controls above a Monday-first seven-column table. Use a larger solar number with a smaller lunar number. The first lunar day shows 1/month with emphasis. Mark the first day of a leap month with an asterisk after the month number. The Clock caption spells out the leap label. Outline today and expose aria-current=date. Allow six weeks without shrinking touch targets. Empty leading and trailing cells are inert. Use read-only type and table layout because RFC 020 selects dates and has no second date line.

The grid owns horizontal month swipes. The footer owns the right swipe back to Clock. Buttons duplicate both actions. A fresh visit starts in the current month. Preserve the browsed month under overlays. Follow midnight when viewing the current month. Arrow controls stop at January 2006 and December 2049. The native app computes dates locally using the Vietnamese UTC+7 calendar. Outside the supported range show the unavailable state. With no valid clock show the time status until sync. Local calendar data works offline. No day tap or command.

Review December–January rollover, a six-week month, the first lunar day, midnight, a leap label and missing data in both themes. Stress Wednesday, December 30, 2026 and Thứ Tư, 30 tháng 12, 2026. Device labels are Calendar, Clock and Today. Design translations are Lịch, Đồng hồ and Hôm nay.
