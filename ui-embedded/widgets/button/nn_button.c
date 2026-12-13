/**
 * Button widget for LVGL 9. See nn_button.h and design/specimen/components/button.spec.json.
 *
 * How the web widget (design/specimen/components/button.css) maps to LVGL:
 *   .nn-button                lv_button + shared styles (base, size, variant); flex row, centered
 *   ::after state layer       pressed style: the layer pre-blended into bg (ghost: content color at opacity)
 *   :focus-visible outline    LV_STATE_FOCUS_KEY: outline + outline_pad
 *   :disabled > * opacity     text_opa on the button; the icon and label inherit it
 *   __icon, __label           lv_label children; the label is one line and ends in dots when space runs out
 *   __spinner                 lv_arc: a 270 degree arc turned linearly, like the web's border ring
 *   [aria-busy]               loading flag: content transparent, spinner shown, clicks swallowed
 *
 * Only public LVGL API. Styles are shared by every button and rebuilt in place when the token table
 * changes (nn_ui_set_tokens), so a theme switch costs no per-object work beyond LVGL's refresh.
 */
#include "nn_button.h"

/** The spinner shows three quarters of a ring (the web hides one border side). */
#define SPINNER_ARC_DEGREES 270
#define FULL_TURN_DEGREES 360

/* ---------------------------------------------------------------- shared styles */

typedef struct {
    lv_style_t base;
    lv_style_t focus;
    lv_style_t size[NN_BUTTON_SIZE_COUNT];
    lv_style_t icon_only[NN_BUTTON_SIZE_COUNT];
    lv_style_t variant[NN_BUTTON_VARIANT_COUNT];
    lv_style_t pressed[NN_BUTTON_VARIANT_COUNT];
    lv_style_t disabled[NN_BUTTON_VARIANT_COUNT];
    lv_style_t icon[NN_BUTTON_SIZE_COUNT];            /* icon child */
    lv_style_t spinner_box[NN_BUTTON_SIZE_COUNT];     /* spinner, LV_PART_MAIN */
    lv_style_t spinner_arc[NN_BUTTON_VARIANT_COUNT];  /* spinner, LV_PART_INDICATOR */
    lv_style_transition_dsc_t transition;
} button_styles_t;

static button_styles_t styles;
static bool styles_ready;

static const lv_style_prop_t transition_props[] = { LV_STYLE_BG_COLOR, LV_STYLE_BG_OPA, LV_STYLE_PROP_INV };

/* Any part, any state: removes a shared style wherever it was attached. */
#define ANY_SELECTOR ((lv_style_selector_t)LV_PART_ANY | (lv_style_selector_t)LV_STATE_ANY)

typedef struct {
    uint32_t bg;
    uint32_t fg;
    uint32_t border;
    uint32_t layer; /* state layer color: dark fill on filled variants, the content color otherwise */
    bool filled;    /* false: transparent background and border (ghost) */
} variant_tokens_t;

typedef struct {
    int32_t height;
    int32_t padding_x;
    int32_t icon;
} size_tokens_t;

static variant_tokens_t variant_tokens(const nn_tokens_t * t, nn_button_variant_t variant)
{
    variant_tokens_t v;
    switch(variant) {
        case NN_BUTTON_VARIANT_SECONDARY:
            v.bg = t->button_secondary_bg;
            v.fg = t->button_secondary_fg;
            v.border = t->button_secondary_border;
            v.layer = t->button_secondary_fg;
            v.filled = true;
            break;
        case NN_BUTTON_VARIANT_GHOST:
            /* No fill: the layer is drawn in the content color, at the state opacity, over whatever is behind. */
            v.bg = t->button_ghost_fg;
            v.fg = t->button_ghost_fg;
            v.border = t->button_ghost_fg;
            v.layer = t->button_ghost_fg;
            v.filled = false;
            break;
        case NN_BUTTON_VARIANT_DANGER:
            v.bg = t->button_danger_bg;
            v.fg = t->button_danger_fg;
            v.border = t->button_danger_border;
            v.layer = t->button_state_layer_fill;
            v.filled = true;
            break;
        case NN_BUTTON_VARIANT_PRIMARY:
        default:
            v.bg = t->button_primary_bg;
            v.fg = t->button_primary_fg;
            v.border = t->button_primary_border;
            v.layer = t->button_state_layer_fill;
            v.filled = true;
            break;
    }
    return v;
}

