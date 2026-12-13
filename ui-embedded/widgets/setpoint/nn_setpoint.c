/**
 * Setpoint widget for LVGL 9. See nn_setpoint.h and design/specimen/components/setpoint.spec.json.
 *
 * How the web widget (design/specimen/components/slider.css, Setpoint part) maps to LVGL:
 *   .nn-setpoint               lv_obj, flex column with setpoint.gap between rows, 100% wide
 *   __label                    lv_label, setpoint.label-size on a setpoint.label-line line
 *   __row                      lv_obj, flex row: - button, value, + button (nn_button secondary lg, icon only)
 *   __value                    lv_obj growing between the buttons: the number and the unit, centered
 *   __unit                     lv_label on the number's baseline; it does not grow the value's line
 *   __meta                     lv_obj, flex row at least setpoint.meta-line tall: spinner (pending) and text
 *   [aria-busy]                nn_setpoint_set_pending(): LV_STATE_USER_1 on the number (pending color), spinner
 *   [data-error]               nn_setpoint_set_error(): LV_STATE_USER_2 on the text and spinner (critical color)
 *   [aria-disabled]            LV_STATE_DISABLED on the root: both buttons disabled, number in the secondary color
 *
 * CSS line-height becomes padding around each label (nn_line_box), so heights match the web whatever the font.
 * Only public LVGL API. Styles are shared by every setpoint and rebuilt in place by nn_ui_set_tokens().
 */
#include "nn_setpoint.h"

#include "nn_button.h"

#define DEFAULT_MAX 100
#define COMMIT_DELAY_MS 600 /* one command once the user stops tapping: the same delay as NN.setpoint() */
#define MAX_DECIMALS 9      /* 10^9 still fits the 32-bit scale in nn_format_number() */
#define NUMBER_MAX 16       /* "-2147483648" and a decimal mark */

#define STATE_PENDING LV_STATE_USER_1
#define STATE_ERROR LV_STATE_USER_2

/* ---------------------------------------------------------------- shared styles */

typedef struct {
    lv_style_t root;
    lv_style_t label;
    lv_style_t row;
    lv_style_t value;
    lv_style_t number;
    lv_style_t number_pending;  /* STATE_PENDING */
    lv_style_t number_disabled; /* LV_STATE_DISABLED */
    lv_style_t unit;
    lv_style_t meta;
    lv_style_t meta_text;
    lv_style_t meta_error;      /* STATE_ERROR */
    lv_style_t spinner_box;
    lv_style_t spinner_arc;
    lv_style_t spinner_error;   /* STATE_ERROR */
} setpoint_styles_t;

static setpoint_styles_t styles;
static bool styles_ready;

static void style_begin(lv_style_t * style)
{
    if(styles_ready) lv_style_reset(style);
    else lv_style_init(style);
}

/** A text style on a CSS line: font, color and the half-leading as padding. */
static void text_line(lv_style_t * st, const lv_font_t * font, int32_t line_height, uint32_t color)
{
    int32_t top;
    int32_t bottom;
    nn_line_box(font, line_height, &top, &bottom);
    lv_style_set_text_font(st, font);
    lv_style_set_text_color(st, nn_color(color));
    lv_style_set_pad_top(st, top);
    lv_style_set_pad_bottom(st, bottom);
}

