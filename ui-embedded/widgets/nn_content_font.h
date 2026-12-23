#pragma once
#include "nn_ui.h"

/* Font for text that people wrote (media titles, channel and programme names), which may be Vietnamese in any
 * locale. A product font that has the Vietnamese letters is returned unchanged. Otherwise every letter, plain or accented,
 * comes from one bundled Montserrat face: the largest that is not above the size (16, 18, 20, 22, 28). The host font
 * lends only symbols. The font stays valid for the life of the program. */
const lv_font_t *nn_content_font(int32_t size_px, uint16_t weight);

/* How far to move a line of this font down so that its capitals, not its line box, are centred. The room for stacked
 * accents puts them below the centre, so the result is usually negative. For a title beside icons and controls. */
int32_t nn_content_font_center_shift(const lv_font_t *font);

/* For a badge with words in Vietnamese: this font, and the higher line that the accents need. */
void nn_content_font_badge(lv_obj_t *badge);