static size_tokens_t size_tokens(const nn_tokens_t * t, nn_button_size_t size)
{
    size_tokens_t s;
    switch(size) {
        case NN_BUTTON_SIZE_SM:
            s.height = t->button_height_sm;
            s.padding_x = t->button_padding_x_sm;
            s.icon = t->button_icon_size_sm;
            break;
        case NN_BUTTON_SIZE_LG:
            s.height = t->button_height_lg;
            s.padding_x = t->button_padding_x_lg;
            s.icon = t->button_icon_size_lg;
            break;
        case NN_BUTTON_SIZE_MD:
        default:
            s.height = t->button_height_md;
            s.padding_x = t->button_padding_x_md;
            s.icon = t->button_icon_size_md;
            break;
    }
    return s;
}

/** First build: init. Later builds (theme switch): reset in place, so objects keep pointing at the same style. */
static void style_begin(lv_style_t * style)
{
    if(styles_ready) lv_style_reset(style);
    else lv_style_init(style);
}

/**
 * A button is never narrower than it looks tall (panel pixels may not be square) nor than the touch minimum;
 * the touch minimum wins where the two disagree (sm on the 7" panel: 46 px would look square, 48 px is required).
 */
static int32_t min_width(const nn_tokens_t * t, int32_t height)
{
    return LV_MAX(nn_square_width(t, height), t->hit_area_min);
}

static void build_styles(const nn_tokens_t * t)
{
    lv_style_transition_dsc_init(&styles.transition, transition_props, nn_anim_path(&t->motion_easing_standard),
                                 t->motion_duration_micro, 0, NULL);

    lv_style_t * st = &styles.base;
    style_begin(st);
    lv_style_set_radius(st, t->button_radius);
    lv_style_set_border_width(st, t->button_border_width);
    lv_style_set_border_opa(st, LV_OPA_COVER);
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_pad_top(st, t->space_none);
    lv_style_set_pad_bottom(st, t->space_none);
    lv_style_set_pad_column(st, t->button_gap);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_text_font(st, nn_ui_font(NN_FONT_TEXT, t->button_font_size, t->button_font_weight));
    lv_style_set_transition(st, &styles.transition);

    st = &styles.focus;
    style_begin(st);
    lv_style_set_outline_width(st, t->stroke_focus);
    lv_style_set_outline_pad(st, t->stroke_focus_offset);
    lv_style_set_outline_color(st, nn_color(t->focus_ring));
    lv_style_set_outline_opa(st, LV_OPA_COVER);

    for(int i = 0; i < NN_BUTTON_SIZE_COUNT; i++) {
        size_tokens_t s = size_tokens(t, (nn_button_size_t)i);

        st = &styles.size[i];
        style_begin(st);
        lv_style_set_height(st, s.height);
        lv_style_set_min_width(st, min_width(t, s.height));
        lv_style_set_pad_left(st, s.padding_x);
        lv_style_set_pad_right(st, s.padding_x);

        st = &styles.icon_only[i];
        style_begin(st);
        lv_style_set_width(st, min_width(t, s.height)); /* looks square on the panel */
        lv_style_set_pad_left(st, t->space_none);
        lv_style_set_pad_right(st, t->space_none);

        st = &styles.icon[i];
        style_begin(st);
        lv_style_set_width(st, s.icon);
        lv_style_set_text_font(st, nn_ui_font(NN_FONT_ICON, s.icon, (uint16_t)t->icon_weight)); /* web: wght icon.weight */
        lv_style_set_text_align(st, LV_TEXT_ALIGN_CENTER);

        st = &styles.spinner_box[i];
        style_begin(st);
        lv_style_set_width(st, s.icon);
        lv_style_set_height(st, s.icon);
        lv_style_set_arc_opa(st, LV_OPA_TRANSP); /* no track: only the turning arc is visible */
    }

    for(int i = 0; i < NN_BUTTON_VARIANT_COUNT; i++) {
        variant_tokens_t v = variant_tokens(t, (nn_button_variant_t)i);

        st = &styles.variant[i];
        style_begin(st);
        lv_style_set_bg_color(st, nn_color(v.bg));
        lv_style_set_border_color(st, nn_color(v.border));
        lv_style_set_text_color(st, nn_color(v.fg));
        if(!v.filled) {
            lv_style_set_bg_opa(st, LV_OPA_TRANSP);
            lv_style_set_border_opa(st, LV_OPA_TRANSP);
        }

        st = &styles.pressed[i];
        style_begin(st);
        if(v.filled) {
            lv_style_set_bg_color(st, nn_color_over(v.layer, v.bg, t->opacity_state_pressed));
        }
        else {
            lv_style_set_bg_color(st, nn_color(v.layer));
            lv_style_set_bg_opa(st, t->opacity_state_pressed);
        }

        st = &styles.disabled[i];
        style_begin(st);
        if(v.filled) {
            lv_style_set_bg_color(st, nn_color(t->button_disabled_bg));
            lv_style_set_border_color(st, nn_color(t->button_disabled_border));
        }
        lv_style_set_text_color(st, nn_color(t->button_disabled_fg));
        lv_style_set_text_opa(st, t->button_disabled_opacity);

        st = &styles.spinner_arc[i];
        style_begin(st);
        lv_style_set_arc_width(st, t->stroke_icon);
        lv_style_set_arc_color(st, nn_color(v.fg));
        lv_style_set_arc_opa(st, LV_OPA_COVER);
        lv_style_set_arc_rounded(st, false);
    }

    styles_ready = true;
}

