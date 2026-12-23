# RFC 029 • ChannelTile

Draft for Gate 2. The anatomy is superseded by [RFC 033](033-channel-tile-layouts.md). Type E. The TV catalog and last-watched entry need a single button with a 16:9 logo, channel number and name, and optional programme. Keep the playlist order and convey last-watched state without relying on color alone. DeviceCard and ListItem lack this image-led grid anatomy.

Use `nn-channel-tile` with a decorative logo, label and optional programme element. Support default, pressed, focus, disabled and pointer hover. Consume a host-resolved image handle. Use localized channel numbers. Reuse semantic card surfaces and measure the same anatomy on web and LVGL. This is additive and follows Material 3 card anatomy.