static void build_styles(const nn_tokens_t * t)
{
    const lv_font_t * label_font = nn_ui_font(NN_FONT_TEXT, t->setpoint_label_size, t->font_weight_regular);
    const lv_font_t * number_font = nn_ui_font(NN_FONT_TEXT, t->setpoint_value_size, t->font_weight_semibold);
    const lv_font_t * unit_font = nn_ui_font(NN_FONT_TEXT, t->setpoint_unit_size, t->font_weight_regular);
    const lv_font_t * meta_font = nn_ui_font(NN_FONT_TEXT, t->setpoint_meta_size, t->font_weight_regular);

    lv_style_t * st = &styles.root;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_COLUMN);
    lv_style_set_pad_row(st, t->setpoint_gap);

    st = &styles.label;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    text_line(st, label_font, t->setpoint_label_line, t->text_secondary);

    st = &styles.row;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(st, LV_FLEX_ALIGN_SPACE_BETWEEN);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_pad_column(st, t->setpoint_gap);

    st = &styles.value;
    style_begin(st);
    lv_style_set_flex_grow(st, 1);
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_START);
    lv_style_set_flex_track_place(st, LV_FLEX_ALIGN_START);
    lv_style_set_pad_column(st, t->space_2xs);

    st = &styles.number;
    style_begin(st);
    text_line(st, number_font, t->setpoint_value_line, t->text_primary);

    st = &styles.number_pending;
    style_begin(st);
    lv_style_set_text_color(st, nn_color(t->setpoint_pending_fg));

    st = &styles.number_disabled;
    style_begin(st);
    lv_style_set_text_color(st, nn_color(t->text_secondary));

    /* The unit sits on the number's baseline (base_line counts up from the bottom of a font's line). */
    int32_t number_top;
    nn_line_box(number_font, t->setpoint_value_line, &number_top, NULL);
    int32_t baseline = number_top + lv_font_get_line_height(number_font) - number_font->base_line;
    int32_t unit_ascent = lv_font_get_line_height(unit_font) - unit_font->base_line;
    int32_t unit_top = LV_MAX(baseline - unit_ascent, 0);
    st = &styles.unit;
    style_begin(st);
    lv_style_set_text_font(st, unit_font);
    lv_style_set_text_color(st, nn_color(t->text_secondary));
    lv_style_set_pad_top(st, unit_top);

    st = &styles.meta;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_min_height(st, t->setpoint_meta_line);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_pad_column(st, t->space_xs);

    st = &styles.meta_text;
    style_begin(st);
    lv_style_set_flex_grow(st, 1);
    text_line(st, meta_font, t->setpoint_meta_line, t->text_secondary);

    st = &styles.meta_error;
    style_begin(st);
    lv_style_set_text_color(st, nn_color(t->setpoint_error_fg));

    /* The web's ::before ring: setpoint.meta-size, stroke.focus wide, in the context line's color. */
    st = &styles.spinner_box;
    style_begin(st);
    lv_style_set_width(st, nn_square_width(t, t->setpoint_meta_size));
    lv_style_set_height(st, t->setpoint_meta_size);
    lv_style_set_arc_opa(st, LV_OPA_TRANSP);

    st = &styles.spinner_arc;
    style_begin(st);
    lv_style_set_arc_width(st, t->stroke_focus);
    lv_style_set_arc_color(st, nn_color(t->text_secondary));
    lv_style_set_arc_opa(st, LV_OPA_COVER);
    lv_style_set_arc_rounded(st, false);

    st = &styles.spinner_error;
    style_begin(st);
    lv_style_set_arc_color(st, nn_color(t->setpoint_error_fg));

    styles_ready = true;
}

/* ---------------------------------------------------------------- per-setpoint data */

typedef struct {
    lv_obj_t * label;
    lv_obj_t * dec;
    lv_obj_t * inc;
    lv_obj_t * number;
    lv_obj_t * unit;
    lv_obj_t * spinner;
    lv_obj_t * text;
    lv_timer_t * commit; /* runs COMMIT_DELAY_MS after the last tap */
    char * context;
    char * pending;      /* the message while pending; NULL when not pending */
    char * error;        /* NULL when there is no error */
    int32_t min;
    int32_t max;
    int32_t step;
    int32_t value;
    uint8_t decimals;
} setpoint_data_t;

static void setpoint_event_cb(lv_event_t * e);

/* The data rides on the setpoint's own event callback, so obj->user_data stays free for the application. */
static setpoint_data_t * data_of(lv_obj_t * obj)
{
    if(obj == NULL) return NULL;
    uint32_t count = lv_obj_get_event_count(obj);
    for(uint32_t i = 0; i < count; i++) {
        lv_event_dsc_t * dsc = lv_obj_get_event_dsc(obj, i);
        if(lv_event_dsc_get_cb(dsc) == setpoint_event_cb) return lv_event_dsc_get_user_data(dsc);
    }
    return NULL;
}

static setpoint_data_t * checked_data(lv_obj_t * obj)
{
    setpoint_data_t * d = data_of(obj);
    if(d == NULL) LV_LOG_WARN("not a NamNam setpoint (create it with nn_setpoint_create)");
    return d;
}

/** Replaces a copied string; NULL frees it. */
static void set_copy(char ** slot, const char * text)
{
    if(*slot != NULL) lv_free(*slot);
    *slot = text != NULL ? lv_strdup(text) : NULL;
}

static int32_t clamp(const setpoint_data_t * d, int64_t v)
{
    return (int32_t)(v < d->min ? d->min : v > d->max ? d->max : v);
}

/** Math.round(v / step) * step, clamped: the web's nudge(). */
static int32_t snap(const setpoint_data_t * d, int64_t v)
{
    int64_t twice = 2 * v + d->step;
    int64_t den = 2 * (int64_t)d->step;
    int64_t q = twice / den;
    if(twice % den != 0 && twice < 0) q--; /* floor */
    return clamp(d, q * d->step);
}

