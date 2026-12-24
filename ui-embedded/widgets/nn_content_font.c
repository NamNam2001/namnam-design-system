#include "nn_content_font.h"

LV_FONT_DECLARE(nn_font_chat_20);
LV_FONT_DECLARE(nn_font_chat_22);
LV_FONT_DECLARE(nn_font_content_18);
LV_FONT_DECLARE(nn_font_content_28);
LV_FONT_DECLARE(nn_font_content_16);

/* Only the 7-inch profile has 16 px text. A 4.3-inch product can define this as 0 and saves the face. */
#ifndef NN_CONTENT_FONT_16
#define NN_CONTENT_FONT_16 1
#endif

enum { PROBE = 0x1EBF /* e with circumflex and acute */ };

/* One per bundled face and host in use. They stay, because styles and labels point at them. */
typedef struct face {
    struct face *next;
    const lv_font_t *host, *letters;
    lv_font_t font;
} face_t;

/* Each has every letter, so that all letters of a text come from one face and have one size, weight and baseline. */
static const struct {
    int32_t size;
    const lv_font_t *font;
} bundled[] = {
#if NN_CONTENT_FONT_16
    { 16, &nn_font_content_16 },
#endif
    { 18, &nn_font_content_18 }, { 20, &nn_font_chat_20 }, { 22, &nn_font_chat_22 }, { 28, &nn_font_content_28 },
};

static bool has_vietnamese(const lv_font_t *font)
{
    lv_font_glyph_dsc_t glyph;
    lv_memzero(&glyph, sizeof(glyph));
    /* Ask the face itself. Its fallback may have another size. */
    return font->get_glyph_dsc && font->get_glyph_dsc(font, &glyph, PROBE, 0) && !glyph.is_placeholder;
}

const lv_font_t *nn_content_font(int32_t size_px, uint16_t weight)
{
    static face_t *faces;
    const lv_font_t *host = nn_ui_font(NN_FONT_TEXT, size_px, weight);
    if (has_vietnamese(host)) return host;
    size_t pick = 0;
    for (size_t i = 0; i < sizeof(bundled) / sizeof(*bundled); i++) if (bundled[i].size <= size_px) pick = i;
    const lv_font_t *letters = bundled[pick].font;
    for (const face_t *face = faces; face; face = face->next)
        if (face->host == host && face->letters == letters) return &face->font;
    face_t *face = lv_malloc_zeroed(sizeof(*face));
    if (!face) {
        nn_ui_short_of_memory(); /* A style tries again. Until then only the symbols are missing. */
        return letters;
    }
    face->next = faces;
    faces = face;
    face->host = host;
    face->letters = letters;
    face->font = *letters;
    face->font.fallback = host; /* For symbols. It may have another size, so it lends no letters. */
    return &face->font;
}

int32_t nn_content_font_center_shift(const lv_font_t *font)
{
    lv_font_glyph_dsc_t capital;
    lv_memzero(&capital, sizeof(capital));
    if (!lv_font_get_glyph_dsc(font, &capital, 'H', 0)) return 0;
    const int32_t baseline = font->line_height - font->base_line;
    return (font->line_height - (2 * baseline - 2 * capital.ofs_y - capital.box_h)) / 2;
}

void nn_content_font_badge(lv_obj_t *badge)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const lv_font_t *font = nn_content_font(t->badge_font_size, t->badge_font_weight);
    const int32_t shift = nn_content_font_center_shift(font);
    lv_obj_set_style_text_font(badge, font, 0);
    lv_obj_set_style_pad_top(badge, LV_MAX(shift, 0) + LV_MAX(shift, 0), 0);
    lv_obj_set_style_pad_bottom(badge, LV_MAX(-shift, 0) + LV_MAX(-shift, 0), 0);
    lv_obj_set_height(badge, lv_font_get_line_height(font) + LV_ABS(shift) + LV_ABS(shift));
}
