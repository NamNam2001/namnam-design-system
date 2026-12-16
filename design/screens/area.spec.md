# Screen: Area
Status: composed (step 5) in [`panel.html`](panel.html), 2026-12-15: Nam asked to build everything ("làm hết cho tôi
đi"), taken as the Gate 1 go-ahead; the open points below stay open for review.
ISA-101 level: 2 (one area: its devices and readings)     Platform: embedded-7in, embedded-4in3 (web later)

**Purpose.** Show one area's devices and let the operator switch the ones that can be switched.

**Structure.** AppShell › StatusBar › NavRail (Home stays current: an Area is one level under Home) › header (Back,
area name, the area's StatusDot) › grid of DeviceCards: switchable devices with a Toggle, readings without a control.

**Navigation.** Entered from a Home card, an active alarm row, a Devices row. Exits: Back or Home on the rail (a tap
on the current item goes to its top level), any rail destination, Home after 5 minutes without a touch.

**Data.** Per device: id, name, kind (switch or reading), reported state or value + unit; desired state for a switch
(§6.2). Mock until the data contract (§16.14).

**Screen states.** Normal; a device in alarm (its card's status row only, ISA-101); pending command; command error and
timeout (revert + words); offline (controls disabled, last values, "Offline since HH:MM").

**Safety rules.** One tap switches one device, with pending until the controller confirms; nothing is switched
while the panel is offline.

**Widgets used.** DeviceCard, Toggle (via the card), StatusDot, Button (ghost, Back), AppShell: all have.

**Open for review.** 1. A setpoint (Setpoint widget) on the AC cards. 2. Device detail (level 3) under a card.
