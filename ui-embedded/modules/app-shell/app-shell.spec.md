# AppShell LVGL port

[RFC 005](../../../design/rfcs/005-connection-app-shell.md) defines the layout slots and connection warning. [nn_app_shell.c](nn_app_shell.c) composes the AlarmCenter and ConnectionState reducers. It accepts alarm records, availability, ticks and local navigation.

Entering offline raises a warning at the first drop time plus 30 seconds. Recovery clears it. While devices are locked, the shell keeps the last P1 report and leaves local navigation available. A command begun in the grace period can render its desired power while pending. A timed-out result restores the report. The transport adapter remains responsible for request correlation, report ordering and command completion.

[nn_app_shell_lvgl.c](nn_app_shell_lvgl.c) renders the StatusBar, NavRail with Badge, optional StatusDot and the AlarmCenter slots. The host supplies the content and slot layout. It can supply a clock callback for localized StatusBar date and time. Alarm and connection times default to UTC. One backing-array slot is reserved for the shell warning. An event that exceeds storage reports FULL. The owner chooses capacity and retains model text through history. Replay preserves navigation and suppresses historical Toast effects.

The simulator runs the ten named browser AppShell scenarios in C, adds timing-boundary and capacity checks, and exercises real LVGL acknowledgment, navigation and overlay behavior at both panel sizes. The live AppShell drives link and tick input and a P1 fan command using the specimen timer. Production screens and transport stay outside this port.
