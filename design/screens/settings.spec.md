# Screen: Settings
Status: composed (step 5) in [`panel.html`](panel.html), 2026-12-15: Nam asked to build everything ("làm hết cho tôi
đi"), taken as the Gate 1 go-ahead; the open points below stay open for review.
Platform: embedded-7in, embedded-4in3 (web later)

**Purpose.** The panel's own settings: display, network, software.

**Structure.** AppShell › NavRail (Settings) › title › Display (theme Dark/Light and language English/Tiếng Việt as
SegmentedControls in list rows; brightness as a Slider with its label and value) › Network (Wi-Fi name, the link to
the controller in words) › System (version; software update with a "New" badge, Install, a Progress while it
downloads, an error with Try again).

**Screen states.** Update idle, downloading, failed, done (version changes, the badge goes). The controller row
follows ConnectionState.

**Safety rules.** An update cannot start while the panel is offline (it fails at once in the simulation; the real
flow needs its own feature spec, §16.14).

**Widgets used.** List, ListItem, SegmentedControl, Slider, Badge, Button, Progress: all have.

**Open for review.** 1. Which settings a panel exposes at all (installer vs operator). 2. The update flow (a
feature, H): confirmation, restart, rollback.