/* ---------------------------------------------------------------- per-button data */

typedef struct {
    nn_button_variant_t variant;
    nn_button_size_t size;
    bool loading;
    lv_obj_t * icon;    /* lv_label with the icon glyph, or NULL */
    lv_obj_t * label;   /* lv_label with the text, or NULL */
    lv_obj_t * spinner; /* lv_arc, created on the first loading */
} button_data_t;

static void button_event_cb(lv_event_t * e);

/* The data rides on the button's own event callback, so obj->user_data stays free for the application. */
static button_data_t * data_of(lv_obj_t * obj)
{
    if(obj == NULL) return NULL;
    uint32_t count = lv_obj_get_event_count(obj);
    for(uint32_t i = 0; i < count; i++) {
        lv_event_dsc_t * dsc = lv_obj_get_event_dsc(obj, i);
        if(lv_event_dsc_get_cb(dsc) == button_event_cb) return lv_event_dsc_get_user_data(dsc);
    }
    return NULL;
}

static button_data_t * checked_data(lv_obj_t * obj)
{
    button_data_t * d = data_of(obj);
    if(d == NULL) LV_LOG_WARN("not a NamNam button (create it with nn_button_create)");
    return d;
}

static bool is_icon_only(const button_data_t * d)
{
    return d->icon != NULL && d->label == NULL;
}

static void remove_styles(lv_obj_t * obj, lv_style_t * list, int count)
{
    for(int i = 0; i < count; i++) lv_obj_remove_style(obj, &list[i], ANY_SELECTOR);
}

/** Hit area: a control smaller than hit-area.min gets the rest as an invisible click margin (AGENTS.md rule 6). */
static void apply_hit_area(lv_obj_t * button, const button_data_t * d)
{
    const nn_tokens_t * t = nn_ui_tokens();
    int32_t missing = t->hit_area_min - size_tokens(t, d->size).height;
    int32_t margin = missing > 0 ? (missing + 1) / 2 : 0; /* each side gets half, rounded up */
    lv_obj_set_ext_click_area(button, margin);
}

