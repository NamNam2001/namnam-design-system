/**
 * NamNam UI runtime for LVGL 9. See nn_ui.h.
 */
#include "nn_ui.h"

#if NN_RADIUS_CIRCLE != LV_RADIUS_CIRCLE
#error "NN_RADIUS_CIRCLE (build/embedded/nn_tokens.h) must equal LV_RADIUS_CIRCLE of this LVGL version"
#endif

/** Widget families that can register a style builder (one per widget block). */
#define NN_UI_MAX_BUILDERS 32

static const nn_tokens_t * active_tokens;
static nn_style_builder_t builders[NN_UI_MAX_BUILDERS];
static uint32_t builder_count;
static nn_font_resolver_t font_resolver;

/* ---------------------------------------------------------------- placeholder fonts (PLAYBOOK §18 Q5) */

typedef struct {
    int32_t size_px;
    const lv_font_t * font;
} builtin_font_t;

/* Built-in Montserrat sizes enabled in lv_conf.h (or Kconfig), smallest first. They also carry the
 * LV_SYMBOL_* glyphs, which stand in for icons until the icon font is generated. */
static const builtin_font_t builtin_fonts[] = {
#if LV_FONT_MONTSERRAT_12
    { 12, &lv_font_montserrat_12 },
#endif
#if LV_FONT_MONTSERRAT_14
    { 14, &lv_font_montserrat_14 },
#endif
#if LV_FONT_MONTSERRAT_16
    { 16, &lv_font_montserrat_16 },
#endif
#if LV_FONT_MONTSERRAT_18
    { 18, &lv_font_montserrat_18 },
#endif
#if LV_FONT_MONTSERRAT_20
    { 20, &lv_font_montserrat_20 },
#endif
#if LV_FONT_MONTSERRAT_22
    { 22, &lv_font_montserrat_22 },
#endif
#if LV_FONT_MONTSERRAT_24
    { 24, &lv_font_montserrat_24 },
#endif
#if LV_FONT_MONTSERRAT_26
    { 26, &lv_font_montserrat_26 },
#endif
#if LV_FONT_MONTSERRAT_28
    { 28, &lv_font_montserrat_28 },
#endif
#if LV_FONT_MONTSERRAT_30
    { 30, &lv_font_montserrat_30 },
#endif
#if LV_FONT_MONTSERRAT_32
    { 32, &lv_font_montserrat_32 },
#endif
#if LV_FONT_MONTSERRAT_34
    { 34, &lv_font_montserrat_34 },
#endif
#if LV_FONT_MONTSERRAT_36
    { 36, &lv_font_montserrat_36 },
#endif
#if LV_FONT_MONTSERRAT_38
    { 38, &lv_font_montserrat_38 },
#endif
#if LV_FONT_MONTSERRAT_40
    { 40, &lv_font_montserrat_40 },
#endif
#if LV_FONT_MONTSERRAT_42
    { 42, &lv_font_montserrat_42 },
#endif
#if LV_FONT_MONTSERRAT_44
    { 44, &lv_font_montserrat_44 },
#endif
#if LV_FONT_MONTSERRAT_46
    { 46, &lv_font_montserrat_46 },
#endif
#if LV_FONT_MONTSERRAT_48
    { 48, &lv_font_montserrat_48 },
#endif
    { 0, NULL },
};

/**
 * The largest enabled built-in size that is not bigger than the token (a smaller font never grows a line
 * box, AGENTS.md rule 6); the smallest one when the token is below all of them. Weight is ignored: the
 * built-in fonts have one weight.
 */
const lv_font_t * nn_ui_builtin_font(nn_font_role_t role, int32_t size_px, uint16_t weight)
{
    LV_UNUSED(role);
    LV_UNUSED(weight);
    const lv_font_t * best = builtin_fonts[0].font;
    for(const builtin_font_t * f = builtin_fonts; f->font != NULL; f++) {
        if(f->size_px <= size_px) best = f->font;
    }
    return best != NULL ? best : LV_FONT_DEFAULT;
}

/* ---------------------------------------------------------------- tokens and theme switching */

void nn_ui_init(const nn_tokens_t * tokens)
{
    LV_ASSERT_MSG(tokens != NULL, "nn_ui_init: tokens must not be NULL");
    if(font_resolver == NULL) font_resolver = nn_ui_builtin_font;
    nn_ui_set_tokens(tokens);
}

void nn_ui_set_tokens(const nn_tokens_t * tokens)
{
    LV_ASSERT_MSG(tokens != NULL, "nn_ui_set_tokens: tokens must not be NULL");
    if(font_resolver == NULL) font_resolver = nn_ui_builtin_font;
    active_tokens = tokens;
    for(uint32_t i = 0; i < builder_count; i++) builders[i](tokens);
    /* Shared styles changed in place: every object that uses them, on every display, re-reads them. */
    lv_obj_report_style_change(NULL);
}

const nn_tokens_t * nn_ui_tokens(void)
{
    LV_ASSERT_MSG(active_tokens != NULL, "call nn_ui_init() before creating NamNam widgets");
    return active_tokens;
}

void nn_ui_register_styles(nn_style_builder_t builder)
{
    LV_ASSERT_NULL(builder);
    for(uint32_t i = 0; i < builder_count; i++) {
        if(builders[i] == builder) return;
    }
    LV_ASSERT_MSG(builder_count < NN_UI_MAX_BUILDERS, "nn_ui_register_styles: raise NN_UI_MAX_BUILDERS");
    builders[builder_count++] = builder;
    builder(nn_ui_tokens());
}

