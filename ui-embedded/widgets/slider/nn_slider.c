/**
 * Slider widget for LVGL 9. See nn_slider.h and design/specimen/components/slider.spec.json.
 *
 * How the web widget (design/specimen/components/slider.css) maps to LVGL:
 *   .nn-slider (the root)      lv_button with no look: the hit area, 100% wide, slider.hit-area tall
 *   __track                    lv_obj child, thumb-size / 2 in from both ends: pill, border, track color
 *   __fill                     lv_obj child of the track, inside its border: from the minimum to the value
 *   __range                    lv_obj child of the root, under the track (the web nests it in the track: same place)
 *   __thumb                    lv_obj child drawn last; its center moves along the track's border box
 *   __thumb::after halo        the thumb's outline at the pressed opacity, plus the thumb's colors pre-blended: the
 *                              same pixels as the web's disc over the thumb, and nn_audit sees it as a decoration
 *   :focus-visible outline     LV_STATE_FOCUS_KEY outline on the thumb
 *   [aria-disabled] opacity    opa_layered on track, range and thumb, each a layer as with CSS opacity
 *
 * Positions come from the root's width and the tokens, in place(), when the size, value or tokens change.
 * Only public LVGL API. Styles are shared by every slider and rebuilt in place by nn_ui_set_tokens().
 */
#include "nn_slider.h"

#define DEFAULT_MAX 100

/* ---------------------------------------------------------------- shared styles */

typedef struct {
    lv_style_t root;          /* hit area: no look */
    lv_style_t track;
    lv_style_t fill;
    lv_style_t range;
    lv_style_t thumb;
    lv_style_t thumb_pressed; /* LV_STATE_PRESSED: halo */
    lv_style_t thumb_focus;   /* LV_STATE_FOCUS_KEY: ring */
    lv_style_t faded;         /* LV_STATE_DISABLED: track, range and thumb */
} slider_styles_t;

static slider_styles_t styles;
static bool styles_ready;

static void style_begin(lv_style_t * style)
{
    if(styles_ready) lv_style_reset(style);
    else lv_style_init(style);
}

/** How far the track stays in from each end of the root, so the thumb's center can reach the track's ends. */
static int32_t track_inset(const nn_tokens_t * t)
{
    return t->slider_thumb_size / 2;
}

/** How far the halo reaches past the thumb's border box: the web's inset of -thumb / 2 on its padding box. */
static int32_t halo_reach(const nn_tokens_t * t)
{
    return track_inset(t) - t->stroke_border;
}

/** How far the thumb's decorations (halo, focus ring) reach past the root: what the root must redraw. */
static int32_t decoration_reach(const nn_tokens_t * t)
{
    return LV_MAX(halo_reach(t), t->stroke_focus + t->stroke_focus_offset);
}

static void build_styles(const nn_tokens_t * t)
{
    lv_style_t * st = &styles.root;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, t->slider_hit_area);

    /* The width is set per slider in place(): the root's width minus the thumb. */
    st = &styles.track;
    style_begin(st);
    lv_style_set_align(st, LV_ALIGN_LEFT_MID);
    lv_style_set_x(st, track_inset(t));
    lv_style_set_height(st, t->slider_track_height);
    lv_style_set_radius(st, t->slider_radius);
    lv_style_set_border_width(st, t->stroke_border);
    lv_style_set_border_opa(st, LV_OPA_COVER);
    lv_style_set_border_color(st, nn_color(t->slider_track_border));
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_bg_color(st, nn_color(t->slider_track_bg));

    st = &styles.fill;
    style_begin(st);
    lv_style_set_height(st, lv_pct(100));
    lv_style_set_radius(st, t->slider_radius);
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_bg_color(st, nn_color(t->slider_fill_bg));

    st = &styles.range;
    style_begin(st);
    lv_style_set_height(st, t->stroke_focus);
    lv_style_set_radius(st, t->slider_radius);
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_bg_color(st, nn_color(t->slider_range_bg));

    st = &styles.thumb;
    style_begin(st);
    lv_style_set_align(st, LV_ALIGN_LEFT_MID);
    lv_style_set_width(st, nn_square_width(t, t->slider_thumb_size));
    lv_style_set_height(st, t->slider_thumb_size);
    lv_style_set_radius(st, t->slider_radius);
    lv_style_set_border_width(st, t->stroke_border);
    lv_style_set_border_opa(st, LV_OPA_COVER);
    lv_style_set_border_color(st, nn_color(t->slider_thumb_border));
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_bg_color(st, nn_color(t->slider_thumb_bg));

    /* Shown at once, no fade: LVGL would fade the ring's opacity down from the focus ring's. */
    st = &styles.thumb_pressed;
    style_begin(st);
    lv_style_set_bg_color(st, nn_color_over(t->slider_fill_bg, t->slider_thumb_bg, t->opacity_state_pressed));
    lv_style_set_border_color(st, nn_color_over(t->slider_fill_bg, t->slider_thumb_border, t->opacity_state_pressed));
    lv_style_set_outline_width(st, halo_reach(t));
    lv_style_set_outline_pad(st, 0);
    lv_style_set_outline_color(st, nn_color(t->slider_fill_bg));
    lv_style_set_outline_opa(st, t->opacity_state_pressed);

    st = &styles.thumb_focus;
    style_begin(st);
    lv_style_set_outline_width(st, t->stroke_focus);
    lv_style_set_outline_pad(st, t->stroke_focus_offset);
    lv_style_set_outline_color(st, nn_color(t->focus_ring));
    lv_style_set_outline_opa(st, LV_OPA_COVER);

    st = &styles.faded;
    style_begin(st);
    lv_style_set_opa_layered(st, t->slider_disabled_opacity);

    styles_ready = true;
}