/** Re-attaches the shared styles that match variant, size and shape. Local styles of the application stay. */
static void apply_styles(lv_obj_t * button, const button_data_t * d)
{
    lv_obj_remove_style(button, &styles.base, ANY_SELECTOR);
    lv_obj_remove_style(button, &styles.focus, ANY_SELECTOR);
    remove_styles(button, styles.size, NN_BUTTON_SIZE_COUNT);
    remove_styles(button, styles.icon_only, NN_BUTTON_SIZE_COUNT);
    remove_styles(button, styles.variant, NN_BUTTON_VARIANT_COUNT);
    remove_styles(button, styles.pressed, NN_BUTTON_VARIANT_COUNT);
    remove_styles(button, styles.disabled, NN_BUTTON_VARIANT_COUNT);

    /* Later styles win for the same state: shape after size, so icon-only drops the side padding. */
    lv_obj_add_style(button, &styles.base, LV_PART_MAIN);
    lv_obj_add_style(button, &styles.size[d->size], LV_PART_MAIN);
    if(is_icon_only(d)) lv_obj_add_style(button, &styles.icon_only[d->size], LV_PART_MAIN);
    lv_obj_add_style(button, &styles.variant[d->variant], LV_PART_MAIN);
    lv_obj_add_style(button, &styles.pressed[d->variant], LV_STATE_PRESSED);
    lv_obj_add_style(button, &styles.disabled[d->variant], LV_STATE_DISABLED);
    lv_obj_add_style(button, &styles.focus, LV_STATE_FOCUS_KEY);

    if(d->icon != NULL) {
        remove_styles(d->icon, styles.icon, NN_BUTTON_SIZE_COUNT);
        lv_obj_add_style(d->icon, &styles.icon[d->size], LV_PART_MAIN);
    }
    if(d->spinner != NULL) {
        remove_styles(d->spinner, styles.spinner_box, NN_BUTTON_SIZE_COUNT);
        remove_styles(d->spinner, styles.spinner_arc, NN_BUTTON_VARIANT_COUNT);
        lv_obj_add_style(d->spinner, &styles.spinner_box[d->size], LV_PART_MAIN);
        lv_obj_add_style(d->spinner, &styles.spinner_arc[d->variant], LV_PART_INDICATOR);
    }
    apply_hit_area(button, d);
}

/* ---------------------------------------------------------------- label fit (ellipsis) */

/** True when the width comes from the application or the layout (fixed, flex grow, grid stretch), not the content. */
static bool width_is_given(lv_obj_t * button)
{
    if(lv_obj_get_style_width(button, LV_PART_MAIN) != LV_SIZE_CONTENT) return true;
    if(lv_obj_get_style_flex_grow(button, LV_PART_MAIN) > 0) return true;
    lv_obj_t * parent = lv_obj_get_parent(button);
    return parent != NULL && lv_obj_get_style_layout(parent, LV_PART_MAIN) == LV_LAYOUT_GRID &&
           lv_obj_get_style_grid_cell_x_align(button, LV_PART_MAIN) == LV_GRID_ALIGN_STRETCH;
}

/**
 * The width the label has to live in: the button's width when it is given (fixed, flex grow, grid
 * stretch), else the parent's content width (the web's max-width: 100%), else unlimited.
 */
static int32_t label_box_width(lv_obj_t * button)
{
    if(width_is_given(button)) return lv_obj_get_width(button);
    lv_obj_t * parent = lv_obj_get_parent(button);
    if(parent != NULL && lv_obj_get_style_width(parent, LV_PART_MAIN) != LV_SIZE_CONTENT) {
        return lv_obj_get_content_width(parent);
    }
    return LV_COORD_MAX;
}

