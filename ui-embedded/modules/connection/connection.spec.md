# ConnectionState LVGL port

[RFC 005](../../../design/rfcs/005-connection-app-shell.md) defines the statechart. [nn_connection.c](nn_connection.c) accepts panel-level P1 availability and explicit ticks. A device-specific availability event never changes the panel link.

| Phase | Transition | Presentation |
|---|---|---|
| Online | Link down records the first drop time and enters lost | Connected indicator, device controls enabled |
| Lost | Link up returns online. A tick at 3 s enters reconnecting, or directly enters offline at 30 s | Same connection indicator as online |
| Reconnecting | Link up returns online. A tick at 30 s enters offline | Reconnecting indicator, device controls locked |
| Offline | Link up returns online | Offline warning indicator, device controls locked, last report retained |

Repeated link down events leave the first drop time intact. [nn_connection_lvgl.c](nn_connection_lvgl.c) supplies the StatusBar item and renders a StatusDot with the connection text. The default clock text formats the P1 epoch timestamp in UTC. The connection specimen shows all four phases, and AppShell simulates transitions using its clock controls.
