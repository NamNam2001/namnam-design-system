# Screen • Player

ISA-101 level 3. YouTube and TV open the shared Player module. Zoom the source thumbnail to the centred 16:9 viewport in 275 ms. If the first frame takes at least 400 ms, show a spinner. Crossfade to the frame in 150 ms. Back, a downward YouTube swipe, or END closes playback and reverses the animation. Fade when the original thumbnail is outside the viewport.

The LVGL overlay is transparent over the host frame. Place flat scrims under the top and bottom controls. Use the small control height for Back and Seek, and the same high-contrast foreground for the seek track outline and time labels. Tap the picture to toggle controls. Auto-hide after three seconds of playing and reset the timer on interaction. Paused and error controls stay visible, and buffering shows a spinner. Over hardware video that spinner turns in four steps per revolution, because every change makes the host compose the picture again while it should refill its buffer. Hidden controls redraw nothing. For YouTube, show Back and title, play/pause, elapsed and total time and a Slider for drag-to-seek when duration is known. Double tap the outer thirds for relative seeks. TV shows Back, channel number and name, LIVE and the current programme if available. Up/down gestures and chevrons step channels. While switching, show the incoming logo and name over the dimmed outgoing frame.

A panel whose CPU scales images too slowly for a smooth zoom uses reduced motion. The thumbnail then fills the viewport at once with the spinner over it, the first frame replaces it without a fade, and closing cuts back to the catalog. The spinner and Back work for the whole wait, however long the source takes. Until video covers the panel, an opaque black backdrop hides the screen below.

Vietnamese titles keep the size of the text around them in every locale ([fonts](../../docs/PLAYBOOK.md#131-fonts-on-the-panel)).

English and Vietnamese strings come from localized copy. The web and simulator use a still frame. Verify stream reports and gestures against the [Player RFC](../rfcs/030-player.md) at both panel sizes.
