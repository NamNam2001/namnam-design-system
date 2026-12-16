/**
 * List and ListItem widgets for LVGL 9. See nn_list.h, design/specimen/components/list.spec.json and
 * list-item.spec.json.
 *
 * How the web widgets (design/specimen/components/list-item.css) map to LVGL:
 *   .nn-list                       lv_obj: surface, border, radius; clip_corner clips the rows like overflow: hidden
 *   __header                       lv_label, first child: caption size, semibold, caps tracking, text in capitals
 *   __items, __row wrappers        none: rows are the list's own children (the wrappers add no box on the web)
 *   .nn-list-item                  lv_obj (static) or lv_button (interactive): flex row, min height, paddings
 *   * + .nn-list-item border-top   the divider: a top border on every row after the first, kept by the list
 *   __leading                      lv_label with an icon glyph, icon-size square
 *   __content, __title, __subtitle box with two lv_labels, each on its CSS line box, one line ending in dots; the
 *                                  box spans the row's content height and centers them (see build_styles)
 *   __trailing                     box: value lv_label, chevron lv_label, then the owner's control; it shows overflow,
 *                                  so a focused control's ring past it is drawn and redrawn
 *   --interactive::after           the row's background: text.primary at the pressed opacity, fading in
 *   :focus-visible outline         LV_STATE_FOCUS_KEY outline, inset by its width (outline-offset: -width)
 *   [aria-disabled] > * opacity    opa_layered on leading, content and trailing (the divider does not fade)
 *
 * Only public LVGL API. Styles are shared by every list and row and rebuilt in place by nn_ui_set_tokens().
 */
#include "nn_list.h"

/* ---------------------------------------------------------------- shared styles */

typedef struct {
    lv_style_t list;
    lv_style_t header;
    lv_style_t row;
    lv_style_t row_pressed; /* LV_STATE_PRESSED: state layer */
    lv_style_t row_focus;   /* LV_STATE_FOCUS_KEY: inset ring */
    lv_style_t leading;
    lv_style_t content;
    lv_style_t title;
    lv_style_t subtitle;
    lv_style_t trailing;
    lv_style_t value;
    lv_style_t chevron;
    lv_style_t faded;       /* LV_STATE_DISABLED: leading, content, trailing */
    lv_style_transition_dsc_t transition;
} list_styles_t;

static list_styles_t styles;
static bool styles_ready;

static const lv_style_prop_t transition_props[] = { LV_STYLE_BG_OPA, LV_STYLE_PROP_INV };

static void style_begin(lv_style_t * style)
{
    if(styles_ready) lv_style_reset(style);
    else lv_style_init(style);
}

/** Text on a CSS line box: the font, and the half-leading as padding above and below (nn_line_box). */
static void text_line(lv_style_t * st, const lv_font_t * font, int32_t line_height, int32_t pad_top_extra,
                      int32_t pad_bottom_extra)
{
    int32_t top;
    int32_t bottom;
    nn_line_box(font, line_height, &top, &bottom);
    int32_t pad_top = pad_top_extra + top;
    int32_t pad_bottom = pad_bottom_extra + bottom;
    lv_style_set_text_font(st, font);
    lv_style_set_pad_top(st, pad_top);
    lv_style_set_pad_bottom(st, pad_bottom);
}

/** One line that ends in dots: as tall as its line box (the label's long mode is DOTS). */
static void single_line(lv_style_t * st, const lv_font_t * font, int32_t line_height)
{
    text_line(st, font, line_height, 0, 0);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, line_height);
}

/** An icon glyph centered in an icon-size square, as the web's 1em icon box. */
static void icon_box(lv_style_t * st, const nn_tokens_t * t)
{
    lv_style_set_width(st, t->list_item_icon_size);
    lv_style_set_height(st, t->list_item_icon_size);
    lv_style_set_text_font(st, nn_ui_font(NN_FONT_ICON, t->list_item_icon_size, (uint16_t)t->icon_weight));
    lv_style_set_text_align(st, LV_TEXT_ALIGN_CENTER);
}