/* ---------------------------------------------------------------- render */

static void render_meta(setpoint_data_t * d)
{
    const char * text = d->error != NULL ? d->error : d->pending != NULL ? d->pending : d->context;
    lv_label_set_text(d->text, text != NULL ? text : "");
    lv_obj_set_state(d->text, STATE_ERROR, d->error != NULL);
    lv_obj_set_state(d->spinner, STATE_ERROR, d->error != NULL);
    lv_obj_set_state(d->number, STATE_PENDING, d->pending != NULL);
    nn_spinner_set_spinning(d->spinner, d->pending != NULL);
}

static void render(lv_obj_t * root, setpoint_data_t * d)
{
    char number[NUMBER_MAX];
    nn_format_number(number, sizeof(number), d->value, d->decimals);
    lv_label_set_text(d->number, number);

    bool disabled = lv_obj_has_state(root, LV_STATE_DISABLED);
    lv_obj_set_state(d->number, LV_STATE_DISABLED, disabled);
    lv_obj_set_state(d->dec, LV_STATE_DISABLED, disabled || d->value <= d->min);
    lv_obj_set_state(d->inc, LV_STATE_DISABLED, disabled || d->value >= d->max);
    render_meta(d);
}

/* ---------------------------------------------------------------- input */

static void commit_cb(lv_timer_t * timer)
{
    lv_obj_t * root = lv_timer_get_user_data(timer);
    setpoint_data_t * d = data_of(root);
    lv_timer_delete(timer);
    if(d == NULL) return;
    d->commit = NULL;
    lv_obj_send_event(root, LV_EVENT_READY, NULL); /* the web's onCommit: send one command now */
}

/** A tap on - or +: the desired value changes at once; the command waits for the taps to stop. */
static void nudge(lv_obj_t * root, setpoint_data_t * d, int32_t delta)
{
    if(lv_obj_has_state(root, LV_STATE_DISABLED)) return;
    int32_t value = snap(d, (int64_t)d->value + delta);
    bool changed = value != d->value;
    d->value = value;
    set_copy(&d->error, NULL);
    render(root, d);
    if(d->commit != NULL) lv_timer_reset(d->commit);
    else d->commit = lv_timer_create(commit_cb, COMMIT_DELAY_MS, root);
    if(changed) lv_obj_send_event(root, LV_EVENT_VALUE_CHANGED, NULL);
}

static void step_cb(lv_event_t * e)
{
    lv_obj_t * root = lv_event_get_user_data(e);
    setpoint_data_t * d = data_of(root);
    if(d == NULL) return;
    nudge(root, d, lv_event_get_current_target_obj(e) == d->dec ? -d->step : d->step);
}

static void setpoint_event_cb(lv_event_t * e)
{
    lv_obj_t * root = lv_event_get_current_target_obj(e);
    setpoint_data_t * d = lv_event_get_user_data(e);

    switch(lv_event_get_code(e)) {
        case LV_EVENT_DELETE:
            /* LVGL drops every event callback right after LV_EVENT_DELETE, so nothing reads d after this. */
            if(d->commit != NULL) lv_timer_delete(d->commit);
            set_copy(&d->context, NULL);
            set_copy(&d->pending, NULL);
            set_copy(&d->error, NULL);
            lv_free(d);
            return;
        case LV_EVENT_STATE_CHANGED:
            render(root, d); /* disabled: buttons and number follow */
            return;
        default:
            return;
    }
}

/* ---------------------------------------------------------------- public API */

/** A plain container with no look, no input and no scrolling. */
static lv_obj_t * box_create(lv_obj_t * parent, lv_style_t * style)
{
    lv_obj_t * box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_clickable(box, false);
    lv_obj_set_scrollable(box, false);
    lv_obj_add_style(box, style, LV_PART_MAIN);
    return box;
}

static lv_obj_t * label_create(lv_obj_t * parent, lv_style_t * style)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    lv_obj_add_style(label, style, LV_PART_MAIN);
    lv_label_set_text(label, "");
    return label;
}

static lv_obj_t * step_create(lv_obj_t * row, lv_obj_t * root, const char * glyph)
{
    lv_obj_t * button = nn_button_create(row);
    nn_button_set_variant(button, NN_BUTTON_VARIANT_SECONDARY);
    nn_button_set_size(button, NN_BUTTON_SIZE_LG);
    nn_button_set_icon(button, glyph);
    lv_obj_add_event_cb(button, step_cb, LV_EVENT_CLICKED, root);
    return button;
}

