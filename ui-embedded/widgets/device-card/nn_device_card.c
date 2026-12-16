/**
 * DeviceCard widget for LVGL 9. See nn_device_card.h and design/specimen/components/device-card.spec.json.
 *
 * How the web widget (design/specimen/components/device-card.css) maps to LVGL:
 *   .nn-device-card                lv_obj (toggle, read-only) or lv_button (interactive): surface, border, radius,
 *                                  padding; a flex column with device-card.gap (the web's grid, rows at the top)
 *   --compact                      styles added on top: padding, icon size, value type, unit baseline
 *   __header                       box, flex row: icon at the start, toggle or chevron at the end, centered;
 *                                  max(icon, control height) tall with or without a control
 *   __icon                         lv_label with a glyph in an icon-size square: icon-off, LV_STATE_CHECKED icon-on
 *                                  (active), LV_STATE_DISABLED meta-fg (offline); the color fades as on the web
 *   __control                      nn_toggle with the web's margins: it takes exactly its track's room and its hit
 *                                  area spills into the padding, so the header shows overflow and redraws that far
 *   __chevron                      lv_label (interactive cards)
 *   __title                        lv_label on its CSS line box, one line ending in dots
 *   __value, __unit                box: the number lv_label, then the unit lv_label on the number's baseline
 *   __status, ::before, ::after    box: dot (pill), text lv_label, spinner after the text while pending
 *   [data-status], [data-error]    shared styles swapped on the dot, the text and the spinner (theme-safe)
 *   [data-status=offline]          LV_STATE_DISABLED on the icon and the number; the toggle is disabled
 *   --interactive::after           pressed: text.primary over the surface at the pressed opacity, pre-blended
 *   :focus-visible outline         LV_STATE_FOCUS_KEY outline, stroke.focus-offset outside the card
 *
 * Inline text wraps on the web; an LVGL label as wide as its text does not. The number and the status text get a
 * max width of the room left beside the unit or the dot and spinner, so they wrap where the web's would.
 *
 * Only public LVGL API. Styles are shared by every card and rebuilt in place by nn_ui_set_tokens().
 */
#include "nn_device_card.h"
#include "nn_toggle.h"

#define EM_DASH_CODEPOINT 0x2014
#define EM_DASH_UTF8 "\xE2\x80\x94"

/* ---------------------------------------------------------------- shared styles */

typedef struct {
    lv_style_t card;
    lv_style_t card_compact;
    lv_style_t card_pressed; /* LV_STATE_PRESSED: state layer, pre-blended */
    lv_style_t card_focus;   /* LV_STATE_FOCUS_KEY: ring */
    lv_style_t header;
    lv_style_t header_compact;
    lv_style_t icon;
    lv_style_t icon_compact;
    lv_style_t icon_on;      /* LV_STATE_CHECKED */
    lv_style_t dim;          /* LV_STATE_DISABLED on icon and number: offline */
    lv_style_t control;      /* the toggle's margins */
    lv_style_t chevron;
    lv_style_t title;
    lv_style_t value;
    lv_style_t number;
    lv_style_t number_compact;
    lv_style_t unit;
    lv_style_t unit_compact;
    lv_style_t status;
    lv_style_t dot;
    lv_style_t dot_tone[NN_DEVICE_CARD_STATUS_COUNT];
    lv_style_t text;
    lv_style_t tone_warning;  /* status text and spinner */
    lv_style_t tone_critical;
    lv_style_t spinner_box;
    lv_style_t spinner_arc;
    lv_style_transition_dsc_t card_transition;
    lv_style_transition_dsc_t icon_transition;
} card_styles_t;

static card_styles_t styles;
static bool styles_ready;

static const lv_style_prop_t card_transition_props[] = { LV_STYLE_BG_COLOR, LV_STYLE_PROP_INV };
static const lv_style_prop_t icon_transition_props[] = { LV_STYLE_TEXT_COLOR, LV_STYLE_PROP_INV };

static void style_begin(lv_style_t * style)
{
    if(styles_ready) lv_style_reset(style);
    else lv_style_init(style);
}

/**
 * Text on CSS line boxes: the font, the half-leading as padding above and below (nn_line_box), and the whole leading
 * between wrapped lines, so every line is `line_height` tall as on the web.
 */
