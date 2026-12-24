# RFC 032 • MediaAction

Draft for Gate 2. Type E, T32. The TV player needs seven actions over video: Channels, Previous, Next, Last, Volume and More with a word under the icon, and a favourite star without one. Button puts its label beside the icon and takes theme colours, while the video scrim is dark in both themes. NavRail items look close but navigate, stand on the page surface and are mutually exclusive.

`nn-media-action` is an icon with an optional word below it, `control.height.md` tall and at least `hit-area.min` wide. Its colours are the same in light and dark. `aria-expanded` marks the action whose panel is open with a grey plate and accent content. The favourite tone fills the star in `favorite.on-scrim`. States: default, hover (web), pressed, focused, disabled, open.

The video player adds a round shape without a word for the middle of the picture: `round` for the 10 second steps and `round-lg` for play and pause. Its plate has the colour and the opacity of the scrim, so the icon keeps its contrast over any picture. An action that switches something, such as Autoplay, uses `aria-pressed` and looks like an open one.

LVGL: `nn_media_action_create(parent, icon, label)`, `nn_media_action_create_round(parent, icon, large)`, `nn_media_action_set_icon`, `nn_media_action_set_tone`. Open is `LV_STATE_CHECKED`.
