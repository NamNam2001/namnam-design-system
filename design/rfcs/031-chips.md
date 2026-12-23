# RFC 031 • Chips

Draft for Gate 2. Type E, T32. The TV list and the channel drawer filter by All, Favourites and the groups in the data. The number of groups comes from the owner's playlist, so the row must scroll. SegmentedControl does not fit: it holds two to five fixed options on one shared track that never scrolls, and it carries device commands with a pending state.

`nn-chips` is a radiogroup. An option is a touch area of `hit-area.min` around a lower pill, so the row looks light and stays easy to hit. The selected pill inverts text and canvas; accent stays free for the current channel. An option may start with an icon. Selecting brings the option into view. States: default, hover (web), pressed, focused, disabled, selected.

LVGL: `nn_chips_create`, `nn_chips_add`, `nn_chips_select`. `nn_chips_put` and `nn_chips_trim` change the words of a row and keep a pressed chip. The owner keeps the selection.
