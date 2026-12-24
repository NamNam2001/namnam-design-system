/**
 * NamNam UI runtime for LVGL 9 (PLAYBOOK §3.2, §14).
 *
 * Holds the active token table (build/embedded/nn_tokens.h, generated from tokens/), switches theme at
 * run time and gives widgets the helpers they share. Layer: tokens -> runtime -> widgets -> modules ->
 * screens. Nothing here knows about devices or the network.
 *
 *   lv_init();
 *   nn_ui_init(&nn_tokens_dark_7in);         // before creating any NamNam widget
 *   ...
 *   nn_ui_set_tokens(&nn_tokens_light_7in);  // switch theme: every NamNam widget restyles itself
 */
#ifndef NN_UI_H
#define NN_UI_H

#include "lvgl.h"
#include "nn_tokens.h"

#ifdef __cplusplus
extern "C" {
#endif

/** What a font is used for. Icons come from a separate icon font (Material Symbols Rounded, PLAYBOOK §9). */
typedef enum {
    NN_FONT_TEXT,
    NN_FONT_ICON,
} nn_font_role_t;

/**
 * Returns the font for a role, a pixel size (type.*, <widget>.font-size, icon sizes) and a weight
 * (font.weight.*; ignored for icons). Never returns NULL.
 */
typedef const lv_font_t * (*nn_font_resolver_t)(nn_font_role_t role, int32_t size_px, uint16_t weight);

/** Rebuilds the shared lv_style_t objects of one widget family from a token table. */
typedef void (*nn_style_builder_t)(const nn_tokens_t * tokens);

/** Sets the first token table. Call once, after lv_init() and before creating NamNam widgets. */
void nn_ui_init(const nn_tokens_t * tokens);

/** Switches the token table (theme or panel) at run time and refreshes every NamNam widget on every screen. */
void nn_ui_set_tokens(const nn_tokens_t * tokens);

/** The active token table. */
const nn_tokens_t * nn_ui_tokens(void);

/**
 * Registers a widget family's style builder. It runs now with the active tokens, then again on every
 * nn_ui_set_tokens(). Widgets call this once, on their first create.
 */
void nn_ui_register_styles(nn_style_builder_t builder);

/**
 * The shared styles of one widget family, all empty: call it first in a style builder and keep the result in place of
 * `table`, which is NULL at first. The table is `size` bytes long and starts with `styles` lv_style_t objects; the rest
 * is zero. It comes from lv_malloc on first use, not from static RAM, and stays for the life of the program.
 *
 * When memory is short the result is a blank table in flash. Widgets may use it and show without their look, but the
 * builder must not write to it (see nn_style_table_blank). The next widget of the family tries again.
 */
void * nn_style_table(void * table, size_t size, size_t styles);

/**
 * For what a style builder asks: something it needs could not be allocated, so its styles hold a stand-in. The builder
 * runs again for the next widget of the family.
 */
void nn_ui_short_of_memory(void);

/** True for the blank table that nn_style_table() returns when memory is short. */
bool nn_style_table_blank(const void * table);

/**
 * Replaces the font lookup. The default uses LVGL's built-in Montserrat, a placeholder until the
 * product font is chosen (PLAYBOOK §18 Q5): one weight only, and no Vietnamese glyphs.
 */
void nn_ui_set_font_resolver(nn_font_resolver_t resolver);

/**
 * The default resolver: the largest built-in Montserrat size enabled in lv_conf.h that fits the token size.
 * Public so a resolver can fall back to it, e.g. for roles the product font does not cover yet.
 */
const lv_font_t * nn_ui_builtin_font(nn_font_role_t role, int32_t size_px, uint16_t weight);

/** The font for a role, size and weight, through the active resolver. */
const lv_font_t * nn_ui_font(nn_font_role_t role, int32_t size_px, uint16_t weight);

/** A token color (0xRRGGBB) as an lv_color_t. */
lv_color_t nn_color(uint32_t rgb);

/**
 * A state layer pre-blended onto its base: `layer` at `opa` over `base`, as one opaque color.
 * Same result as the web's ::after layer, without drawing a second layer on the MCU.
 */
lv_color_t nn_color_over(uint32_t layer, uint32_t base, lv_opa_t opa);

/** The LVGL animation path for a motion.easing.* token (custom curves fall back to ease-in-out). */
lv_anim_path_cb_t nn_anim_path(const nn_easing_t * easing);

/** Fades without allocating an opacity layer. The completed callback's user data is the object. */
void nn_ui_fade(lv_obj_t * obj, lv_opa_t from, lv_opa_t to, uint32_t duration,
                const nn_easing_t * easing, lv_anim_completed_cb_t completed);

/**
 * The width in px that looks as wide as `height` px is tall on the panel of `tokens`. Panel pixels may not be
 * square (display.pixel-aspect = pixel width / height), so square and round shapes take their width from this.
 */
int32_t nn_square_width(const nn_tokens_t * tokens, int32_t height);

/**
 * CSS line-height on LVGL. A label is as tall as its font's line height; CSS makes a line `line_height` tall and
 * centers the text in it (half-leading). These are the paddings above and below one line of `font` that do the
 * same. Never negative: a font taller than the line makes the label taller instead.
 */
void nn_line_box(const lv_font_t * font, int32_t line_height, int32_t * pad_top, int32_t * pad_bottom);

/**
 * A spinner: three quarters of a ring that turns once per motion.duration.spin, linearly, like the web's border
 * ring. Not clickable, not in a focus group, hidden until spinning. The caller styles its box (LV_PART_MAIN: size;
 * arc_opa transparent hides the full ring) and its arc (LV_PART_INDICATOR: width, color).
 */
lv_obj_t * nn_spinner_create(lv_obj_t * parent);

/** Shows the spinner and turns it, or stops and hides it. */
void nn_spinner_set_spinning(lv_obj_t * spinner, bool spinning);

/**
 * Shows the spinner and turns it in four jumps per turn, at the same speed. It redraws once per jump instead of on every tick, for
 * places where a redraw is expensive, such as controls over hardware video.
 */
void nn_spinner_set_stepping(lv_obj_t * spinner);

/**
 * The decimal mark of the UI locale for nn_format_number(): '.' (default, English) or ',' (Vietnamese).
 * Numbers in the UI are never written with a hard-coded mark (AGENTS.md rule 9).
 */
void nn_ui_set_decimal_mark(char mark);

/**
 * Writes a fixed-point number: `value` counts units of 10^-decimals (245 with 1 decimal is 24.5), as LVGL keeps
 * values in integers. Uses the UI's decimal mark; no grouping. Returns the length, like snprintf.
 */
int32_t nn_format_number(char * buf, size_t size, int32_t value, uint8_t decimals);

/**
 * Capitalizes UTF-8 text in place, as CSS text-transform: uppercase does for the letters the UI uses: Basic Latin,
 * Latin-1 and Latin Extended-A, and every precomposed Vietnamese letter (UI copy is NFC, lint: glyphs). Each
 * capital takes as many bytes as its small letter, so the length does not change. Other characters stay.
 */
void nn_text_upper(char * text);

#ifdef __cplusplus
}
#endif

#endif /* NN_UI_H */
