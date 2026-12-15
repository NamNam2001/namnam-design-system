#include "nn_nav_rail.h"
#include "nn_ui.h"

static struct {
    lv_style_t rail, item, focus, indicator, selected, pressed, selected_pressed;
    lv_style_t icon, selected_icon, label, selected_label, disabled, badge;
    bool ready;
} st;

static void begin(lv_style_t * style)
{
    if(st.ready) lv_style_reset(style); else lv_style_init(style);
}

static void text(lv_style_t * style, const lv_font_t * font, int32_t line, uint32_t fg)
{
    int32_t top, bottom;
    nn_line_box(font, line, &top, &bottom);
    lv_style_set_text_font(style, font);
    lv_style_set_text_color(style, nn_color(fg));
    lv_style_set_pad_top(style, top);
    lv_style_set_pad_bottom(style, bottom);
    lv_style_set_text_align(style, LV_TEXT_ALIGN_CENTER);
}

static void fill(lv_style_t * style, lv_color_t color)
{
    begin(style);
    lv_style_set_bg_color(style, color);
    lv_style_set_bg_opa(style, LV_OPA_COVER);
}

static void build_styles(const nn_tokens_t * t)
{
    fill(&st.rail, nn_color(t->nav_rail_bg));
    lv_style_set_pad_all(&st.rail, t->nav_rail_padding);
    lv_style_set_pad_row(&st.rail, t->nav_rail_gap);
    lv_style_set_border_width(&st.rail, t->stroke_border);
    lv_style_set_border_side(&st.rail, LV_BORDER_SIDE_RIGHT);
    lv_style_set_border_color(&st.rail, nn_color(t->nav_rail_border));
    lv_style_set_border_opa(&st.rail, LV_OPA_COVER);

    begin(&st.item);
    lv_style_set_width(&st.item, t->nav_rail_item_size + t->nav_rail_item_extra);
    lv_style_set_min_height(&st.item, t->nav_rail_item_size);
    lv_style_set_pad_row(&st.item, t->nav_rail_gap);
    lv_style_set_radius(&st.item, t->nav_rail_item_radius);
    begin(&st.focus);
    lv_style_set_outline_width(&st.focus, t->stroke_focus);
    lv_style_set_outline_pad(&st.focus, -t->stroke_focus);
    lv_style_set_outline_color(&st.focus, nn_color(t->focus_ring));
    lv_style_set_outline_opa(&st.focus, LV_OPA_COVER);

    begin(&st.indicator);
    const int32_t inner_width = t->nav_rail_icon_size + 2 * t->nav_rail_indicator_pad_x;
    const int32_t inner_height = t->nav_rail_icon_size + 2 * t->nav_rail_indicator_pad_y;
    lv_style_set_width(&st.indicator, inner_width);
    lv_style_set_height(&st.indicator, inner_height);
    lv_style_set_radius(&st.indicator, t->nav_rail_radius);
    fill(&st.selected, nn_color(t->nav_rail_selected_bg));
    fill(&st.pressed, nn_color_over(t->nav_rail_state_layer, t->nav_rail_bg, t->opacity_state_pressed));
    fill(&st.selected_pressed,
         nn_color_over(t->nav_rail_selected_state_layer, t->nav_rail_selected_bg, t->opacity_state_pressed));

    begin(&st.icon);
    text(&st.icon, nn_ui_font(NN_FONT_ICON, t->nav_rail_icon_size, t->font_weight_regular),
         t->nav_rail_icon_size, t->nav_rail_fg);
    lv_style_set_width(&st.icon, t->nav_rail_icon_size);
    lv_style_set_height(&st.icon, t->nav_rail_icon_size);
    lv_style_set_align(&st.icon, LV_ALIGN_CENTER);
    begin(&st.selected_icon);
    lv_style_set_text_color(&st.selected_icon, nn_color(t->nav_rail_selected_fg));
    begin(&st.label);
    text(&st.label, nn_ui_font(NN_FONT_TEXT, t->nav_rail_label_size, t->font_weight_regular),
         t->nav_rail_label_line, t->nav_rail_fg);
    lv_style_set_max_width(&st.label, lv_pct(100));
    lv_style_set_height(&st.label, t->nav_rail_label_line);
    begin(&st.selected_label);
    text(&st.selected_label, nn_ui_font(NN_FONT_TEXT, t->nav_rail_label_size, t->font_weight_semibold),
         t->nav_rail_label_line, t->nav_rail_selected_label);
    begin(&st.disabled);
    lv_style_set_opa_layered(&st.disabled, t->nav_rail_disabled_opacity);

    const int32_t content_height = inner_height + t->nav_rail_gap + t->nav_rail_label_line;
    const int32_t overhang = t->badge_height / 4;
    const int32_t rise = LV_MIN(overhang, LV_MAX(0, (t->nav_rail_item_size - content_height) / 2));
    begin(&st.badge);
    lv_style_set_align(&st.badge, LV_ALIGN_TOP_RIGHT);
    lv_style_set_x(&st.badge, overhang);
    /* The corner may overhang the pill while staying inside the actual tap target. */
    lv_style_set_y(&st.badge, -rise);
    st.ready = true;
}

typedef struct {
    nn_nav_rail_select_t select;
    void * context;
} rail_data_t;

typedef struct {
    uint32_t id;
} item_data_t;

static void rail_deleted(lv_event_t * e)
{
    lv_free(lv_event_get_user_data(e));
}

static void * callback_data(lv_obj_t * obj, lv_event_cb_t cb)
{
    for(uint32_t i = 0; i < lv_obj_get_event_count(obj); i++) {
        lv_event_dsc_t * dsc = lv_obj_get_event_dsc(obj, i);
        if(lv_event_dsc_get_cb(dsc) == cb) return lv_event_dsc_get_user_data(dsc);
    }
    return NULL;
}

