# RFC 010: NavRail (navigation between screens)

Status: draft (Gate 2: specimen review)      Type: E (new widget), used by the AppShell (RFC 005)

**Problem.** The Home and Alarms screen specs need a way to go between the top-level screens (Home, Alarms,
Devices, Settings). RFC 005 left navigation open. Without it each screen would need its own back and forward
buttons.

**Why not use an existing one.** A SegmentedControl switches views inside one screen and has no room for an icon,
a label and a count together. A List of rows is a level of its own, not something that stays on screen.

**Bottom tab bar or side rail?** Both panels are landscape: 1024×600 and 800×480. Height is what they lack (the
status bar already takes 8–13 %); width is spare. A rail on the left costs about 10 % of the width and no height,
and keeps the destinations in the same place on every screen. A bottom bar of the same touch size would take another
12–17 % of the height. **Proposal: a rail** (as Material's navigation rail for landscape and tablets). On the web the
same rail sits at the left of the app.

**Where it is used (≥ 2 places).** The AppShell on every top-level screen; the web app's main navigation.

**Anatomy (BEM).** `nn-nav-rail` (a `<nav>`), `__item` (a button), `__indicator` (the pill behind the icon; carries
the selected fill), `__icon`, `__label` (short: one word in both languages where possible), `__badge` (optional: a
Badge, RFC 007, at the indicator's top end).

**Modifiers.** None.

**States.** Item: `aria-current="page"` (the screen on display), `:disabled`, `:active` (pressed), `:focus-visible`
(focused), `:hover` (web only).

**Behavior.**
- Three to five destinations, top-aligned under the status bar. The current one has the accent fill behind its icon
  and its label in `text.primary`, semibold; the others are neutral.
- Each item is at least `control.height.lg` tall and `nav-rail.item-width` wide: the whole item is the tap target,
  not only the pill.
- A tap on the current item goes back to that destination's top level (`onReselect`): from an Area (one level
  under Home, so Home stays current) to Home.
- The Alarms item carries the alarm count as a Badge (critical tone when one of them is critical), so the count is
  also next to where the alarms are, not only in the status bar.
- No hide or collapse: the rail is always there on top-level screens; a detail screen (one level down) keeps it and
  adds a back button in its own header.

**New tokens.** Component `nav-rail.*`: item size `control.height.lg`, extra width `space.lg`, padding `space.xs`,
gap `space.2xs`, indicator padding `space.2xs` / `space.md`, radius pill, icon `icon.size.md`, label `type.caption`,
rail `bg.canvas` with a `border.subtle` edge, neutral `text.secondary`, selected `accent.default` / `on.accent` and
label `text.primary`, state layers `text.primary` / `state.layer-fill`. No new semantic, mode or base tokens.

**A11y.** `<nav aria-label>`; items are buttons with `aria-current="page"` on the current one; a badge's count is part
of the item's name ("Alarms, 3 critical").

**Platform notes.** LVGL (when the firmware needs it): a flex column `lv_obj` on the screen's left; items as
`lv_button`s with an icon label, a text label and an optional badge; the screen manager (a module) swaps the content
area and keeps the rail and the status bar.

**Open for review.**
1. **Side rail rather than a bottom tab bar** (above). Nam's call: Nam answered "oke" to the summary that proposed the rail
   (2026-12-15), so the AppShell now uses it; confirm at the Gate 2 review.
2. Four destinations to start: Home, Alarms, Devices, Settings.
3. The current item uses the accent fill, as the SegmentedControl and the Toggle's on state.

**In the AppShell.** `NN.appShell({ nav: { slot, items, current, onSelect } })` runs the rail: it keeps the Alarms
item's badge in step with the status bar's count (critical tone when one is critical, else neutral) and exposes
`navigate(id)`; the count's tap and the banner's action open the Alarms screen. Navigation is local, so it stays usable
while the panel is offline. The AppShell specimen shows it, and its scenario test drives it.

**Code.** `tokens/component/nav-rail.json`, `design/specimen/components/nav-rail.css`, `nav-rail.spec.json`, factory
`NN.navRail`, specimen `design/specimen/nav-rail.html`.