lv_obj_t * nn_setpoint_create(lv_obj_t * parent)
{
    nn_ui_register_styles(build_styles);

    setpoint_data_t * d = lv_malloc_zeroed(sizeof(*d));
    LV_ASSERT_MALLOC(d);
    if(d == NULL) return NULL;
    d->max = DEFAULT_MAX;
    d->step = 1;

    lv_obj_t * root = box_create(parent, &styles.root);
    d->label = label_create(root, &styles.label);

    lv_obj_t * row = box_create(root, &styles.row);
    d->dec = step_create(row, root, LV_SYMBOL_MINUS);
    lv_obj_t * value = box_create(row, &styles.value);
    d->number = label_create(value, &styles.number);
    lv_obj_add_style(d->number, &styles.number_disabled, LV_STATE_DISABLED);
    lv_obj_add_style(d->number, &styles.number_pending, STATE_PENDING);
    d->unit = label_create(value, &styles.unit);
    lv_obj_set_hidden(d->unit, true);
    d->inc = step_create(row, root, LV_SYMBOL_PLUS);

    lv_obj_t * meta = box_create(root, &styles.meta);
    d->spinner = nn_spinner_create(meta);
    lv_obj_add_style(d->spinner, &styles.spinner_box, LV_PART_MAIN);
    lv_obj_add_style(d->spinner, &styles.spinner_arc, LV_PART_INDICATOR);
    lv_obj_add_style(d->spinner, &styles.spinner_error, (lv_style_selector_t)LV_PART_INDICATOR | STATE_ERROR);
    d->text = label_create(meta, &styles.meta_text);
    lv_obj_add_style(d->text, &styles.meta_error, STATE_ERROR);

    lv_obj_add_event_cb(root, setpoint_event_cb, LV_EVENT_ALL, d);
    render(root, d);
    return root;
}

void nn_setpoint_set_label(lv_obj_t * setpoint, const char * text)
{
    setpoint_data_t * d = checked_data(setpoint);
    if(d == NULL) return;
    lv_label_set_text(d->label, text != NULL ? text : "");
}

void nn_setpoint_set_format(lv_obj_t * setpoint, uint8_t decimals, const char * unit)
{
    setpoint_data_t * d = checked_data(setpoint);
    if(d == NULL) return;
    d->decimals = LV_MIN(decimals, MAX_DECIMALS);
    bool has_unit = unit != NULL && unit[0] != '\0';
    lv_label_set_text(d->unit, has_unit ? unit : "");
    lv_obj_set_hidden(d->unit, !has_unit); /* hidden leaves the flex row: no gap before nothing */
    render(setpoint, d);
}

void nn_setpoint_set_range(lv_obj_t * setpoint, int32_t min, int32_t max)
{
    setpoint_data_t * d = checked_data(setpoint);
    if(d == NULL) return;
    if(min >= max) {
        LV_LOG_WARN("nn_setpoint_set_range: min must be below max");
        return;
    }
    d->min = min;
    d->max = max;
    d->value = clamp(d, d->value);
    render(setpoint, d);
}

void nn_setpoint_set_step(lv_obj_t * setpoint, int32_t step)
{
    setpoint_data_t * d = checked_data(setpoint);
    if(d == NULL || step < 1) return;
    d->step = step;
}

void nn_setpoint_set_value(lv_obj_t * setpoint, int32_t value)
{
    setpoint_data_t * d = checked_data(setpoint);
    if(d == NULL) return;
    d->value = clamp(d, value);
    render(setpoint, d);
}

int32_t nn_setpoint_get_value(lv_obj_t * setpoint)
{
    setpoint_data_t * d = checked_data(setpoint);
    return d != NULL ? d->value : 0;
}

void nn_setpoint_set_context(lv_obj_t * setpoint, const char * text)
{
    setpoint_data_t * d = checked_data(setpoint);
    if(d == NULL) return;
    set_copy(&d->context, text);
    render_meta(d);
}

void nn_setpoint_set_pending(lv_obj_t * setpoint, const char * message)
{
    setpoint_data_t * d = checked_data(setpoint);
    if(d == NULL) return;
    set_copy(&d->pending, message);
    render_meta(d);
}

bool nn_setpoint_get_pending(lv_obj_t * setpoint)
{
    setpoint_data_t * d = checked_data(setpoint);
    return d != NULL && d->pending != NULL;
}

void nn_setpoint_set_error(lv_obj_t * setpoint, const char * message)
{
    setpoint_data_t * d = checked_data(setpoint);
    if(d == NULL) return;
    set_copy(&d->error, message);
    render_meta(d);
}

bool nn_setpoint_is(lv_obj_t * obj)
{
    return data_of(obj) != NULL;
}
