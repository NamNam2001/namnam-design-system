/**
 * Toggle widget for LVGL 9. See nn_toggle.h and design/specimen/components/toggle.spec.json.
 *
 * How the web widget (design/specimen/components/toggle.css) maps to LVGL:
 *   .nn-toggle (the button)    lv_button with no look: the hit area, max(toggle.hit-area, track); track centered
 *   __track                    lv_obj child: pill, border, off/on colors
 *   __track::after layer       pressed styles on the track: the thumb color pre-blended into the track color
 *   __track outline            LV_STATE_FOCUS_KEY on the track; the root shows overflow and redraws the ring
 *   __thumb, translate         lv_obj child of the track; LV_STATE_CHECKED moves it with translate_x
 *   __thumb::after spinner     lv_arc in the thumb, in the track color: three quarters of a ring, turning
 *   :disabled track opacity    opa_layered on the track: track and thumb fade together, as CSS opacity does
 *   [aria-checked], states     LV_STATE_* on the root, passed down to track, thumb and spinner (state trickle)
 *
 * Only public LVGL API. Styles are shared by every toggle and rebuilt in place by nn_ui_set_tokens().
 */
#include "nn_toggle.h"

/** The spinner shows three quarters of a ring (the web hides one border side). */
#define SPINNER_ARC_DEGREES 270
#define FULL_TURN_DEGREES 360

/* ---------------------------------------------------------------- shared styles */

typedef struct {
    lv_style_t root;             /* hit area: no look, at least toggle.hit-area, centers the track */
    lv_style_t track;            /* off */
    lv_style_t track_on;         /* LV_STATE_CHECKED */
    lv_style_t track_pressed;    /* LV_STATE_PRESSED */
    lv_style_t track_on_pressed; /* LV_STATE_PRESSED | LV_STATE_CHECKED */
    lv_style_t track_focus;      /* LV_STATE_FOCUS_KEY */
    lv_style_t track_disabled;   /* LV_STATE_DISABLED */
    lv_style_t thumb;            /* off, at the left end */
    lv_style_t thumb_on;         /* LV_STATE_CHECKED: on color, at the right end */
    lv_style_t spinner_box;      /* spinner, LV_PART_MAIN */
    lv_style_t spinner_arc;      /* spinner, LV_PART_INDICATOR: off track color */
    lv_style_t spinner_arc_on;   /* spinner, LV_PART_INDICATOR | LV_STATE_CHECKED */
    lv_style_transition_dsc_t track_move;
    lv_style_transition_dsc_t thumb_move;
    lv_style_transition_dsc_t layer;
} toggle_styles_t;

static toggle_styles_t styles;
static bool styles_ready;

static const lv_style_prop_t track_props[] = { LV_STYLE_BG_COLOR, LV_STYLE_BORDER_COLOR, LV_STYLE_PROP_INV };
static const lv_style_prop_t thumb_props[] = { LV_STYLE_BG_COLOR, LV_STYLE_TRANSLATE_X, LV_STYLE_PROP_INV };
static const lv_style_prop_t layer_props[] = { LV_STYLE_BG_COLOR, LV_STYLE_PROP_INV };

/** First build: init. Later builds (theme switch): reset in place, so objects keep pointing at the same style. */
static void style_begin(lv_style_t * style)
{
    if(styles_ready) lv_style_reset(style);
    else lv_style_init(style);
}

/** The thumb's width: round on the panel, where pixels may not be square (display.pixel-aspect). */
static int32_t thumb_width(const nn_tokens_t * t)
{
    return nn_square_width(t, t->toggle_thumb_size);
}

/** How far the thumb travels from off to on: the same gap to the track's end on both sides. */
static int32_t thumb_travel(const nn_tokens_t * t)
{
    return t->toggle_width - t->toggle_height + t->toggle_thumb_size - thumb_width(t);
}

/** How far the focus ring reaches past the track: what the root must redraw around itself. */
static int32_t ring_reach(const nn_tokens_t * t)
{
    return t->stroke_focus + t->stroke_focus_offset;
}