static void build_styles(const nn_tokens_t * t)
{
    const lv_font_t * header_font = nn_ui_font(NN_FONT_TEXT, t->list_header_size, (uint16_t)t->font_weight_semibold);
    const lv_font_t * title_font = nn_ui_font(NN_FONT_TEXT, t->list_item_title_size, (uint16_t)t->font_weight_regular);
    const lv_font_t * subtitle_font = nn_ui_font(NN_FONT_TEXT, t->list_item_subtitle_size,
                                                 (uint16_t)t->font_weight_regular);

    lv_style_transition_dsc_init(&styles.transition, transition_props, nn_anim_path(&t->motion_easing_standard),
                                 t->motion_duration_micro, 0, NULL);

    lv_style_t * st = &styles.list;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_bg_opa(st, LV_OPA_COVER);
    lv_style_set_bg_color(st, nn_color(t->list_bg));
    lv_style_set_border_width(st, t->stroke_border);
    lv_style_set_border_opa(st, LV_OPA_COVER);
    lv_style_set_border_color(st, nn_color(t->list_border));
    lv_style_set_radius(st, t->list_radius);
    lv_style_set_clip_corner(st, true);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_COLUMN);

    /* letter-spacing: font.tracking-caps em, in whole pixels */
    int32_t tracking = (int32_t)(t->font_tracking_caps * (float)t->list_header_size + 0.5f);
    st = &styles.header;
    style_begin(st);
    text_line(st, header_font, t->list_header_line, t->space_sm, t->space_2xs);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_pad_left(st, t->list_header_padding_x);
    lv_style_set_pad_right(st, t->list_header_padding_x);
    lv_style_set_text_color(st, nn_color(t->list_header_fg));
    lv_style_set_text_letter_space(st, tracking);

    /* The divider's width and color; the list turns its top side on for every row after the first. */
    st = &styles.row;
    style_begin(st);
    lv_style_set_width(st, lv_pct(100));
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_min_height(st, t->list_item_min_height);
    lv_style_set_pad_top(st, t->list_item_padding_y);
    lv_style_set_pad_bottom(st, t->list_item_padding_y);
    lv_style_set_pad_left(st, t->list_item_padding_x);
    lv_style_set_pad_right(st, t->list_item_padding_x);
    lv_style_set_pad_column(st, t->list_item_gap);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_border_width(st, t->stroke_border);
    lv_style_set_border_opa(st, LV_OPA_COVER);
    lv_style_set_border_color(st, nn_color(t->list_item_divider));
    lv_style_set_border_side(st, LV_BORDER_SIDE_NONE);
    lv_style_set_bg_color(st, nn_color(t->text_primary)); /* the state layer's color; transparent at rest */
    lv_style_set_bg_opa(st, LV_OPA_TRANSP);
    lv_style_set_text_color(st, nn_color(t->text_primary));
    lv_style_set_transition(st, &styles.transition);

    st = &styles.row_pressed;
    style_begin(st);
    lv_style_set_bg_opa(st, t->opacity_state_pressed);

    int32_t ring_inset = -t->stroke_focus;
    st = &styles.row_focus;
    style_begin(st);
    lv_style_set_outline_width(st, t->stroke_focus);
    lv_style_set_outline_pad(st, ring_inset);
    lv_style_set_outline_color(st, nn_color(t->focus_ring));
    lv_style_set_outline_opa(st, LV_OPA_COVER);

    st = &styles.leading;
    style_begin(st);
    icon_box(st, t);
    lv_style_set_text_color(st, nn_color(t->list_item_icon_fg));

    /* The row is as tall as its content but at least min-height, and LVGL places the tracks of a content-sized flex
       row at the top. So the content column takes the row's full content height (LVGL leaves a percentage child
       out of its parent's content size) and centers the texts itself; icon and trailing center on that track. */
    st = &styles.content;
    style_begin(st);
    lv_style_set_flex_grow(st, 1);
    lv_style_set_height(st, lv_pct(100));
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_COLUMN);
    lv_style_set_flex_main_place(st, LV_FLEX_ALIGN_CENTER);

    st = &styles.title;
    style_begin(st);
    single_line(st, title_font, t->list_item_title_line);

    st = &styles.subtitle;
    style_begin(st);
    single_line(st, subtitle_font, t->list_item_subtitle_line);
    lv_style_set_text_color(st, nn_color(t->list_item_subtitle_fg));

    st = &styles.trailing;
    style_begin(st);
    lv_style_set_width(st, LV_SIZE_CONTENT);
    lv_style_set_height(st, LV_SIZE_CONTENT);
    lv_style_set_layout(st, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(st, LV_FLEX_FLOW_ROW);
    lv_style_set_flex_cross_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(st, LV_FLEX_ALIGN_CENTER);
    lv_style_set_pad_column(st, t->space_xs);
    lv_style_set_text_color(st, nn_color(t->list_item_trailing_fg));

    st = &styles.value;
    style_begin(st);
    text_line(st, title_font, t->list_item_title_line, 0, 0);

    st = &styles.chevron;
    style_begin(st);
    icon_box(st, t);

    st = &styles.faded;
    style_begin(st);
    lv_style_set_opa_layered(st, t->list_item_disabled_opacity);

    styles_ready = true;
}

