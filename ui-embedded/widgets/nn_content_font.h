#pragma once
#include "nn_ui.h"

/* Font for text that people wrote (media titles, channel and programme names), which may be Vietnamese in any
 * locale. The host font keeps its face and symbols. When it lacks Vietnamese letters, they come from the bundled
 * Montserrat subset nearest to the size instead of an arbitrary fallback. A product font that has the letters is
 * returned unchanged. The font stays valid for the life of the program. */
const lv_font_t *nn_content_font(int32_t size_px, uint16_t weight);
