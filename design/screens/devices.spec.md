# Screen: Devices
Status: composed (step 5) in [`panel.html`](panel.html), 2026-12-15: Nam asked to build everything ("làm hết cho tôi
đi"), taken as the Gate 1 go-ahead; the open points below stay open for review.
ISA-101 level: 2 (all devices, by area)     Platform: embedded-7in, embedded-4in3 (web later)

**Purpose.** Find any device without knowing its area first.

**Structure.** AppShell › NavRail (Devices) › title › one List per area (header = area name), a row per device: icon,
name, its state words when abnormal, its value or On/Off at the end; the row opens the device's area.

**Screen states.** Normal; a device in alarm (row icon in the level's color, the words in the subtitle); offline
(every row offline, "Offline since HH:MM"). Loading, empty and error as on Home when the data contract exists.

**Safety rules.** No control on the list: switching stays on the Area screen.

**Widgets used.** List, ListItem (interactive, status): have.

**Open for review.** 1. A search or filter when an installation has many devices.