static void item_event(lv_event_t * e)
{
    const lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * item = lv_event_get_current_target_obj(e);
    item_data_t * data = lv_event_get_user_data(e);
    if(code == LV_EVENT_DELETE) lv_free(data);
    else if(code == LV_EVENT_CLICKED && !lv_obj_has_state(item, LV_STATE_DISABLED)) {
        lv_obj_t * rail = lv_obj_get_parent(item);
        const rail_data_t * state = callback_data(rail, rail_deleted);
        if(state->select) state->select(rail, data->id, lv_obj_has_state(item, LV_STATE_CHECKED), state->context);
    }
}

static lv_obj_t * item_by_id(lv_obj_t * rail, uint32_t id)
{
    for(uint32_t i = 0; i < lv_obj_get_child_count(rail); i++) {
        lv_obj_t * item = lv_obj_get_child(rail, (int32_t)i);
        const item_data_t * data = callback_data(item, item_event);
        if(data && data->id == id) return item;
    }
    return NULL;
}

static void pill_overhang(lv_event_t * e)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_event_set_ext_draw_size(e, t->badge_height / 4);
}

lv_obj_t * nn_nav_rail_create(lv_obj_t * parent, nn_nav_rail_select_t select, void * context)
{
    nn_ui_register_styles(build_styles);
    rail_data_t * data = lv_malloc(sizeof(*data));
    if(data == NULL) return NULL;
    *data = (rail_data_t){ select, context };
    lv_obj_t * rail = lv_obj_create(parent);
    lv_obj_remove_style_all(rail);
    lv_obj_set_size(rail, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_clickable(rail, false);
    lv_obj_set_scroll_dir(rail, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(rail, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_flex_flow(rail, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(rail, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(rail, &st.rail, LV_PART_MAIN);
    lv_obj_add_event_cb(rail, rail_deleted, LV_EVENT_DELETE, data);
    return rail;
}

lv_obj_t * nn_nav_rail_add(lv_obj_t * rail, uint32_t id, const char * glyph, const char * words)
{
    if(item_by_id(rail, id)) return NULL;
    item_data_t * data = lv_malloc(sizeof(*data));
    if(data == NULL) return NULL;
    data->id = id;
    lv_obj_t * item = lv_button_create(rail);
    lv_obj_remove_style_all(item);
    lv_obj_set_height(item, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(item, false);
    lv_obj_set_state_trickle(item, true);
    lv_obj_set_flex_flow(item, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(item, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(item, &st.item, LV_PART_MAIN);
    lv_obj_add_style(item, &st.focus, LV_STATE_FOCUS_KEY);
    lv_obj_add_event_cb(item, item_event, LV_EVENT_ALL, data);

    lv_obj_t * pill = lv_obj_create(item);
    lv_obj_remove_style_all(pill);
    lv_obj_set_scrollable(pill, false);
    lv_obj_set_clickable(pill, false);
    lv_obj_set_overflow_visible(pill, true);
    lv_obj_set_state_trickle(pill, true);
    lv_obj_add_style(pill, &st.indicator, LV_PART_MAIN);
    lv_obj_add_style(pill, &st.selected, LV_STATE_CHECKED);
    lv_obj_add_style(pill, &st.pressed, LV_STATE_PRESSED);
    lv_obj_add_style(pill, &st.selected_pressed, LV_STATE_CHECKED | LV_STATE_PRESSED);
    lv_obj_add_style(pill, &st.disabled, LV_STATE_DISABLED);
    lv_obj_add_event_cb(pill, pill_overhang, LV_EVENT_REFR_EXT_DRAW_SIZE, NULL);
    lv_obj_refresh_ext_draw_size(pill);

    lv_obj_t * icon = lv_label_create(pill);
    lv_obj_remove_style_all(icon);
    lv_obj_add_style(icon, &st.icon, LV_PART_MAIN);
    lv_obj_add_style(icon, &st.selected_icon, LV_STATE_CHECKED);
    lv_label_set_text(icon, glyph ? glyph : "");
    lv_obj_t * badge = nn_badge_create(pill);
    lv_obj_add_style(badge, &st.badge, LV_PART_MAIN);

    lv_obj_t * label = lv_label_create(item);
    lv_obj_remove_style_all(label);
    lv_obj_add_style(label, &st.label, LV_PART_MAIN);
    lv_obj_add_style(label, &st.selected_label, LV_STATE_CHECKED);
    lv_obj_add_style(label, &st.disabled, LV_STATE_DISABLED);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(label, words ? words : "");
    return item;
}

void nn_nav_rail_set_current(lv_obj_t * rail, uint32_t id)
{
    lv_obj_t * current = item_by_id(rail, id);
    for(uint32_t i = 0; i < lv_obj_get_child_count(rail); i++) {
        lv_obj_t * item = lv_obj_get_child(rail, (int32_t)i);
        lv_obj_set_state(item, LV_STATE_CHECKED, item == current);
    }
}

void nn_nav_rail_set_disabled(lv_obj_t * rail, uint32_t id, bool disabled)
{
    lv_obj_t * item = item_by_id(rail, id);
    if(item) lv_obj_set_state(item, LV_STATE_DISABLED, disabled);
}

void nn_nav_rail_set_badge(lv_obj_t * rail, uint32_t id, int32_t count, nn_badge_tone_t tone)
{
    lv_obj_t * item = item_by_id(rail, id);
    if(!item) return;
    lv_obj_t * badge = lv_obj_get_child(lv_obj_get_child(item, 0), 1);
    nn_badge_set_tone(badge, tone);
    nn_badge_set_count(badge, count, NN_BADGE_DEFAULT_MAX);
}