/* ---------------------------------------------------------------- per-slider data */

typedef struct {
    lv_obj_t * track;
    lv_obj_t * fill;
    lv_obj_t * range;
    lv_obj_t * thumb;
    int32_t min;
    int32_t max;
    int32_t step;
    int32_t value;
    int32_t normal_low;
    int32_t normal_high;
    bool normal;   /* the normal band is shown */
    bool dragging; /* a finger moved the value: LV_EVENT_READY on release */
} slider_data_t;

static void slider_event_cb(lv_event_t * e);

/* The data rides on the slider's own event callback, so obj->user_data stays free for the application. */
static slider_data_t * data_of(lv_obj_t * obj)
{
    if(obj == NULL) return NULL;
    uint32_t count = lv_obj_get_event_count(obj);
    for(uint32_t i = 0; i < count; i++) {
        lv_event_dsc_t * dsc = lv_obj_get_event_dsc(obj, i);
        if(lv_event_dsc_get_cb(dsc) == slider_event_cb) return lv_event_dsc_get_user_data(dsc);
    }
    return NULL;
}

static slider_data_t * checked_data(lv_obj_t * obj)
{
    slider_data_t * d = data_of(obj);
    if(d == NULL) LV_LOG_WARN("not a NamNam slider (create it with nn_slider_create)");
    return d;
}

/* ---------------------------------------------------------------- arithmetic */

static int64_t floor_div(int64_t a, int64_t b)
{
    int64_t q = a / b;
    if(a % b != 0 && ((a < 0) != (b < 0))) q--;
    return q;
}

/** num / den rounded like Math.round (halves up), den > 0. */
static int32_t round_div(int64_t num, int64_t den)
{
    return (int32_t)floor_div(2 * num + den, 2 * den);
}

static int32_t clamp(const slider_data_t * d, int64_t v)
{
    return (int32_t)(v < d->min ? d->min : v > d->max ? d->max : v);
}

/** The value num / den snapped to a multiple of the step, then clamped: the web's clamp(). */
static int32_t snap(const slider_data_t * d, int64_t num, int64_t den)
{
    return clamp(d, (int64_t)round_div(num, den * d->step) * d->step);
}

/* ---------------------------------------------------------------- layout */

/** Places fill, band and thumb for the value, from the root's width and the tokens (the web's calc()s). */
static void place(lv_obj_t * root, slider_data_t * d)
{
    const nn_tokens_t * t = nn_ui_tokens();
    int64_t span = (int64_t)d->max - d->min;
    int32_t track_w = LV_MAX(lv_obj_get_width(root) - t->slider_thumb_size, 0);
    int32_t inner_w = LV_MAX(track_w - 2 * t->stroke_border, 0); /* the track's padding box: fill and band */
    int64_t from_min = (int64_t)d->value - d->min;

    lv_obj_set_width(d->track, track_w);
    int32_t fill_w = round_div(inner_w * from_min, span);
    lv_obj_set_width(d->fill, fill_w);

    /* The thumb's center: inset + track width x fraction, as calc(thumb / 2 + (100% - thumb) * p) on the web;
       its left edge half the thumb's width before that. In halves, to round once. */
    int32_t thumb_w = nn_square_width(t, t->slider_thumb_size);
    int64_t center_x2 = 2 * (int64_t)track_inset(t) * span + 2 * track_w * from_min;
    int32_t thumb_x = round_div(center_x2 - thumb_w * span, 2 * span);
    lv_obj_set_x(d->thumb, thumb_x);

    lv_obj_set_hidden(d->range, !d->normal);
    if(d->normal) {
        int32_t x1 = round_div(inner_w * ((int64_t)clamp(d, d->normal_low) - d->min), span);
        int32_t x2 = round_div(inner_w * ((int64_t)clamp(d, d->normal_high) - d->min), span);
        /* Under the track's padding box, space.2xs below it; the track is centered in the root. */
        int32_t track_y = (t->slider_hit_area - t->slider_track_height) / 2;
        int32_t band_x = track_inset(t) + t->stroke_border + x1;
        int32_t band_y = track_y + t->slider_track_height - t->stroke_border + t->space_2xs;
        int32_t band_w = LV_MAX(x2 - x1, 0);
        lv_obj_set_pos(d->range, band_x, band_y);
        lv_obj_set_width(d->range, band_w);
    }
}