static void text_lines(lv_style_t * st, const lv_font_t * font, int32_t line_height)
{
    int32_t top;
    int32_t bottom;
    nn_line_box(font, line_height, &top, &bottom);
    int32_t leading = top + bottom;
    lv_style_set_text_font(st, font);
    lv_style_set_pad_top(st, top);
    lv_style_set_pad_bottom(st, bottom);
    lv_style_set_text_line_space(st, leading);
}

/** An icon glyph centered in a `size` square, as the web's 1em icon box. */
static void icon_box(lv_style_t * st, const nn_tokens_t * t, int32_t size)
{
    lv_style_set_width(st, size);
    lv_style_set_height(st, size);
    lv_style_set_text_font(st, nn_ui_font(NN_FONT_ICON, size, (uint16_t)t->icon_weight));
    lv_style_set_text_align(st, LV_TEXT_ALIGN_CENTER);
}

/** The unit's top padding that puts it on the number's baseline (base_line counts up from a line's bottom). */
static int32_t unit_top(const lv_font_t * number_font, int32_t number_line, const lv_font_t * unit_font)
{
    int32_t number_top;
    nn_line_box(number_font, number_line, &number_top, NULL);
    int32_t baseline = number_top + lv_font_get_line_height(number_font) - number_font->base_line;
    int32_t unit_ascent = lv_font_get_line_height(unit_font) - unit_font->base_line;
    return LV_MAX(baseline - unit_ascent, 0);
}