static void build_styles(const nn_tokens_t * t)
{
    lv_anim_path_cb_t move_path = nn_anim_path(&t->toggle_easing);
    lv_style_transition_dsc_init(&styles.track_move, track_props, move_path, t->toggle_duration, 0, NULL);
    lv_style_transition_dsc_init(&styles.thumb_move, thumb_props, move_path, t->toggle_duration, 0, NULL);
    lv_style_transition_dsc_init(&styles.layer, layer_props, nn_anim_path(&t->motion_easing_standard),
                                 t->motion_duration_micro, 0, NULL);

    /* A fixed box, not content size + minimum: LVGL's flex would not center the track in the minimum. */
    lv_style_t * st = &styles.root;
    style_begin(st);
    lv_style_set_width(st, LV_MAX(t->toggle_hit_area, t->toggle_width));
    lv_style_set_height(st, LV_MAX(t->toggle_hit_area, t->toggle_height));

    st = &styles.track;
    style_begin(st);
    lv_style_set_align(st, LV_ALIGN_CENTER);
    lv_style_set_width(st, t->toggle_width);
    lv_style_set_height(st, t->toggle_height);
    lv_style_set_radius(st, t->toggle_radius);
    lv_style_set_border_width(st, t->stroke_border);
    lv_style_set_border_opa(st, LV_OPA_COVER);
    lv_style_set_border_color(st, nn_color(t->toggle_off_track_border));
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_bg_color(st, nn_color(t->toggle_off_track_bg));
    lv_style_set_transition(st, &styles.track_move);

    st = &styles.track_on;
    style_begin(st);
    lv_style_set_border_color(st, nn_color(t->toggle_on_track_border));
    lv_style_set_bg_color(st, nn_color(t->toggle_on_track_bg));

    /* The web draws the layer in the thumb color inside the border; the border keeps its color. */
    st = &styles.track_pressed;
    style_begin(st);
    lv_style_set_bg_color(st, nn_color_over(t->toggle_off_thumb, t->toggle_off_track_bg, t->opacity_state_pressed));
    lv_style_set_transition(st, &styles.layer);

    st = &styles.track_on_pressed;
    style_begin(st);
    lv_style_set_bg_color(st, nn_color_over(t->toggle_on_thumb, t->toggle_on_track_bg, t->opacity_state_pressed));
    lv_style_set_transition(st, &styles.layer);

    st = &styles.track_focus;
    style_begin(st);
    lv_style_set_outline_width(st, t->stroke_focus);
    lv_style_set_outline_pad(st, t->stroke_focus_offset);
    lv_style_set_outline_color(st, nn_color(t->focus_ring));
    lv_style_set_outline_opa(st, LV_OPA_COVER);

    st = &styles.track_disabled;
    style_begin(st);
    lv_style_set_opa_layered(st, t->toggle_disabled_opacity);

    /* Off: the thumb's gap to the track's border box is (height - thumb) / 2 on every side, as on the web. */
    int32_t gap = (t->toggle_height - t->toggle_thumb_size) / 2;
    st = &styles.thumb;
    style_begin(st);
    lv_style_set_width(st, thumb_width(t));
    lv_style_set_height(st, t->toggle_thumb_size);
    lv_style_set_radius(st, t->toggle_radius);
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_bg_color(st, nn_color(t->toggle_off_thumb));
    lv_style_set_align(st, LV_ALIGN_LEFT_MID);
    lv_style_set_x(st, gap - t->stroke_border);
    lv_style_set_transition(st, &styles.thumb_move);

    st = &styles.thumb_on;
    style_begin(st);
    lv_style_set_bg_color(st, nn_color(t->toggle_on_thumb));
    lv_style_set_translate_x(st, thumb_travel(t));

    int32_t spinner = t->toggle_thumb_size - 2 * t->toggle_spinner_inset;
    st = &styles.spinner_box;
    style_begin(st);
    lv_style_set_width(st, nn_square_width(t, spinner));
    lv_style_set_height(st, spinner);
    lv_style_set_align(st, LV_ALIGN_CENTER);
    lv_style_set_arc_opa(st, LV_OPA_TRANSP); /* no track: only the turning arc is visible */

    st = &styles.spinner_arc;
    style_begin(st);
    lv_style_set_arc_width(st, t->stroke_focus);
    lv_style_set_arc_color(st, nn_color(t->toggle_off_track_bg));
    lv_style_set_arc_opa(st, LV_OPA_COVER);
    lv_style_set_arc_rounded(st, false);

    st = &styles.spinner_arc_on;
    style_begin(st);
    lv_style_set_arc_color(st, nn_color(t->toggle_on_track_bg));

    styles_ready = true;
}