/* ---------------------------------------------------------------- per-object data */

typedef struct {
    lv_obj_t * header; /* NULL when there is none */
} list_data_t;

typedef struct {
    lv_obj_t * leading;
    lv_obj_t * content;
    lv_obj_t * title;
    lv_obj_t * subtitle;
    lv_obj_t * trailing;
    lv_obj_t * value;
    lv_obj_t * chevron;
    bool divider;
} item_data_t;

static void list_event_cb(lv_event_t * e);
static void item_event_cb(lv_event_t * e);

/* The data rides on the object's own event callback, so obj->user_data stays free for the application. */
static void * data_of(lv_obj_t * obj, lv_event_cb_t cb)
{
    if(obj == NULL) return NULL;
    uint32_t count = lv_obj_get_event_count(obj);
    for(uint32_t i = 0; i < count; i++) {
        lv_event_dsc_t * dsc = lv_obj_get_event_dsc(obj, i);
        if(lv_event_dsc_get_cb(dsc) == cb) return lv_event_dsc_get_user_data(dsc);
    }
    return NULL;
}

static list_data_t * checked_list(lv_obj_t * obj)
{
    list_data_t * d = data_of(obj, list_event_cb);
    if(d == NULL) LV_LOG_WARN("not a NamNam list (create it with nn_list_create)");
    return d;
}