static void build_styles(const nn_tokens_t * t)
{
    const lv_font_t * title_font = nn_ui_font(NN_FONT_TEXT, t->device_card_title_size, (uint16_t)t->font_weight_regular);
    const lv_font_t * value_font = nn_ui_font(NN_FONT_TEXT, t->device_card_value_size,
                                              (uint16_t)t->font_weight_semibold);
    const lv_font_t * compact_font = nn_ui_font(NN_FONT_TEXT, t->device_card_compact_value_size,
                                                (uint16_t)t->font_weight_semibold);
    const lv_font_t * unit_font = nn_ui_font(NN_FONT_TEXT, t->device_card_unit_size, (uint16_t)t->font_weight_regular);
    const lv_font_t * meta_font = nn_ui_font(NN_FONT_TEXT, t->device_card_meta_size, (uint16_t)t->font_weight_regular);
    int32_t round_width = nn_square_width(t, t->device_card_dot_size); /* round shapes: height / pixel-aspect */

    lv_style_transition_dsc_init(&styles.card_transition, card_transition_props,
                                 nn_anim_path(&t->motion_easing_standard), t->motion_duration_micro, 0, NULL);
    lv_style_transition_dsc_init(&styles.icon_transition, icon_transition_props,
                                 nn_anim_path(&t->motion_easing_standard), t->motion_duration_micro, 0, NULL);

    lv_style_t * st = &styles.card;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_bg_color(st, nn_color(t->device_card_bg));
    lv_style_set_border_width(st, t->stroke_border);
    lv_style_set_border_opa(st, LV_OPA_COVER);
    lv_style_set_border_color(st, nn_color(t->device_card_border));
    lv_style_set_radius(st, t->device_card_radius);
    lv_style_set_pad_all(st, t->device_card_padding);
    lv_style_set_pad_row(st, t->device_card_gap);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_COLUMN);
    lv_style_set_text_color(st, nn_color(t->text_primary));
    lv_style_set_transition(st, &styles.card_transition);

    st = &styles.card_compact;
    style_begin(st);
    lv_style_set_pad_all(st, t->device_card_compact_padding);

    /* The web's ::after layer: text.primary at the pressed opacity over the surface, inside the opaque border. */
    st = &styles.card_pressed;
    style_begin(st);
    lv_style_set_bg_color(st, nn_color_over(t->text_primary, t->device_card_bg, (lv_opa_t)t->opacity_state_pressed));

    st = &styles.card_focus;
    style_begin(st);
    lv_style_set_outline_width(st, t->stroke_focus);
    lv_style_set_outline_pad(st, t->stroke_focus_offset);
    lv_style_set_outline_color(st, nn_color(t->focus_ring));
    lv_style_set_outline_opa(st, LV_OPA_COVER);

    /*
     * Same header height with or without a control, so titles and values line up across cards. The web's min-height
     * is a fixed height here: nothing in the header is taller (the toggle takes its track's room), and LVGL places
     * the track of a content-sized flex row at the top, which would leave a lone icon or chevron off center.
     */
    st = &styles.header;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_MAX(t->device_card_icon_size, t->device_card_control_height));
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_main_place(st, LV_FLEX_ALIGN_SPACE_BETWEEN);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_pad_column(st, t->device_card_gap);

    st = &styles.header_compact;
    style_begin(st);
    lv_style_set_height(st, LV_MAX(t->device_card_compact_icon_size, t->device_card_control_height));

    st = &styles.icon;
    style_begin(st);
    icon_box(st, t, t->device_card_icon_size);
    lv_style_set_text_color(st, nn_color(t->device_card_icon_off));
    lv_style_set_transition(st, &styles.icon_transition);

    st = &styles.icon_compact;
    style_begin(st);
    icon_box(st, t, t->device_card_compact_icon_size);

    st = &styles.icon_on;
    style_begin(st);
    lv_style_set_text_color(st, nn_color(t->device_card_icon_on));

    st = &styles.dim;
    style_begin(st);
    lv_style_set_text_color(st, nn_color(t->device_card_meta_fg));

    /* The toggle occupies exactly its track; only the hit area's surplus spills into the card padding. */
    int32_t spill_block = (t->device_card_control_height - t->device_card_control_hit_area) / 2;
    int32_t spill_end = (t->device_card_control_width - t->device_card_control_hit_area) / 2;
    st = &styles.control;
    style_begin(st);
    lv_style_set_margin_top(st, spill_block);
    lv_style_set_margin_bottom(st, spill_block);
    lv_style_set_margin_right(st, spill_end);

    st = &styles.chevron;
    style_begin(st);
    icon_box(st, t, t->device_card_chevron_size);
    lv_style_set_text_color(st, nn_color(t->device_card_meta_fg));

    st = &styles.title;
    style_begin(st);
    text_lines(st, title_font, t->device_card_title_line);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, t->device_card_title_line);

    st = &styles.value;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_START);
    lv_style_set_pad_column(st, t->space_2xs);

    st = &styles.number;
    style_begin(st);
    text_lines(st, value_font, t->device_card_value_line);

    st = &styles.number_compact;
    style_begin(st);
    text_lines(st, compact_font, t->device_card_compact_value_line);

    /* line-height: 1 on the web: the unit sits on the number's baseline and never grows the value's line */
    st = &styles.unit;
    style_begin(st);
    lv_style_set_text_font(st, unit_font);
    lv_style_set_text_color(st, nn_color(t->device_card_meta_fg));
    lv_style_set_pad_top(st, unit_top(value_font, t->device_card_value_line, unit_font));

    st = &styles.unit_compact;
    style_begin(st);
    lv_style_set_pad_top(st, unit_top(compact_font, t->device_card_compact_value_line, unit_font));

    st = &styles.status;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_pad_column(st, t->space_xs);

    st = &styles.dot;
    style_begin(st);
    lv_style_set_width(st, round_width);
    lv_style_set_height(st, t->device_card_dot_size);
    lv_style_set_radius(st, LV_RADIUS_CIRCLE);
    lv_style_set_bg_opa(st, LV_OPA_COVER);

    const uint32_t dot_colors[NN_DEVICE_CARD_STATUS_COUNT] = {
        [NN_DEVICE_CARD_STATUS_OK] = t->device_card_status_ok,
        [NN_DEVICE_CARD_STATUS_WARNING] = t->device_card_status_warning,
        [NN_DEVICE_CARD_STATUS_CRITICAL] = t->device_card_status_critical,
        [NN_DEVICE_CARD_STATUS_INFO] = t->device_card_status_info,
        [NN_DEVICE_CARD_STATUS_OFFLINE] = t->device_card_status_offline,
    };
    for(int s = 0; s < NN_DEVICE_CARD_STATUS_COUNT; s++) {
        st = &styles.dot_tone[s];
        style_begin(st);
        lv_style_set_bg_color(st, nn_color(dot_colors[s]));
    }

    st = &styles.text;
    style_begin(st);
    text_lines(st, meta_font, t->device_card_meta_line);
    lv_style_set_text_color(st, nn_color(t->device_card_meta_fg));

    /* Abnormal: the text takes the status color (dot + color + text, never color alone); the spinner follows it. */
    st = &styles.tone_warning;
    style_begin(st);
    lv_style_set_text_color(st, nn_color(t->device_card_status_warning));
    lv_style_set_arc_color(st, nn_color(t->device_card_status_warning));

    st = &styles.tone_critical;
    style_begin(st);
    lv_style_set_text_color(st, nn_color(t->device_card_status_critical));
    lv_style_set_arc_color(st, nn_color(t->device_card_status_critical));

    st = &styles.spinner_box;
    style_begin(st);
    lv_style_set_width(st, round_width);
    lv_style_set_height(st, t->device_card_dot_size);
    lv_style_set_arc_opa(st, LV_OPA_TRANSP);

    st = &styles.spinner_arc;
    style_begin(st);
    lv_style_set_arc_width(st, t->stroke_focus);
    lv_style_set_arc_color(st, nn_color(t->device_card_meta_fg));
    lv_style_set_arc_opa(st, LV_OPA_COVER);
    lv_style_set_arc_rounded(st, false);

    styles_ready = true;
}