/** Caps the label so a long text ends in dots instead of pushing the button out of its container. */
static void fit_label(lv_obj_t * button, const button_data_t * d)
{
    if(d->label == NULL) return;
    int32_t max_width = LV_COORD_MAX;
    int32_t box = label_box_width(button);
    if(box != LV_COORD_MAX) {
        int32_t avail = box - lv_obj_get_style_pad_left(button, LV_PART_MAIN) -
                        lv_obj_get_style_pad_right(button, LV_PART_MAIN) -
                        2 * lv_obj_get_style_border_width(button, LV_PART_MAIN);
        if(d->icon != NULL) {
            avail -= lv_obj_get_style_width(d->icon, LV_PART_MAIN) + lv_obj_get_style_pad_column(button, LV_PART_MAIN);
        }
        lv_point_t natural;
        lv_text_get_size(&natural, lv_label_get_text(d->label), lv_obj_get_style_text_font(d->label, LV_PART_MAIN),
                         lv_obj_get_style_text_letter_space(d->label, LV_PART_MAIN), 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
        /* avail <= 0 means the layout has not run yet: leave the label alone until SIZE_CHANGED. */
        if(avail > 0 && natural.x > avail) max_width = avail;
    }
    if(lv_obj_get_style_max_width(d->label, LV_PART_MAIN) != max_width) {
        lv_obj_set_style_max_width(d->label, max_width, LV_PART_MAIN);
    }
}

/* ---------------------------------------------------------------- spinner */

static void spin_exec(void * spinner, int32_t angle)
{
    lv_arc_set_rotation(spinner, angle);
}

static lv_obj_t * spinner_create(lv_obj_t * button)
{
    lv_obj_t * arc = lv_arc_create(button);
    lv_obj_remove_style_all(arc);
    lv_obj_set_clickable(arc, false);
    lv_obj_set_floating(arc, true);
    lv_obj_set_hidden(arc, true);
    lv_group_remove_obj(arc);
    lv_arc_set_bg_angles(arc, 0, FULL_TURN_DEGREES);
    lv_arc_set_angles(arc, 0, SPINNER_ARC_DEGREES);
    lv_obj_align(arc, LV_ALIGN_CENTER, 0, 0);
    return arc;
}

static void spinner_start(lv_obj_t * spinner)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_anim_delete(spinner, spin_exec);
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

/* ---------------------------------------------------------------- events */

static bool is_activation(lv_event_code_t code)
{
    switch(code) {
        case LV_EVENT_SHORT_CLICKED:
        case LV_EVENT_SINGLE_CLICKED:
        case LV_EVENT_DOUBLE_CLICKED:
        case LV_EVENT_TRIPLE_CLICKED:
        case LV_EVENT_LONG_PRESSED:
        case LV_EVENT_LONG_PRESSED_REPEAT:
        case LV_EVENT_CLICKED:
            return true;
        default:
            return false;
    }
}

/* Registered as a pre-process callback: it runs before LVGL's class handler and the application's callbacks. */
static void button_event_cb(lv_event_t * e)
{
    lv_obj_t * button = lv_event_get_current_target_obj(e);
    button_data_t * d = lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_DELETE) {
        /* LVGL drops every event callback right after LV_EVENT_DELETE, so nothing reads d after this. */
        lv_free(d);
        return;
    }
    if(d->loading && is_activation(code)) {
        /* Loading blocks activation (spec "behavior"): stop here, before the app's callbacks and bubbling. */
        lv_event_stop_processing(e);
        return;
    }
    if(code == LV_EVENT_SIZE_CHANGED || code == LV_EVENT_STYLE_CHANGED) {
        fit_label(button, d);
        if(code == LV_EVENT_STYLE_CHANGED) apply_hit_area(button, d);
    }
}

/* ---------------------------------------------------------------- public API */

lv_obj_t * nn_button_create(lv_obj_t * parent)
{
    nn_ui_register_styles(build_styles);

    button_data_t * d = lv_malloc_zeroed(sizeof(*d));
    LV_ASSERT_MALLOC(d);
    if(d == NULL) return NULL;
    d->variant = NN_BUTTON_VARIANT_PRIMARY;
    d->size = NN_BUTTON_SIZE_MD;

    lv_obj_t * button = lv_button_create(parent);
    lv_obj_remove_style_all(button); /* NamNam styles only: drop whatever the LVGL theme added */
    lv_obj_add_event_cb(button, button_event_cb, LV_EVENT_ALL | LV_EVENT_PREPROCESS, d);
    apply_styles(button, d);
    return button;
}

