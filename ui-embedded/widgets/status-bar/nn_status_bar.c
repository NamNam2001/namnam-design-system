#include "nn_status_bar.h"
#include "nn_ui.h"

static struct {
    lv_style_t bar, items, item, time, label, icon, pressed, focus, disabled;
    lv_style_t icon_tone[NN_STATUS_BAR_STATUS_COUNT];
    lv_style_t label_tone[NN_STATUS_BAR_STATUS_COUNT];
    bool ready;
} styles;

static void style_begin(lv_style_t * style)
{
    if(styles.ready) lv_style_reset(style); else lv_style_init(style);
}

static void text_style(lv_style_t * style, const lv_font_t * font, int32_t line)
{
    int32_t top, bottom;
    nn_line_box(font, line, &top, &bottom);
    lv_style_set_text_font(style, font);
    lv_style_set_pad_top(style, top);
    lv_style_set_pad_bottom(style, bottom);
}

static void build_styles(const nn_tokens_t * t)
{
    style_begin(&styles.bar);
    lv_style_set_height(&styles.bar, t->status_bar_height);
    lv_style_set_bg_color(&styles.bar, nn_color(t->status_bar_bg));
    lv_style_set_bg_opa(&styles.bar, LV_OPA_COVER);
    lv_style_set_pad_left(&styles.bar, t->status_bar_padding_x);
    lv_style_set_pad_right(&styles.bar, t->status_bar_padding_x);
    lv_style_set_pad_column(&styles.bar, t->status_bar_gap);
    style_begin(&styles.items);
    lv_style_set_height(&styles.items, t->status_bar_height);
    lv_style_set_pad_column(&styles.items, t->status_bar_gap);
    style_begin(&styles.item);
    lv_style_set_height(&styles.item, t->status_bar_height);
    lv_style_set_min_width(&styles.item, LV_MAX(t->status_bar_height, t->hit_area_min));
    lv_style_set_pad_left(&styles.item, t->status_bar_item_padding_x);
    lv_style_set_pad_right(&styles.item, t->status_bar_item_padding_x);
    lv_style_set_pad_column(&styles.item, t->status_bar_item_gap);
    lv_style_set_radius(&styles.item, t->status_bar_item_radius);

    const lv_font_t * font = nn_ui_font(NN_FONT_TEXT, t->status_bar_text_size, t->font_weight_medium);
    style_begin(&styles.time);
    text_style(&styles.time, font, t->status_bar_text_line);
    lv_style_set_height(&styles.time, t->status_bar_text_line);
    lv_style_set_text_color(&styles.time, nn_color(t->status_bar_fg));
    style_begin(&styles.label);
    text_style(&styles.label, font, t->status_bar_text_line);
    lv_style_set_height(&styles.label, t->status_bar_text_line);
    style_begin(&styles.icon);
    text_style(&styles.icon, nn_ui_font(NN_FONT_ICON, t->status_bar_icon_size, t->font_weight_medium), t->status_bar_icon_size);
    lv_style_set_width(&styles.icon, t->status_bar_icon_size);
    lv_style_set_height(&styles.icon, t->status_bar_icon_size);
    lv_style_set_text_align(&styles.icon, LV_TEXT_ALIGN_CENTER);

    style_begin(&styles.pressed);
    lv_style_set_bg_opa(&styles.pressed, LV_OPA_COVER);
    lv_style_set_bg_color(&styles.pressed, nn_color_over(t->status_bar_label_fg, t->status_bar_bg, t->opacity_state_pressed));
    style_begin(&styles.focus);
    lv_style_set_outline_width(&styles.focus, t->stroke_focus);
    lv_style_set_outline_pad(&styles.focus, -t->stroke_focus);
    lv_style_set_outline_color(&styles.focus, nn_color(t->focus_ring));
    lv_style_set_outline_opa(&styles.focus, LV_OPA_COVER);
    style_begin(&styles.disabled);
    lv_style_set_opa_layered(&styles.disabled, t->status_bar_disabled_opacity);

    const uint32_t colors[] = { t->status_bar_fg, t->status_bar_status_info,
                               t->status_bar_status_warning, t->status_bar_status_critical };
    for(size_t i = 0; i < NN_STATUS_BAR_STATUS_COUNT; i++) {
        style_begin(&styles.icon_tone[i]);
        style_begin(&styles.label_tone[i]);
        lv_style_set_text_color(&styles.icon_tone[i], nn_color(colors[i]));
        lv_style_set_text_color(&styles.label_tone[i], nn_color(i ? t->status_bar_label_fg : t->status_bar_fg));
    }
    styles.ready = true;
}

typedef struct {
    uint32_t id;
    nn_status_bar_tap_t on_tap;
    void * context;
} item_data_t;

static void item_event(lv_event_t * e)
{
    item_data_t * data = lv_event_get_user_data(e);
    if(lv_event_get_code(e) == LV_EVENT_DELETE) lv_free(data);
    else if(lv_event_get_code(e) == LV_EVENT_CLICKED && data->on_tap &&
            !lv_obj_has_state(lv_event_get_current_target_obj(e), LV_STATE_DISABLED)) data->on_tap(data->id, data->context);
}

static item_data_t * data_of(lv_obj_t * item)
{
    for(uint32_t i = 0; i < lv_obj_get_event_count(item); i++) {
        lv_event_dsc_t * dsc = lv_obj_get_event_dsc(item, i);
        if(lv_event_dsc_get_cb(dsc) == item_event) return lv_event_dsc_get_user_data(dsc);
    }
    return NULL;
}