/* ---------------------------------------------------------------- per-toggle data */

typedef struct {
    lv_obj_t * track;
    lv_obj_t * thumb;
    lv_obj_t * spinner; /* lv_arc, created on the first pending */
    bool pending;
    bool drawn; /* drawn at least once: from then on, changes animate */
} toggle_data_t;

static void toggle_event_cb(lv_event_t * e);

/* The data rides on the toggle's own event callback, so obj->user_data stays free for the application. */
static toggle_data_t * data_of(lv_obj_t * obj)
{
    if(obj == NULL) return NULL;
    uint32_t count = lv_obj_get_event_count(obj);
    for(uint32_t i = 0; i < count; i++) {
        lv_event_dsc_t * dsc = lv_obj_get_event_dsc(obj, i);
        if(lv_event_dsc_get_cb(dsc) == toggle_event_cb) return lv_event_dsc_get_user_data(dsc);
    }
    return NULL;
}

static toggle_data_t * checked_data(lv_obj_t * obj)
{
    toggle_data_t * d = data_of(obj);
    if(d == NULL) LV_LOG_WARN("not a NamNam toggle (create it with nn_toggle_create)");
    return d;
}

/** Hit area: the root is at least toggle.hit-area; a platform minimum above that becomes a click margin. */
static void apply_hit_area(lv_obj_t * root)
{
    const nn_tokens_t * t = nn_ui_tokens();
    int32_t side = LV_MIN(LV_MAX(t->toggle_hit_area, t->toggle_width), LV_MAX(t->toggle_hit_area, t->toggle_height));
    int32_t missing = t->hit_area_min - side;
    int32_t margin = missing > 0 ? (missing + 1) / 2 : 0; /* each side gets half, rounded up */
    lv_obj_set_ext_click_area(root, margin);
}

/** A plain child with no look, no input and no scrolling: the toggle's parts. */
static lv_obj_t * part_create(lv_obj_t * parent)
{
    lv_obj_t * part = lv_obj_create(parent);
    lv_obj_remove_style_all(part);
    lv_obj_set_clickable(part, false);
    lv_obj_set_scrollable(part, false);
    lv_obj_set_state_trickle(part, true);
    return part;
}

/**
 * Sets the checked state; before the first draw without transitions, so a new screen shows its state instead
 * of animating into it. A local NULL transition outranks the shared ones while the state changes.
 */
static void set_checked(lv_obj_t * root, toggle_data_t * d, bool checked)
{
    if(lv_obj_has_state(root, LV_STATE_CHECKED) == checked) return;
    if(d->drawn) {
        lv_obj_set_state(root, LV_STATE_CHECKED, checked);
        return;
    }
    lv_obj_set_style_transition(d->track, NULL, LV_PART_MAIN);
    lv_obj_set_style_transition(d->thumb, NULL, LV_PART_MAIN);
    lv_obj_set_state(root, LV_STATE_CHECKED, checked);
    lv_obj_remove_local_style_prop(d->track, LV_STYLE_TRANSITION, LV_PART_MAIN);
    lv_obj_remove_local_style_prop(d->thumb, LV_STYLE_TRANSITION, LV_PART_MAIN);
}

/* ---------------------------------------------------------------- spinner */

static void spin_exec(void * spinner, int32_t angle)
{
    lv_arc_set_rotation(spinner, angle);
}