void nn_button_set_variant(lv_obj_t * button, nn_button_variant_t variant)
{
    button_data_t * d = checked_data(button);
    if(d == NULL || variant >= NN_BUTTON_VARIANT_COUNT) return;
    d->variant = variant;
    apply_styles(button, d);
}

void nn_button_set_size(lv_obj_t * button, nn_button_size_t size)
{
    button_data_t * d = checked_data(button);
    if(d == NULL || size >= NN_BUTTON_SIZE_COUNT) return;
    d->size = size;
    apply_styles(button, d);
    fit_label(button, d);
}

static lv_obj_t * content_label_create(lv_obj_t * button, const button_data_t * d)
{
    lv_obj_t * label = lv_label_create(button);
    lv_obj_remove_style_all(label);
    if(d->loading) lv_obj_set_style_opa(label, LV_OPA_TRANSP, LV_PART_MAIN);
    return label;
}

void nn_button_set_text(lv_obj_t * button, const char * text)
{
    button_data_t * d = checked_data(button);
    if(d == NULL) return;
    if(text == NULL || text[0] == '\0') {
        if(d->label != NULL) lv_obj_delete(d->label);
        d->label = NULL;
    }
    else {
        if(d->label == NULL) {
            d->label = content_label_create(button, d);
            lv_label_set_long_mode(d->label, LV_LABEL_LONG_MODE_DOTS);
            lv_label_set_max_lines(d->label, 1);
        }
        lv_label_set_text(d->label, text);
    }
    apply_styles(button, d);
    fit_label(button, d);
}

void nn_button_set_icon(lv_obj_t * button, const char * glyph)
{
    button_data_t * d = checked_data(button);
    if(d == NULL) return;
    if(glyph == NULL || glyph[0] == '\0') {
        if(d->icon != NULL) lv_obj_delete(d->icon);
        d->icon = NULL;
    }
    else {
        if(d->icon == NULL) {
            d->icon = content_label_create(button, d);
            lv_obj_move_to_index(d->icon, 0); /* the icon leads, as in the web markup */
        }
        lv_label_set_text_static(d->icon, glyph);
    }
    apply_styles(button, d);
    fit_label(button, d);
}

void nn_button_set_loading(lv_obj_t * button, bool loading)
{
    button_data_t * d = checked_data(button);
    if(d == NULL || d->loading == loading) return;
    d->loading = loading;

    /* Transparent, not hidden: hidden children would leave the layout and the button would shrink. */
    lv_opa_t content = loading ? LV_OPA_TRANSP : LV_OPA_COVER;
    if(d->icon != NULL) lv_obj_set_style_opa(d->icon, content, LV_PART_MAIN);
    if(d->label != NULL) lv_obj_set_style_opa(d->label, content, LV_PART_MAIN);

    if(loading) {
        if(d->spinner == NULL) {
            d->spinner = spinner_create(button);
            apply_styles(button, d);
        }
        lv_obj_set_hidden(d->spinner, false);
        spinner_start(d->spinner);
    }
    else if(d->spinner != NULL) {
        lv_anim_delete(d->spinner, spin_exec);
        lv_obj_set_hidden(d->spinner, true);
    }
}

nn_button_variant_t nn_button_get_variant(lv_obj_t * button)
{
    button_data_t * d = checked_data(button);
    return d != NULL ? d->variant : NN_BUTTON_VARIANT_PRIMARY;
}

nn_button_size_t nn_button_get_size(lv_obj_t * button)
{
    button_data_t * d = checked_data(button);
    return d != NULL ? d->size : NN_BUTTON_SIZE_MD;
}

bool nn_button_get_loading(lv_obj_t * button)
{
    button_data_t * d = checked_data(button);
    return d != NULL && d->loading;
}

bool nn_button_is(lv_obj_t * obj)
{
    return data_of(obj) != NULL;
}