static lv_obj_t * row(lv_obj_t * obj, lv_style_t * style)
{
    lv_obj_remove_style_all(obj);
    lv_obj_set_width(obj, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(obj, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(obj, style, LV_PART_MAIN);
    return obj;
}

static lv_obj_t * make_item(lv_obj_t * parent)
{
    item_data_t * data = lv_malloc_zeroed(sizeof(*data));
    if(data == NULL) return NULL;
    lv_obj_t * item = row(lv_button_create(parent), &styles.item);
    lv_group_remove_obj(item);
    lv_obj_add_event_cb(item, item_event, LV_EVENT_ALL, data);
    lv_obj_set_state_trickle(item, true);
    lv_obj_add_style(item, &styles.pressed, LV_STATE_PRESSED);
    lv_obj_add_style(item, &styles.focus, LV_STATE_FOCUS_KEY);
    lv_obj_t * icon = lv_label_create(item);
    lv_obj_t * label = lv_label_create(item);
    lv_obj_remove_style_all(icon);
    lv_obj_remove_style_all(label);
    lv_obj_add_style(icon, &styles.icon, LV_PART_MAIN);
    lv_obj_add_style(label, &styles.label, LV_PART_MAIN);
    lv_obj_add_style(icon, &styles.disabled, LV_STATE_DISABLED);
    lv_obj_add_style(label, &styles.disabled, LV_STATE_DISABLED);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    return item;
}

static void update_item(lv_obj_t * item, const nn_status_bar_item_t * props)
{
    item_data_t * data = data_of(item);
    *data = (item_data_t){ props->id, props->on_tap, props->context };
    lv_obj_set_clickable(item, props->on_tap != NULL);
    if(!props->on_tap) lv_group_remove_obj(item);
    else if(!lv_obj_get_group(item) && lv_group_get_default()) lv_group_add_obj(lv_group_get_default(), item);
    lv_obj_set_state(item, LV_STATE_DISABLED, props->disabled);

    const char * fallback[] = { "", "Info", "Warning", "Critical" };
    const unsigned status = (unsigned)props->status < NN_STATUS_BAR_STATUS_COUNT ? props->status : NN_STATUS_BAR_STATUS_NEUTRAL;
    const char * words = props->label && *props->label ? props->label : fallback[status];
    lv_obj_t * icon = lv_obj_get_child(item, 0);
    lv_obj_t * label = lv_obj_get_child(item, 1);
    for(size_t i = 0; i < NN_STATUS_BAR_STATUS_COUNT; i++) {
        lv_obj_remove_style(icon, &styles.icon_tone[i], LV_PART_MAIN);
        lv_obj_remove_style(label, &styles.label_tone[i], LV_PART_MAIN);
    }
    lv_obj_add_style(icon, &styles.icon_tone[status], LV_PART_MAIN);
    lv_obj_add_style(label, &styles.label_tone[status], LV_PART_MAIN);
    lv_label_set_text(icon, props->icon ? props->icon : status ? LV_SYMBOL_WARNING : "");
    lv_label_set_text(label, words);
    lv_obj_set_hidden(label, !*words);
}

static void fit_items(lv_obj_t * bar)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * items = lv_obj_get_child(bar, 1);
    int32_t count = (int32_t)lv_obj_get_child_count(items);
    if(!count) return;
    int32_t room = lv_obj_get_content_width(bar) - count * t->status_bar_gap - t->status_bar_height;
    int32_t label_width = LV_MAX(t->status_bar_height, room / count) -
                          t->status_bar_icon_size - t->status_bar_item_gap - 2 * t->status_bar_item_padding_x;
    for(int32_t i = 0; i < count; i++) {
        lv_obj_t * label = lv_obj_get_child(lv_obj_get_child(items, i), 1);
        lv_obj_set_style_max_width(label, LV_MAX(1, label_width), LV_PART_MAIN);
    }
}

static void bar_resized(lv_event_t * e)
{
    fit_items(lv_event_get_current_target_obj(e));
}

lv_obj_t * nn_status_bar_create(lv_obj_t * parent)
{
    nn_ui_register_styles(build_styles);
    lv_obj_t * bar = row(lv_obj_create(parent), &styles.bar);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_t * time = lv_label_create(bar);
    lv_obj_remove_style_all(time);
    lv_obj_add_style(time, &styles.time, LV_PART_MAIN);
    lv_obj_set_flex_grow(time, 1);
    lv_label_set_long_mode(time, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_text(time, "");
    row(lv_obj_create(bar), &styles.items);
    lv_obj_add_event_cb(bar, bar_resized, LV_EVENT_SIZE_CHANGED, NULL);
    lv_obj_add_event_cb(bar, bar_resized, LV_EVENT_STYLE_CHANGED, NULL);
    return bar;
}

void nn_status_bar_set_time(lv_obj_t * bar, const char * time)
{
    lv_label_set_text(lv_obj_get_child(bar, 0), time ? time : "");
}

void nn_status_bar_set_items(lv_obj_t * bar, const nn_status_bar_item_t * props, size_t count)
{
    lv_obj_t * items = lv_obj_get_child(bar, 1);
    for(size_t i = 0; i < count; i++) {
        lv_obj_t * item = NULL;
        for(uint32_t j = (uint32_t)i; j < lv_obj_get_child_count(items); j++) {
            lv_obj_t * candidate = lv_obj_get_child(items, (int32_t)j);
            if(data_of(candidate)->id == props[i].id) {
                item = candidate;
                break;
            }
        }
        if(item == NULL) item = make_item(items);
        if(item == NULL) return;
        lv_obj_move_to_index(item, (int32_t)i);
        update_item(item, &props[i]);
    }
    while(lv_obj_get_child_count(items) > count) lv_obj_delete(lv_obj_get_child(items, -1));
    lv_obj_update_layout(bar);
    fit_items(bar);
}