/* ---------------------------------------------------------------- per-card data */

typedef struct {
    lv_obj_t * header;
    lv_obj_t * icon;
    lv_obj_t * toggle;  /* NULL unless NN_DEVICE_CARD_BEHAVIOR_TOGGLE */
    lv_obj_t * title;
    lv_obj_t * value;   /* box: number, unit */
    lv_obj_t * number;
    lv_obj_t * unit;
    lv_obj_t * status_row; /* box: dot, text, spinner */
    lv_obj_t * dot;
    lv_obj_t * text;
    lv_obj_t * spinner;
    char * status_text;
    char * pending_text; /* the pending message, if any */
    char * error_text;   /* NULL when there is no error */
    lv_style_t * dot_tone;  /* worn by the dot */
    lv_style_t * text_tone; /* worn by the text and the spinner's arc, or NULL */
    nn_device_card_status_t status;
    bool pending;
    bool no_reading;     /* the number shows the "no reading" dash */
} card_data_t;

static void card_event_cb(lv_event_t * e);

/* The data rides on the card's own event callback, so obj->user_data stays free for the application. */
static card_data_t * data_of(lv_obj_t * obj)
{
    if(obj == NULL) return NULL;
    uint32_t count = lv_obj_get_event_count(obj);
    for(uint32_t i = 0; i < count; i++) {
        lv_event_dsc_t * dsc = lv_obj_get_event_dsc(obj, i);
        if(lv_event_dsc_get_cb(dsc) == card_event_cb) return lv_event_dsc_get_user_data(dsc);
    }
    return NULL;
}

static card_data_t * checked(lv_obj_t * obj)
{
    card_data_t * d = data_of(obj);
    if(d == NULL) LV_LOG_WARN("not a NamNam device card (create it with nn_device_card_create)");
    return d;
}

/** A plain box with no look, no input and no scrolling. */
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

/** Replaces a copied text; NULL or "" leaves none. */
static void set_copy(char ** slot, const char * text)
{
    char * copy = NULL; /* copied before the old one is freed: `text` may be it */
    if(text != NULL && text[0] != '\0') {
        copy = lv_strdup(text);
        LV_ASSERT_MALLOC(copy);
    }
    lv_free(*slot);
    *slot = copy;
}

/** Puts on `next` (NULL for none) in place of the style of the same kind the object wore. */
static void wear(lv_obj_t * obj, lv_style_t * worn, lv_style_t * next, lv_style_selector_t selector)
{
    if(worn == next) return;
    if(worn != NULL) lv_obj_remove_style(obj, worn, selector);
    if(next != NULL) lv_obj_add_style(obj, next, selector);
}

static void use_style(lv_obj_t * obj, lv_style_t * style, bool on)
{
    lv_obj_remove_style(obj, style, LV_PART_MAIN);
    if(on) lv_obj_add_style(obj, style, LV_PART_MAIN);
}

/** A label as wide as its text that wraps at `room` px, as inline text does on the web; set only on change. */
static void wrap_at(lv_obj_t * label, int32_t room)
{
    room = LV_MAX(room, 0);
    if(lv_obj_get_style_max_width(label, LV_PART_MAIN) != room) lv_obj_set_style_max_width(label, room, LV_PART_MAIN);
}

/* ---------------------------------------------------------------- rendering */

