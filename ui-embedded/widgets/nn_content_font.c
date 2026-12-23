#include "nn_content_font.h"

LV_FONT_DECLARE(nn_font_chat_20);
LV_FONT_DECLARE(nn_font_chat_22);
LV_FONT_DECLARE(nn_font_content_18);
LV_FONT_DECLARE(nn_font_content_28);

enum { PROBE = 0x1EBF /* e with circumflex and acute */ };

/* One per size and weight in use. They stay, because styles and labels point at them. */
typedef struct face {
    struct face *next;
    const lv_font_t *host, *letters;
    lv_font_t font, extension;
} face_t;

static const struct {
    int32_t size;
    const lv_font_t *font;
    bool complete; /* Also has Basic Latin. */
} bundled[] = {
    { 18, &nn_font_content_18, false },
    { 20, &nn_font_chat_20, true },
    { 22, &nn_font_chat_22, true },
    { 28, &nn_font_content_28, false },
};

static bool has_vietnamese(const lv_font_t *font)
{
    lv_font_glyph_dsc_t glyph;
    lv_memzero(&glyph, sizeof(glyph));
    /* Ask the face itself. Its fallback may have another size. */
    return font->get_glyph_dsc && font->get_glyph_dsc(font, &glyph, PROBE, 0) && !glyph.is_placeholder;
}

static int32_t larger(int32_t a, int32_t b) { return a > b ? a : b; }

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
    if (!face) return host; /* Without the Vietnamese letters, until the next caller asks. */
    face->next = faces;
    faces = face;
    face->host = host;
    face->letters = letters;
    if (bundled[pick].complete && bundled[pick].size == size_px) {
        face->font = *letters;
        face->font.fallback = host;
    } else {
        /* Stacked accents rise above the host's line box. */
        const int32_t above = larger(host->line_height - host->base_line, letters->line_height - letters->base_line);
        const int32_t below = larger(host->base_line, letters->base_line);
        face->extension = *letters;
        face->extension.fallback = host->fallback;
        face->font = *host;
        face->font.line_height = above + below;
        face->font.base_line = below;
        face->font.fallback = &face->extension;
    }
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
