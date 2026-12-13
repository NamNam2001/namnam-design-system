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

/**
 * The width in px that looks as wide as `height` px is tall on the panel of `tokens`. Panel pixels may not be
 * square (display.pixel-aspect = pixel width / height), so square and round shapes take their width from this.
 */
int32_t nn_square_width(const nn_tokens_t * tokens, int32_t height);

#ifdef __cplusplus
}
#endif

#endif /* NN_UI_H */