static lv_obj_t * spinner_create(lv_obj_t * thumb)
{
    lv_obj_t * arc = lv_arc_create(thumb);
    lv_obj_remove_style_all(arc);
    lv_obj_set_clickable(arc, false);
    lv_obj_set_hidden(arc, true);
    lv_group_remove_obj(arc);
    lv_arc_set_bg_angles(arc, 0, FULL_TURN_DEGREES);
    lv_arc_set_angles(arc, 0, SPINNER_ARC_DEGREES);
    lv_obj_add_style(arc, &styles.spinner_box, LV_PART_MAIN);
    lv_obj_add_style(arc, &styles.spinner_arc, LV_PART_INDICATOR);
    lv_obj_add_style(arc, &styles.spinner_arc_on, (lv_style_selector_t)LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_add_state(arc, lv_obj_get_state(thumb)); /* born after the toggle's states were passed down */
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
static void toggle_event_cb(lv_event_t * e)
{
    lv_obj_t * root = lv_event_get_current_target_obj(e);
    toggle_data_t * d = lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

    switch(code) {
        case LV_EVENT_DELETE:
            /* LVGL drops every event callback right after LV_EVENT_DELETE, so nothing reads d after this. */
            lv_free(d);
            return;
        case LV_EVENT_DRAW_MAIN_BEGIN:
            d->drawn = true;
            return;
        case LV_EVENT_REFR_EXT_DRAW_SIZE:
            /* The focus ring is drawn by the track, past the root: the root must redraw that far around itself. */
            lv_event_set_ext_draw_size(e, ring_reach(nn_ui_tokens()));
            return;
        case LV_EVENT_STYLE_CHANGED:
            apply_hit_area(root);
            return;
        default:
            break;
    }
    if(!is_activation(code)) return;
    if(d->pending) {
        /* Pending ignores taps (spec "behavior"): stop here, before the app's callbacks and bubbling. */
        lv_event_stop_processing(e);
        return;
    }
    if(code == LV_EVENT_CLICKED) {
        set_checked(root, d, !lv_obj_has_state(root, LV_STATE_CHECKED));
        lv_obj_send_event(root, LV_EVENT_VALUE_CHANGED, NULL);
    }
}

/* ---------------------------------------------------------------- public API */

lv_obj_t * nn_toggle_create(lv_obj_t * parent)
{
    nn_ui_register_styles(build_styles);

    toggle_data_t * d = lv_malloc_zeroed(sizeof(*d));
    LV_ASSERT_MALLOC(d);
    if(d == NULL) return NULL;

    lv_obj_t * root = lv_button_create(parent); /* a button: in the focus group, and a control for nn_audit */
    lv_obj_remove_style_all(root);              /* NamNam styles only: drop whatever the LVGL theme added */
    lv_obj_set_scrollable(root, false);
    lv_obj_set_overflow_visible(root, true);    /* the focus ring reaches past the hit area's sides */
    lv_obj_set_state_trickle(root, true);
    lv_obj_add_style(root, &styles.root, LV_PART_MAIN);

    d->track = part_create(root);
    lv_obj_add_style(d->track, &styles.track, LV_PART_MAIN);
    lv_obj_add_style(d->track, &styles.track_on, LV_STATE_CHECKED);
    lv_obj_add_style(d->track, &styles.track_pressed, LV_STATE_PRESSED);
    lv_obj_add_style(d->track, &styles.track_on_pressed, (lv_style_selector_t)LV_STATE_PRESSED | LV_STATE_CHECKED);
    lv_obj_add_style(d->track, &styles.track_focus, LV_STATE_FOCUS_KEY);
    lv_obj_add_style(d->track, &styles.track_disabled, LV_STATE_DISABLED);

    d->thumb = part_create(d->track);
    lv_obj_add_style(d->thumb, &styles.thumb, LV_PART_MAIN);
    lv_obj_add_style(d->thumb, &styles.thumb_on, LV_STATE_CHECKED);

    lv_obj_add_event_cb(root, toggle_event_cb, LV_EVENT_ALL | LV_EVENT_PREPROCESS, d);
    apply_hit_area(root);
    lv_obj_refresh_ext_draw_size(root);
    return root;
}

void nn_toggle_set_checked(lv_obj_t * toggle, bool checked)
{
    toggle_data_t * d = checked_data(toggle);
    if(d == NULL) return;
    set_checked(toggle, d, checked);
}

void nn_toggle_set_pending(lv_obj_t * toggle, bool pending)
{
    toggle_data_t * d = checked_data(toggle);
    if(d == NULL || d->pending == pending) return;
    d->pending = pending;
    if(pending) {
        if(d->spinner == NULL) d->spinner = spinner_create(d->thumb);
        lv_obj_set_hidden(d->spinner, false);
        spinner_start(d->spinner);
    }
    else if(d->spinner != NULL) {
        lv_anim_delete(d->spinner, spin_exec);
        lv_obj_set_hidden(d->spinner, true);
    }
}

bool nn_toggle_get_checked(lv_obj_t * toggle)
{
    return checked_data(toggle) != NULL && lv_obj_has_state(toggle, LV_STATE_CHECKED);
}

bool nn_toggle_get_pending(lv_obj_t * toggle)
{
    toggle_data_t * d = checked_data(toggle);
    return d != NULL && d->pending;
}

bool nn_toggle_is(lv_obj_t * obj)
{
    return data_of(obj) != NULL;
}