static item_data_t * checked_item(lv_obj_t * obj)
{
    item_data_t * d = data_of(obj, item_event_cb);
    if(d == NULL) LV_LOG_WARN("not a NamNam list item (create it with nn_list_item_create)");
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

static lv_obj_t * label_create(lv_obj_t * parent, lv_style_t * style, bool hidden)
{
    lv_obj_t * label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    lv_obj_add_style(label, style, LV_PART_MAIN);
    lv_label_set_text(label, "");
    lv_obj_set_hidden(label, hidden);
    return label;
}

/** Sets a text, hiding the label when there is none (the web leaves the element out). */
static void set_optional(lv_obj_t * label, const char * text)
{
    bool none = text == NULL || text[0] == '\0';
    lv_label_set_text(label, none ? "" : text);
    lv_obj_set_hidden(label, none);
}

/* ---------------------------------------------------------------- list */

/** Every row after the first draws the divider above itself, as the web's `* + .nn-list-item`. */
static void refresh_dividers(lv_obj_t * list)
{
    bool first = true;
    uint32_t count = lv_obj_get_child_count(list);
    for(uint32_t i = 0; i < count; i++) {
        lv_obj_t * child = lv_obj_get_child(list, (int32_t)i);
        item_data_t * d = data_of(child, item_event_cb);
        if(d == NULL) continue; /* the header, or a row still being built (it asks again when done) */
        bool divider = !first;
        first = false;
        if(d->divider == divider) continue;
        d->divider = divider;
        lv_obj_set_style_border_side(child, divider ? LV_BORDER_SIDE_TOP : LV_BORDER_SIDE_NONE, LV_PART_MAIN);
    }
}

static void list_event_cb(lv_event_t * e)
{
    lv_obj_t * list = lv_event_get_current_target_obj(e);
    list_data_t * d = lv_event_get_user_data(e);
    switch(lv_event_get_code(e)) {
        case LV_EVENT_DELETE:
            /* LVGL drops every event callback right after LV_EVENT_DELETE, so nothing reads d after this. */
            lv_free(d);
            return;
        case LV_EVENT_CHILD_CHANGED:
            /* Sent when a child is created, deleted, moved (also to another parent) and when a row's size or position
               changes in a layout pass: one look at each row, and a style write only where the divider changes. */
            refresh_dividers(list);
            return;
        default:
            return;
    }
}

lv_obj_t * nn_list_create(lv_obj_t * parent)
{
    nn_ui_register_styles(build_styles);

    list_data_t * d = lv_malloc_zeroed(sizeof(*d));
    LV_ASSERT_MALLOC(d);
    if(d == NULL) return NULL;

    lv_obj_t * list = box_create(parent, &styles.list);
    lv_obj_add_event_cb(list, list_event_cb, LV_EVENT_ALL, d);
    return list;
}

void nn_list_set_header(lv_obj_t * list, const char * text)
{
    list_data_t * d = checked_list(list);
    if(d == NULL) return;
    if(text == NULL) {
        if(d->header != NULL) lv_obj_delete(d->header);
        d->header = NULL;
        return;
    }
    if(d->header == NULL) {
        d->header = label_create(list, &styles.header, false);
        lv_obj_move_to_index(d->header, 0);
    }
    /* text-transform: uppercase, on a copy so the caller's text stays as it is */
    char * caps = lv_strdup(text);
    LV_ASSERT_MALLOC(caps);
    if(caps == NULL) return;
    nn_text_upper(caps);
    lv_label_set_text(d->header, caps);
    lv_free(caps);
}

bool nn_list_is(lv_obj_t * obj)
{
    return data_of(obj, list_event_cb) != NULL;
}

/* ---------------------------------------------------------------- list item */

/** The trailing slot takes no room (and no gap) when it shows nothing, as the web leaves it out. */
static void refresh_trailing(item_data_t * d)
{
    bool shown = false;
    uint32_t count = lv_obj_get_child_count(d->trailing);
    for(uint32_t i = 0; i < count; i++) {
        if(!lv_obj_is_hidden(lv_obj_get_child(d->trailing, (int32_t)i))) shown = true;
    }
    lv_obj_set_hidden(d->trailing, !shown);
}

/**
 * A control added to or removed from the trailing slot, or one the owner hid or showed: LVGL tells the parent nothing
 * then, but the slot is as wide as what it shows, so its size changes (also while it is hidden).
 */
static void trailing_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) == LV_EVENT_REFR_EXT_DRAW_SIZE) {
        /* overflow: visible, as on the web: a focused control's ring reaches past the slot; redraw that far too */
        const nn_tokens_t * t = nn_ui_tokens();
        lv_event_set_ext_draw_size(e, t->stroke_focus + t->stroke_focus_offset);
        return;
    }
    lv_obj_t * trailing = lv_event_get_current_target_obj(e);
    item_data_t * d = data_of(lv_obj_get_parent(trailing), item_event_cb); /* NULL once the row is being deleted */
    if(d != NULL) refresh_trailing(d);
}

static void item_event_cb(lv_event_t * e)
{
    lv_obj_t * row = lv_event_get_current_target_obj(e);
    item_data_t * d = lv_event_get_user_data(e);
    switch(lv_event_get_code(e)) {
        case LV_EVENT_DELETE:
            lv_free(d);
            return;
        case LV_EVENT_STATE_CHANGED: {
            /* [aria-disabled] > *: the parts fade, each as one layer; the row's divider and background do not */
            bool disabled = lv_obj_has_state(row, LV_STATE_DISABLED);
            lv_obj_set_state(d->leading, LV_STATE_DISABLED, disabled);
            lv_obj_set_state(d->content, LV_STATE_DISABLED, disabled);
            lv_obj_set_state(d->trailing, LV_STATE_DISABLED, disabled);
            return;
        }
        default:
            return;
    }
}