/** The status row: error, else pending message, else the reported text; dot and tone from status and error. */
static void render_status(card_data_t * d)
{
    const char * text = d->error_text != NULL ? d->error_text : d->pending ? d->pending_text : d->status_text;
    lv_label_set_text(d->text, text != NULL ? text : "");

    bool critical = d->error_text != NULL || d->status == NN_DEVICE_CARD_STATUS_CRITICAL;
    lv_style_t * dot = &styles.dot_tone[d->error_text != NULL ? NN_DEVICE_CARD_STATUS_CRITICAL : d->status];
    wear(d->dot, d->dot_tone, dot, LV_PART_MAIN);
    d->dot_tone = dot;

    lv_style_t * tone = critical ? &styles.tone_critical
                        : d->status == NN_DEVICE_CARD_STATUS_WARNING ? &styles.tone_warning : NULL;
    wear(d->text, d->text_tone, tone, LV_PART_MAIN);
    wear(d->spinner, d->text_tone, tone, LV_PART_INDICATOR);
    d->text_tone = tone;
}

/** Room for the status text: the row less the dot and, while pending, the spinner after it. */
static void fit_status(card_data_t * d)
{
    const nn_tokens_t * t = nn_ui_tokens();
    int32_t round_width = nn_square_width(t, t->device_card_dot_size);
    int32_t room = lv_obj_get_content_width(d->status_row) - round_width - t->space_xs;
    if(d->pending) room -= t->space_xs + round_width;
    wrap_at(d->text, room);
}

/** Room for the number: the value row less the unit beside it. */
static void fit_value(card_data_t * d)
{
    int32_t room = lv_obj_get_content_width(d->value);
    if(!lv_obj_is_hidden(d->unit)) {
        room -= lv_obj_get_width(d->unit) + lv_obj_get_style_pad_column(d->value, LV_PART_MAIN);
    }
    wrap_at(d->number, room);
}

/** No reading: an em dash, as on the web, where the font has one (the panel font's subset does, PLAYBOOK §13.1). */
static const char * no_reading_text(lv_obj_t * number)
{
    const lv_font_t * font = lv_obj_get_style_text_font(number, LV_PART_MAIN);
    lv_font_glyph_dsc_t glyph;
    bool found = font != NULL && lv_font_get_glyph_dsc(font, &glyph, EM_DASH_CODEPOINT, 0) && !glyph.is_placeholder;
    return found ? EM_DASH_UTF8 : "-";
}

static void set_offline(card_data_t * d, bool offline)
{
    lv_obj_set_state(d->icon, LV_STATE_DISABLED, offline);
    lv_obj_set_state(d->number, LV_STATE_DISABLED, offline);
    if(d->toggle != NULL) lv_obj_set_state(d->toggle, LV_STATE_DISABLED, offline);
}

/* ---------------------------------------------------------------- events */

static void card_event_cb(lv_event_t * e)
{
    /* LVGL drops every event callback right after LV_EVENT_DELETE, so nothing reads d after this. */
    card_data_t * d = lv_event_get_user_data(e);
    lv_free(d->status_text);
    lv_free(d->pending_text);
    lv_free(d->error_text);
    lv_free(d);
}

/** The value row changed size, or the unit did (a new text): the number gets the room left. */
static void value_event_cb(lv_event_t * e)
{
    lv_obj_t * value = lv_event_get_current_target_obj(e);
    card_data_t * d = data_of(lv_obj_get_parent(value)); /* NULL once the card is being deleted */
    if(d != NULL) fit_value(d);
}

static void status_event_cb(lv_event_t * e)
{
    lv_obj_t * status = lv_event_get_current_target_obj(e);
    card_data_t * d = data_of(lv_obj_get_parent(status));
    if(d != NULL) fit_status(d);
}

/** The toggle's hit area spills past the header and its ring may too: show and redraw that far (overflow: visible). */
static void header_event_cb(lv_event_t * e)
{
    const nn_tokens_t * t = nn_ui_tokens();
    int32_t spill_block = (t->device_card_control_hit_area - t->device_card_control_height) / 2;
    int32_t spill_end = (t->device_card_control_hit_area - t->device_card_control_width) / 2;
    int32_t ring = t->stroke_focus + t->stroke_focus_offset;
    lv_event_set_ext_draw_size(e, LV_MAX(LV_MAX(spill_block, spill_end), ring));
}