/** Hit area: slider.hit-area tall; a platform minimum above that becomes a click margin. */
static void apply_hit_area(lv_obj_t * root)
{
    const nn_tokens_t * t = nn_ui_tokens();
    int32_t missing = t->hit_area_min - t->slider_hit_area;
    int32_t margin = missing > 0 ? (missing + 1) / 2 : 0; /* each side gets half, rounded up */
    lv_obj_set_ext_click_area(root, margin);
}

/* ---------------------------------------------------------------- input */

/** A value changed by the user: place it and say so (the web's onInput). */
static void change(lv_obj_t * root, slider_data_t * d, int32_t value)
{
    if(value == d->value) return;
    d->value = value;
    place(root, d);
    lv_obj_send_event(root, LV_EVENT_VALUE_CHANGED, NULL);
}

/** The finger's x along the track's border box picks the value, as the web's fromPointer(). */
static void drag(lv_obj_t * root, slider_data_t * d)
{
    lv_indev_t * indev = lv_indev_active();
    if(indev == NULL || lv_indev_get_type(indev) != LV_INDEV_TYPE_POINTER) return;
    if(lv_obj_has_state(root, LV_STATE_DISABLED)) return;
    lv_point_t point;
    lv_indev_get_point(indev, &point);
    lv_area_t track;
    lv_obj_get_coords(d->track, &track);
    int32_t width = lv_area_get_width(&track);
    if(width <= 0) return;
    d->dragging = true;
    /* min + (x - left) / width * (max - min), kept as a fraction over width until snapped */
    change(root, d, snap(d, (int64_t)d->min * width + (int64_t)(point.x - track.x1) * ((int64_t)d->max - d->min), width));
}

static void key(lv_obj_t * root, slider_data_t * d, uint32_t key_code)
{
    if(lv_obj_has_state(root, LV_STATE_DISABLED)) return; /* keypads skip it; a key sent from code too */
    int64_t target;
    switch(key_code) {
        case LV_KEY_RIGHT:
        case LV_KEY_UP:
            target = (int64_t)d->value + d->step;
            break;
        case LV_KEY_LEFT:
        case LV_KEY_DOWN:
            target = (int64_t)d->value - d->step;
            break;
        case LV_KEY_HOME:
            target = d->min;
            break;
        case LV_KEY_END:
            target = d->max;
            break;
        default:
            return;
    }
    change(root, d, snap(d, target, 1));
    lv_obj_send_event(root, LV_EVENT_READY, NULL); /* a key step is a whole adjustment: commit it */
}

/* Registered as a pre-process callback: it runs before LVGL's class handler and the application's callbacks. */
static void slider_event_cb(lv_event_t * e)
{
    lv_obj_t * root = lv_event_get_current_target_obj(e);
    slider_data_t * d = lv_event_get_user_data(e);

    switch(lv_event_get_code(e)) {
        case LV_EVENT_DELETE:
            /* LVGL drops every event callback right after LV_EVENT_DELETE, so nothing reads d after this. */
            lv_free(d);
            return;
        case LV_EVENT_SIZE_CHANGED:
            place(root, d);
            return;
        case LV_EVENT_STYLE_CHANGED:
            apply_hit_area(root);
            place(root, d);
            return;
        case LV_EVENT_REFR_EXT_DRAW_SIZE:
            /* Halo and focus ring are drawn by the thumb, past the root at both ends. */
            lv_event_set_ext_draw_size(e, decoration_reach(nn_ui_tokens()));
            return;
        case LV_EVENT_PRESSED:
        case LV_EVENT_PRESSING:
            drag(root, d);
            return;
        case LV_EVENT_RELEASED:
        case LV_EVENT_PRESS_LOST:
            if(d->dragging) {
                d->dragging = false;
                lv_obj_send_event(root, LV_EVENT_READY, NULL); /* the web's onChange: send one command now */
            }
            return;
        case LV_EVENT_KEY:
            key(root, d, lv_event_get_key(e));
            return;
        default:
            return;
    }
}