lv_obj_t * nn_list_item_create(lv_obj_t * parent, nn_list_item_behavior_t behavior)
{
    nn_ui_register_styles(build_styles);

    item_data_t * d = lv_malloc_zeroed(sizeof(*d));
    LV_ASSERT_MALLOC(d);
    if(d == NULL) return NULL;
    bool interactive = behavior == NN_LIST_ITEM_BEHAVIOR_INTERACTIVE;

    /* A button joins the focus group and is a control for nn_audit; a static row is neither. */
    lv_obj_t * row = interactive ? lv_button_create(parent) : lv_obj_create(parent);
    lv_obj_remove_style_all(row); /* NamNam styles only: drop whatever the LVGL theme added */
    lv_obj_set_scrollable(row, false);
    lv_obj_set_clickable(row, interactive);
    lv_obj_add_style(row, &styles.row, LV_PART_MAIN);
    if(interactive) {
        lv_obj_add_style(row, &styles.row_pressed, LV_STATE_PRESSED);
        lv_obj_add_style(row, &styles.row_focus, LV_STATE_FOCUS_KEY);
    }

    d->leading = label_create(row, &styles.leading, true);
    d->content = box_create(row, &styles.content);
    d->title = label_create(d->content, &styles.title, false);
    lv_label_set_long_mode(d->title, LV_LABEL_LONG_MODE_DOTS);
    d->subtitle = label_create(d->content, &styles.subtitle, true);
    lv_label_set_long_mode(d->subtitle, LV_LABEL_LONG_MODE_DOTS);
    d->trailing = box_create(row, &styles.trailing);
    d->value = label_create(d->trailing, &styles.value, true);
    d->chevron = label_create(d->trailing, &styles.chevron, !interactive);
    lv_label_set_text(d->chevron, LV_SYMBOL_RIGHT); /* chevron_right until the icon font exists */
    lv_obj_t * parts[] = { d->leading, d->content, d->trailing };
    for(size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        lv_obj_add_style(parts[i], &styles.faded, LV_STATE_DISABLED);
    }

    lv_obj_add_event_cb(row, item_event_cb, LV_EVENT_ALL, d);
    lv_obj_add_event_cb(d->trailing, trailing_event_cb, LV_EVENT_CHILD_CREATED, NULL);
    lv_obj_add_event_cb(d->trailing, trailing_event_cb, LV_EVENT_CHILD_DELETED, NULL);
    lv_obj_add_event_cb(d->trailing, trailing_event_cb, LV_EVENT_SIZE_CHANGED, NULL);
    lv_obj_add_event_cb(d->trailing, trailing_event_cb, LV_EVENT_REFR_EXT_DRAW_SIZE, NULL);
    lv_obj_set_overflow_visible(d->trailing, true);
    lv_obj_refresh_ext_draw_size(d->trailing);
    refresh_trailing(d);
    if(nn_list_is(parent)) refresh_dividers(parent); /* the list skipped this row while it was being built */
    return row;
}

void nn_list_item_set_icon(lv_obj_t * item, const char * glyph)
{
    item_data_t * d = checked_item(item);
    if(d != NULL) set_optional(d->leading, glyph);
}

void nn_list_item_set_title(lv_obj_t * item, const char * text)
{
    item_data_t * d = checked_item(item);
    if(d != NULL) lv_label_set_text(d->title, text != NULL ? text : "");
}

void nn_list_item_set_subtitle(lv_obj_t * item, const char * text)
{
    item_data_t * d = checked_item(item);
    if(d != NULL) set_optional(d->subtitle, text);
}

void nn_list_item_set_value(lv_obj_t * item, const char * text)
{
    item_data_t * d = checked_item(item);
    if(d == NULL) return;
    set_optional(d->value, text);
    refresh_trailing(d);
}

void nn_list_item_set_chevron(lv_obj_t * item, bool show)
{
    item_data_t * d = checked_item(item);
    if(d == NULL) return;
    lv_obj_set_hidden(d->chevron, !show);
    refresh_trailing(d);
}

lv_obj_t * nn_list_item_get_trailing(lv_obj_t * item)
{
    item_data_t * d = checked_item(item);
    return d != NULL ? d->trailing : NULL;
}

bool nn_list_item_is(lv_obj_t * obj)
{
    return data_of(obj, item_event_cb) != NULL;
}