/* ---------------------------------------------------------------- fonts, colors, motion */

void nn_ui_set_font_resolver(nn_font_resolver_t resolver)
{
    font_resolver = resolver != NULL ? resolver : nn_ui_builtin_font;
    if(active_tokens != NULL) nn_ui_set_tokens(active_tokens);
}

const lv_font_t * nn_ui_font(nn_font_role_t role, int32_t size_px, uint16_t weight)
{
    if(font_resolver == NULL) font_resolver = nn_ui_builtin_font;
    const lv_font_t * font = font_resolver(role, size_px, weight);
    return font != NULL ? font : LV_FONT_DEFAULT;
}

lv_color_t nn_color(uint32_t rgb)
{
    return lv_color_hex(rgb);
}

lv_color_t nn_color_over(uint32_t layer, uint32_t base, lv_opa_t opa)
{
    return lv_color_mix(lv_color_hex(layer), lv_color_hex(base), opa);
}

void nn_line_box(const lv_font_t * font, int32_t line_height, int32_t * pad_top, int32_t * pad_bottom)
{
    int32_t leading = line_height - lv_font_get_line_height(font != NULL ? font : LV_FONT_DEFAULT);
    if(leading < 0) leading = 0;
    if(pad_top != NULL) *pad_top = leading / 2;
    if(pad_bottom != NULL) *pad_bottom = leading - leading / 2;
}

/* ---------------------------------------------------------------- spinner */

#define SPINNER_ARC_DEGREES 270 /* three quarters: the web ring hides one border side */
#define FULL_TURN_DEGREES 360

static void spin_exec(void * spinner, int32_t angle)
{
    lv_arc_set_rotation(spinner, angle);
}

lv_obj_t * nn_spinner_create(lv_obj_t * parent)
{
    lv_obj_t * arc = lv_arc_create(parent);
    lv_obj_remove_style_all(arc);
    lv_obj_set_clickable(arc, false);
    lv_obj_set_hidden(arc, true);
    lv_group_remove_obj(arc);
    lv_arc_set_bg_angles(arc, 0, FULL_TURN_DEGREES);
    lv_arc_set_angles(arc, 0, SPINNER_ARC_DEGREES);
    return arc;
}

void nn_spinner_set_spinning(lv_obj_t * spinner, bool spinning)
{
    if(spinner == NULL) return;
    lv_anim_delete(spinner, spin_exec);
    lv_obj_set_hidden(spinner, !spinning);
    if(!spinning) return;
    const nn_tokens_t * t = nn_ui_tokens();
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, spinner);
    lv_anim_set_exec_cb(&a, spin_exec);
    lv_anim_set_values(&a, 0, FULL_TURN_DEGREES);
    lv_anim_set_duration(&a, t->motion_duration_spin);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, nn_anim_path(&t->motion_easing_linear));
    lv_anim_start(&a);
}

/* ---------------------------------------------------------------- numbers */

static char decimal_mark = '.';

void nn_ui_set_decimal_mark(char mark)
{
    decimal_mark = mark != '\0' ? mark : '.';
}

int32_t nn_format_number(char * buf, size_t size, int32_t value, uint8_t decimals)
{
    uint32_t scale = 1;
    for(uint8_t i = 0; i < decimals; i++) scale *= 10;
    /* In 64 bits, so INT32_MIN has a magnitude too. */
    int64_t v = value;
    const char * sign = v < 0 ? "-" : "";
    uint64_t magnitude = (uint64_t)(v < 0 ? -v : v);
    uint32_t whole = (uint32_t)(magnitude / scale);
    uint32_t fraction = (uint32_t)(magnitude % scale);
    if(decimals == 0) return lv_snprintf(buf, size, "%s%" LV_PRIu32, sign, whole);
    return lv_snprintf(buf, size, "%s%" LV_PRIu32 "%c%0*" LV_PRIu32, sign, whole, decimal_mark, (int)decimals, fraction);
}

/* ---------------------------------------------------------------- geometry */

int32_t nn_square_width(const nn_tokens_t * tokens, int32_t height)
{
    float aspect = tokens != NULL ? tokens->display_pixel_aspect : 1.0f;
    if(!(aspect > 0.0f)) return height;
    return (int32_t)((float)height / aspect + 0.5f);
}

lv_anim_path_cb_t nn_anim_path(const nn_easing_t * easing)
{
    switch(easing != NULL ? easing->path : NN_EASING_CUSTOM) {
        case NN_EASING_LINEAR:
            return lv_anim_path_linear;
        case NN_EASING_EASE_IN:
            return lv_anim_path_ease_in;
        case NN_EASING_EASE_OUT:
            return lv_anim_path_ease_out;
        case NN_EASING_EASE_IN_OUT:
            return lv_anim_path_ease_in_out;
        case NN_EASING_OVERSHOOT:
            return lv_anim_path_overshoot;
        case NN_EASING_BOUNCE:
            return lv_anim_path_bounce;
        case NN_EASING_STEP:
            return lv_anim_path_step;
        case NN_EASING_CUSTOM:
        default:
            return lv_anim_path_ease_in_out;
    }
}