/* ---------------------------------------------------------------- public API */

/** A plain child with no look, no input and no scrolling: the slider's parts. */
static lv_obj_t * part_create(lv_obj_t * parent)
{
    lv_obj_t * part = lv_obj_create(parent);
    lv_obj_remove_style_all(part);
    lv_obj_set_clickable(part, false);
    lv_obj_set_scrollable(part, false);
    lv_obj_set_state_trickle(part, true);
    return part;
}

lv_obj_t * nn_slider_create(lv_obj_t * parent)
{
    nn_ui_register_styles(build_styles);

    slider_data_t * d = lv_malloc_zeroed(sizeof(*d));
    LV_ASSERT_MALLOC(d);
    if(d == NULL) return NULL;
    d->max = DEFAULT_MAX;
    d->step = 1;

    lv_obj_t * root = lv_button_create(parent); /* a button: in the focus group, and a control for nn_audit */
    lv_obj_remove_style_all(root);              /* NamNam styles only: drop whatever the LVGL theme added */
    lv_obj_set_scrollable(root, false);
    lv_obj_set_scroll_chain(root, false);       /* a drag moves the value, never the parent */
    lv_obj_set_press_lock(root, true);          /* the drag goes on when the finger leaves the slider */
    lv_obj_set_overflow_visible(root, true);    /* halo and ring reach past both ends */
    lv_obj_set_state_trickle(root, true);
    lv_obj_add_style(root, &styles.root, LV_PART_MAIN);

    d->track = part_create(root);
    lv_obj_add_style(d->track, &styles.track, LV_PART_MAIN);
    lv_obj_add_style(d->track, &styles.faded, LV_STATE_DISABLED);

    d->fill = part_create(d->track);
    lv_obj_add_style(d->fill, &styles.fill, LV_PART_MAIN);

    d->range = part_create(root);
    lv_obj_add_style(d->range, &styles.range, LV_PART_MAIN);
    lv_obj_add_style(d->range, &styles.faded, LV_STATE_DISABLED);

    d->thumb = part_create(root);
    lv_obj_add_style(d->thumb, &styles.thumb, LV_PART_MAIN);
    lv_obj_add_style(d->thumb, &styles.thumb_focus, LV_STATE_FOCUS_KEY);
    lv_obj_add_style(d->thumb, &styles.thumb_pressed, LV_STATE_PRESSED);
    lv_obj_add_style(d->thumb, &styles.faded, LV_STATE_DISABLED);

    lv_obj_add_event_cb(root, slider_event_cb, LV_EVENT_ALL | LV_EVENT_PREPROCESS, d);
    apply_hit_area(root);
    lv_obj_refresh_ext_draw_size(root);
    place(root, d);
    return root;
}

void nn_slider_set_range(lv_obj_t * slider, int32_t min, int32_t max)
{
    slider_data_t * d = checked_data(slider);
    if(d == NULL) return;
    if(min >= max) {
        LV_LOG_WARN("nn_slider_set_range: min must be below max");
        return;
    }
    d->min = min;
    d->max = max;
    d->value = clamp(d, d->value);
    place(slider, d);
}

void nn_slider_set_step(lv_obj_t * slider, int32_t step)
{
    slider_data_t * d = checked_data(slider);
    if(d == NULL || step < 1) return;
    d->step = step;
}

void nn_slider_set_value(lv_obj_t * slider, int32_t value)
{
    slider_data_t * d = checked_data(slider);
    if(d == NULL) return;
    d->value = snap(d, value, 1);
    place(slider, d);
}

int32_t nn_slider_get_value(lv_obj_t * slider)
{
    slider_data_t * d = checked_data(slider);
    return d != NULL ? d->value : 0;
}

void nn_slider_set_track_border_color(lv_obj_t * slider, lv_color_t color)
{
    slider_data_t * d = checked_data(slider);
    if(d == NULL) return;
    lv_obj_set_style_border_color(d->track, color, LV_PART_MAIN);
}

void nn_slider_set_normal_range(lv_obj_t * slider, int32_t low, int32_t high)
{
    slider_data_t * d = checked_data(slider);
    if(d == NULL) return;
    d->normal = true;
    d->normal_low = LV_MIN(low, high);
    d->normal_high = LV_MAX(low, high);
    place(slider, d);
}

void nn_slider_clear_normal_range(lv_obj_t * slider)
{
    slider_data_t * d = checked_data(slider);
    if(d == NULL) return;
    d->normal = false;
    place(slider, d);
}

bool nn_slider_is(lv_obj_t * obj)
{
    return data_of(obj) != NULL;
}