/** A tap on the toggle: the desired state shows at once, a new command clears the error, then the owner hears. */
static void toggle_event_cb(lv_event_t * e)
{
    lv_obj_t * toggle = lv_event_get_current_target_obj(e);
    lv_obj_t * card = lv_obj_get_parent(lv_obj_get_parent(toggle));
    card_data_t * d = data_of(card);
    if(d == NULL) return;
    lv_obj_set_state(d->icon, LV_STATE_CHECKED, nn_toggle_get_checked(toggle));
    if(d->error_text != NULL) {
        set_copy(&d->error_text, NULL);
        render_status(d);
    }
    lv_obj_send_event(card, LV_EVENT_VALUE_CHANGED, NULL); /* last: the owner may delete the card */
}

/* ---------------------------------------------------------------- API */

lv_obj_t * nn_device_card_create(lv_obj_t * parent, nn_device_card_behavior_t behavior)
{
    nn_ui_register_styles(build_styles);

    card_data_t * d = lv_malloc_zeroed(sizeof(*d));
    LV_ASSERT_MALLOC(d);
    if(d == NULL) return NULL;
    bool interactive = behavior == NN_DEVICE_CARD_BEHAVIOR_INTERACTIVE;

    /* An interactive card is a button: one tap target in the focus group, a control for nn_audit. */
    lv_obj_t * card = interactive ? lv_button_create(parent) : lv_obj_create(parent);
    lv_obj_remove_style_all(card); /* NamNam styles only: drop whatever the LVGL theme added */
    lv_obj_set_scrollable(card, false);
    lv_obj_set_clickable(card, interactive);
    lv_obj_add_style(card, &styles.card, LV_PART_MAIN);
    if(interactive) {
        lv_obj_add_style(card, &styles.card_pressed, LV_STATE_PRESSED);
        lv_obj_add_style(card, &styles.card_focus, LV_STATE_FOCUS_KEY);
    }

    d->header = box_create(card, &styles.header);
    d->icon = label_create(d->header, &styles.icon);
    lv_obj_add_style(d->icon, &styles.icon_on, LV_STATE_CHECKED);
    lv_obj_add_style(d->icon, &styles.dim, LV_STATE_DISABLED);
    if(behavior == NN_DEVICE_CARD_BEHAVIOR_TOGGLE) {
        d->toggle = nn_toggle_create(d->header);
        lv_obj_add_style(d->toggle, &styles.control, LV_PART_MAIN);
        lv_obj_add_event_cb(d->toggle, toggle_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_set_overflow_visible(d->header, true);
        lv_obj_add_event_cb(d->header, header_event_cb, LV_EVENT_REFR_EXT_DRAW_SIZE, NULL);
        lv_obj_refresh_ext_draw_size(d->header);
    }
    else if(interactive) {
        lv_obj_t * chevron = label_create(d->header, &styles.chevron);
        lv_label_set_text(chevron, LV_SYMBOL_RIGHT); /* chevron_right until the icon font exists */
    }

    d->title = label_create(card, &styles.title);
    lv_label_set_long_mode(d->title, LV_LABEL_LONG_MODE_DOTS);

    d->value = box_create(card, &styles.value);
    d->number = label_create(d->value, &styles.number);
    lv_obj_add_style(d->number, &styles.dim, LV_STATE_DISABLED);
    d->unit = label_create(d->value, &styles.unit);
    lv_obj_set_hidden(d->unit, true);

    d->status_row = box_create(card, &styles.status);
    d->dot = box_create(d->status_row, &styles.dot);
    d->text = label_create(d->status_row, &styles.text);
    d->spinner = nn_spinner_create(d->status_row);
    lv_obj_add_style(d->spinner, &styles.spinner_box, LV_PART_MAIN);
    lv_obj_add_style(d->spinner, &styles.spinner_arc, LV_PART_INDICATOR);

    lv_obj_add_event_cb(card, card_event_cb, LV_EVENT_DELETE, d);
    lv_obj_add_event_cb(d->value, value_event_cb, LV_EVENT_SIZE_CHANGED, NULL);
    lv_obj_add_event_cb(d->value, value_event_cb, LV_EVENT_CHILD_CHANGED, NULL);
    lv_obj_add_event_cb(d->status_row, status_event_cb, LV_EVENT_SIZE_CHANGED, NULL);

    d->status = NN_DEVICE_CARD_STATUS_OK;
    d->no_reading = true;
    lv_label_set_text(d->number, no_reading_text(d->number));
    render_status(d);
    return card;
}

void nn_device_card_set_density(lv_obj_t * card, nn_device_card_density_t density)
{
    card_data_t * d = checked(card);
    if(d == NULL) return;
    bool compact = density == NN_DEVICE_CARD_DENSITY_COMPACT;
    use_style(card, &styles.card_compact, compact);
    use_style(d->header, &styles.header_compact, compact);
    use_style(d->icon, &styles.icon_compact, compact);
    use_style(d->number, &styles.number_compact, compact);
    use_style(d->unit, &styles.unit_compact, compact);
    if(d->no_reading) lv_label_set_text(d->number, no_reading_text(d->number));
}

void nn_device_card_set_icon(lv_obj_t * card, const char * glyph)
{
    card_data_t * d = checked(card);
    if(d == NULL) return;
    bool none = glyph == NULL || glyph[0] == '\0';
    lv_label_set_text(d->icon, none ? "" : glyph);
    lv_obj_set_hidden(d->icon, none);
}

void nn_device_card_set_title(lv_obj_t * card, const char * text)
{
    card_data_t * d = checked(card);
    if(d != NULL) lv_label_set_text(d->title, text != NULL ? text : "");
}

void nn_device_card_set_value(lv_obj_t * card, const char * value, const char * unit)
{
    card_data_t * d = checked(card);
    if(d == NULL) return;
    d->no_reading = value == NULL || value[0] == '\0';
    lv_label_set_text(d->number, d->no_reading ? no_reading_text(d->number) : value);
    bool has_unit = unit != NULL && unit[0] != '\0';
    lv_label_set_text(d->unit, has_unit ? unit : "");
    lv_obj_set_hidden(d->unit, !has_unit); /* hidden leaves the flex row: no gap before nothing */
    fit_value(d);
}

void nn_device_card_set_status(lv_obj_t * card, nn_device_card_status_t status, const char * text)
{
    card_data_t * d = checked(card);
    if(d == NULL) return;
    if((int)status < 0 || status >= NN_DEVICE_CARD_STATUS_COUNT) status = NN_DEVICE_CARD_STATUS_OK;
    d->status = status;
    if(text == NULL || text[0] == '\0') LV_LOG_WARN("a status without text is shown by color alone");
    set_copy(&d->status_text, text);
    set_offline(d, status == NN_DEVICE_CARD_STATUS_OFFLINE);
    render_status(d);
}

void nn_device_card_set_active(lv_obj_t * card, bool active)
{
    card_data_t * d = checked(card);
    if(d == NULL) return;
    lv_obj_set_state(d->icon, LV_STATE_CHECKED, active);
    if(d->toggle != NULL) nn_toggle_set_checked(d->toggle, active);
}

void nn_device_card_set_pending(lv_obj_t * card, const char * message)
{
    card_data_t * d = checked(card);
    if(d == NULL) return;
    bool pending = message != NULL;
    d->pending = pending;
    set_copy(&d->pending_text, message);
    if(pending) set_copy(&d->error_text, NULL); /* a new command */
    if(d->toggle != NULL) nn_toggle_set_pending(d->toggle, pending);
    nn_spinner_set_spinning(d->spinner, pending);
    render_status(d);
    fit_status(d);
}

void nn_device_card_set_error(lv_obj_t * card, const char * message)
{
    card_data_t * d = checked(card);
    if(d == NULL) return;
    set_copy(&d->error_text, message);
    render_status(d);
}

bool nn_device_card_get_active(lv_obj_t * card)
{
    card_data_t * d = checked(card);
    return d != NULL && lv_obj_has_state(d->icon, LV_STATE_CHECKED);
}

bool nn_device_card_get_pending(lv_obj_t * card)
{
    card_data_t * d = checked(card);
    return d != NULL && d->pending;
}

nn_device_card_status_t nn_device_card_get_status(lv_obj_t * card)
{
    card_data_t * d = checked(card);
    return d != NULL ? d->status : NN_DEVICE_CARD_STATUS_OK;
}

bool nn_device_card_is(lv_obj_t * obj)
{
    return data_of(obj) != NULL;
}
