# Screen templates: Home and Alarms
Requested by: roadmap G5 (approved improvement plan)        Date: 2026-12-15
Type: G (two new screens)   Size: M
Problem / purpose: The system has widgets and patterns but no screen yet. Two templates show how they compose on
the 7" panel and which parts are still missing: the overview every panel opens on, and the alarm list that the
status bar's alarm count and the banner's action lead to.
Who uses it, where: the operator of a building or plant room at arm's length from a wall panel, standing; glances
more than sessions; sometimes gloves (touch targets §5).
Scope: screen specs (structure, navigation, data, screen states, safety, have/missing) for Home and Alarms.
Out of scope: composing the screens (step 5), the device domain (PLAYBOOK §18 Q4 is open: the samples use rooms,
temperature, humidity and fans only as placeholders), Settings, device detail, navigation beyond back and home.
Constraints / safety: no direct device control on the overview (one tap goes to the area); acknowledging an alarm
only in the alarm dialog (RFC 003).
Data: area list with a key reading and the worst status per area: not available yet (needs the data contract,
§16.14). Alarms: the AlarmCenter's state (RFC 003), local.
Platform: embedded-7in first; web later.
Done criteria: Gate 1 review of both specs; the missing parts listed with their workflow (E/D/F).
5 classification questions (§16.6):
1. Token values or names: none expected.
2. Widgets that do not exist yet: yes (listed per spec); they go through E/D/F before the screens are composed.
3. Device data / backend contract: Home needs an area summary that does not exist yet, so its data part is H and
   needs the tech lead at Gate 1; Alarms uses only the AlarmCenter's local state.
4. Screens / platforms affected: two screens, one platform now (web later): the have/missing tables are the impact
   analysis.
5. Safety risk: none on these screens (no command; acknowledgment stays in the alarm dialog).
