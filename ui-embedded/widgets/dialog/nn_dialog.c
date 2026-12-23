#include "nn_dialog.h"
#include "nn_button.h"
#include "nn_parts.h"

static struct {
    lv_style_t scrim, panel, header, icon, title, body, meta, actions;
    lv_style_t tone[NN_DIALOG_STATUS_COUNT];
    bool ready;
} st;

static void begin(lv_style_t * style)
{
    if(st.ready) lv_style_reset(style); else lv_style_init(style);
}

static void text_style(lv_style_t * style, const lv_font_t * font, int32_t line, uint32_t color)
{
    int32_t top, bottom;
    begin(style);
    nn_line_box(font, line, &top, &bottom);
    lv_style_set_text_font(style, font);
    lv_style_set_text_color(style, nn_color(color));
    lv_style_set_pad_top(style, top);
    lv_style_set_pad_bottom(style, bottom);
    lv_style_set_text_line_space(style, top + bottom);
}

static void build_styles(const nn_tokens_t * t)
{
    begin(&st.scrim);
    lv_style_set_bg_color(&st.scrim, nn_color(t->dialog_scrim));
    lv_style_set_bg_opa(&st.scrim, t->dialog_scrim_opacity);
    begin(&st.panel);
    lv_style_set_width(&st.panel, t->dialog_width);
    lv_style_set_bg_color(&st.panel, nn_color(t->dialog_bg));
    lv_style_set_bg_opa(&st.panel, LV_OPA_COVER);
    lv_style_set_border_color(&st.panel, nn_color(t->dialog_border));
    lv_style_set_border_opa(&st.panel, LV_OPA_COVER);
    lv_style_set_border_width(&st.panel, t->stroke_border);
    lv_style_set_radius(&st.panel, t->dialog_radius);
    lv_style_set_pad_all(&st.panel, t->dialog_padding);
    lv_style_set_pad_row(&st.panel, t->dialog_gap);
    begin(&st.header);
    lv_style_set_pad_column(&st.header, t->dialog_header_gap);
    begin(&st.actions);
    lv_style_set_pad_row(&st.actions, t->dialog_actions_gap);
    lv_style_set_pad_column(&st.actions, t->dialog_actions_gap);

    text_style(&st.icon, nn_ui_font(NN_FONT_ICON, t->dialog_icon_size, t->font_weight_regular),
               t->dialog_icon_size, t->dialog_fg);
    lv_style_set_width(&st.icon, t->dialog_icon_size);
    lv_style_set_height(&st.icon, t->dialog_icon_size);
    lv_style_set_text_align(&st.icon, LV_TEXT_ALIGN_CENTER);
    text_style(&st.title, nn_ui_font(NN_FONT_TEXT, t->dialog_title_size, t->font_weight_semibold),
               t->dialog_title_line, t->dialog_fg);
    text_style(&st.body, nn_ui_font(NN_FONT_TEXT, t->dialog_body_size, t->font_weight_regular),
               t->dialog_body_line, t->dialog_fg);
    text_style(&st.meta, nn_ui_font(NN_FONT_TEXT, t->dialog_meta_size, t->font_weight_regular),
               t->dialog_meta_line, t->dialog_meta_fg);
    const uint32_t colors[] = { t->dialog_fg, t->dialog_status_info, t->dialog_status_warning, t->dialog_status_critical };
    for(size_t i = 0; i < NN_DIALOG_STATUS_COUNT; i++) {
        begin(&st.tone[i]);
        lv_style_set_text_color(&st.tone[i], nn_color(colors[i]));
    }
    st.ready = true;
}

static lv_obj_t * box(lv_obj_t * parent, lv_style_t * style)
{
    lv_obj_t * obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_height(obj, LV_SIZE_CONTENT);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
    lv_obj_add_style(obj, style, LV_PART_MAIN);
    return obj;
}

static lv_obj_t * label(lv_obj_t * parent, const char * words, lv_style_t * style)
{
    lv_obj_t * obj = lv_label_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_add_style(obj, style, LV_PART_MAIN);
    lv_obj_set_width(obj, lv_pct(100));
    lv_label_set_long_mode(obj, LV_LABEL_LONG_MODE_WRAP);
    lv_label_set_text(obj, words ? words : "");
    lv_obj_set_hidden(obj, !words || !*words);
    return obj;
}

static void button(lv_obj_t * parent, const char * words, nn_button_variant_t variant)
{
    lv_obj_t * action = nn_button_create(parent);
    lv_group_remove_obj(action);
    nn_button_set_variant(action, variant);
    nn_button_set_text(action, words);
    lv_obj_set_style_max_width(action, lv_pct(100), LV_PART_MAIN);
}

void nn_dialog_set_status(lv_obj_t * panel, nn_dialog_status_t status)
{
    if((unsigned)status >= NN_DIALOG_STATUS_COUNT) status = NN_DIALOG_STATUS_NEUTRAL;
    lv_obj_t * icon = lv_obj_get_child(lv_obj_get_child(panel, 0), 0);
    for(size_t i = 0; i < NN_DIALOG_STATUS_COUNT; i++) lv_obj_remove_style(icon, &st.tone[i], LV_PART_MAIN);
    lv_obj_add_style(icon, &st.tone[status], LV_PART_MAIN);
}

lv_obj_t * nn_dialog_create_inline(lv_obj_t * parent, const nn_dialog_config_t * config)
{
    nn_ui_register_styles(build_styles);
    lv_obj_t * panel = box(parent, &st.panel);
    lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_t * header = box(panel, &st.header);
    lv_obj_set_width(header, lv_pct(100));
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);

    lv_obj_t * icon = lv_label_create(header);
    lv_obj_remove_style_all(icon);
    lv_obj_add_style(icon, &st.icon, LV_PART_MAIN);
    lv_label_set_text(icon, config->icon ? config->icon : "");
    lv_obj_set_hidden(icon, !config->icon || !*config->icon);
    lv_obj_set_flex_grow(label(header, config->title, &st.title), 1);
    label(panel, config->body, &st.body);
    label(panel, config->meta, &st.meta);

    lv_obj_t * actions = box(panel, &st.actions);
    lv_obj_set_width(actions, lv_pct(100));
    lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(actions, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    if(config->dismiss && *config->dismiss) button(actions, config->dismiss, NN_BUTTON_VARIANT_SECONDARY);
    if(config->confirm && *config->confirm) button(actions, config->confirm,
            config->destructive ? NN_BUTTON_VARIANT_DANGER : NN_BUTTON_VARIANT_PRIMARY);
    nn_dialog_set_status(panel, config->status);
    return panel;
}

typedef struct {
    lv_indev_t * device;
    lv_group_t * group;
} input_t;

typedef struct {
    lv_obj_t * scrim;
    lv_obj_t * owner;
    lv_obj_t * opener;
    lv_obj_t * dismiss;
    lv_event_dsc_t * owner_event;
    lv_event_dsc_t * opener_event;
    lv_group_t * focus;
    nn_dialog_done_t on_done;
    void * context;
    size_t input_count;
    input_t * inputs;
    bool restore_focus;
} dialog_data_t;

static bool modal_input(lv_indev_t * indev, lv_display_t * display)
{
    const lv_indev_type_t type = lv_indev_get_type(indev);
    return lv_indev_get_display(indev) == display && (type == LV_INDEV_TYPE_KEYPAD || type == LV_INDEV_TYPE_ENCODER);
}

static void deleted(lv_event_t * event)
{
    dialog_data_t * data = lv_event_get_user_data(event);
    if(data->owner_event) lv_obj_remove_event_dsc(data->owner, data->owner_event);
    for(lv_indev_t * indev = lv_indev_get_next(NULL); indev; indev = lv_indev_get_next(indev)) {
        if(lv_indev_get_display(indev) != lv_obj_get_display(data->scrim)) continue;
        if(lv_indev_get_state(indev) == LV_INDEV_STATE_PRESSED) lv_indev_wait_release(indev);
        if(lv_indev_get_group(indev) != data->focus) continue;
        for(size_t i = 0; i < data->input_count; i++) {
            if(data->inputs[i].device == indev) {
                lv_indev_set_group(indev, data->inputs[i].group);
                break;
            }
        }
    }
    lv_group_delete(data->focus);
    if(data->opener) {
        lv_obj_remove_event_dsc(data->opener, data->opener_event);
        if(data->restore_focus && lv_obj_get_group(data->opener)) lv_group_focus_obj(data->opener);
    }
    lv_free(data->inputs);
    lv_free(data);
}

static void opener_deleted(lv_event_t * event)
{
    dialog_data_t * data = lv_event_get_user_data(event);
    data->opener = NULL;
    data->opener_event = NULL;
}

static void screen_event(lv_event_t * event)
{
    lv_event_code_t code = lv_event_get_code(event);
    if(code == LV_EVENT_SCREEN_UNLOAD_START || code == LV_EVENT_DELETE) {
        dialog_data_t * data = lv_event_get_user_data(event);
        data->restore_focus = false;
        nn_dialog_close(data->scrim);
    }
}

static void action_event(lv_event_t * event)
{
    dialog_data_t * data = lv_event_get_user_data(event);
    const lv_event_code_t code = lv_event_get_code(event);
    if(code == LV_EVENT_KEY) {
        if(!data->dismiss || lv_event_get_key(event) != LV_KEY_ESC) return;
    } else if(code != LV_EVENT_CLICKED) return;
    const lv_obj_t * action = lv_event_get_current_target_obj(event);
    if(lv_obj_has_state(action, LV_STATE_DISABLED)) return;
    const nn_dialog_result_t result = code == LV_EVENT_KEY || action == data->dismiss
                                      ? NN_DIALOG_RESULT_DISMISSED : NN_DIALOG_RESULT_CONFIRMED;
    nn_dialog_done_t done = data->on_done;
    void * context = data->context;
    nn_dialog_close(data->scrim);
    if(done) done(result, context);
}

lv_obj_t * nn_dialog_active(void)
{
    lv_obj_t * top = lv_layer_top();
    if(!top) return NULL;
    for(uint32_t i = 0; i < lv_obj_get_child_count(top); i++) {
        lv_obj_t * obj = lv_obj_get_child(top, (int32_t)i);
        for(uint32_t j = 0; j < lv_obj_get_event_count(obj); j++) {
            if(lv_event_dsc_get_cb(lv_obj_get_event_dsc(obj, j)) == deleted) return obj;
        }
    }
    return NULL;
}

bool nn_dialog_is_open(void)
{
    return nn_dialog_active() != NULL;
}

lv_obj_t * nn_dialog_create(lv_obj_t * owner, lv_obj_t * opener, const nn_dialog_config_t * config)
{
    lv_obj_t * top = lv_layer_top();
    const bool has_dismiss = config->dismiss && *config->dismiss;
    if(!top || nn_dialog_is_open() || !config->confirm || !*config->confirm ||
       (config->destructive && !has_dismiss)) return NULL;

    lv_display_t * display = lv_obj_get_display(top);
    size_t count = 0;
    for(lv_indev_t * indev = lv_indev_get_next(NULL); indev; indev = lv_indev_get_next(indev)) {
        if(modal_input(indev, display)) count++;
    }
    dialog_data_t * data = lv_malloc_zeroed(sizeof(*data));
    if(!data) return NULL;
    if(count) {
        data->inputs = lv_malloc(count * sizeof(*data->inputs));
        if(!data->inputs) {
            lv_free(data);
            return NULL;
        }
    }
    data->focus = lv_group_create();
    if(!data->focus) {
        lv_free(data->inputs);
        lv_free(data);
        return NULL;
    }
    data->owner = owner ? owner : lv_screen_active();
    data->opener = opener;
    data->restore_focus = true;
    data->on_done = config->on_done;
    data->context = config->context;
    lv_group_set_wrap(data->focus, true);
    for(lv_indev_t * indev = lv_indev_get_next(NULL); indev; indev = lv_indev_get_next(indev)) {
        if(!modal_input(indev, display)) continue;
        lv_group_t * previous = lv_indev_get_group(indev);
        data->inputs[data->input_count++] = (input_t){ indev, previous };
        if(!data->opener && previous) data->opener = lv_group_get_focused(previous);
        lv_indev_set_group(indev, data->focus);
    }
    if(!data->opener && lv_group_get_default()) data->opener = lv_group_get_focused(lv_group_get_default());
    if(data->opener) {
        data->opener_event = lv_obj_add_event_cb(data->opener, opener_deleted, LV_EVENT_DELETE, data);
        if(!data->opener_event) data->opener = NULL;
    }

    nn_ui_register_styles(build_styles);
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * scrim = box(top, &st.scrim);
    data->scrim = scrim;
    lv_obj_set_size(scrim, lv_pct(100), lv_pct(100));
    lv_obj_set_clickable(scrim, true);
    lv_obj_set_click_focusable(scrim, false);
    lv_obj_add_event_cb(scrim, deleted, LV_EVENT_DELETE, data);
    data->owner_event = lv_obj_add_event_cb(data->owner, screen_event, LV_EVENT_ALL, data);

    lv_obj_t * panel = nn_dialog_create_inline(scrim, config);
    const int32_t available_width = lv_display_get_horizontal_resolution(display) - 2 * t->dialog_margin;
    const int32_t available_height = lv_display_get_vertical_resolution(display) - 2 * t->dialog_margin;
    lv_obj_set_style_max_width(panel, LV_MAX(1, available_width), LV_PART_MAIN);
    lv_obj_set_style_max_height(panel, LV_MAX(1, available_height), LV_PART_MAIN);
    nn_scrolls(panel, LV_DIR_VER);
    lv_obj_set_click_focusable(panel, false); /* Like the scrim: a tap leaves the focus on its button. */
    lv_obj_set_scrollbar_mode(panel, LV_SCROLLBAR_MODE_OFF);
    lv_obj_center(panel);

    lv_obj_t * actions = lv_obj_get_child(panel, -1);
    lv_obj_t * first = lv_obj_get_child(actions, 0);
    if(has_dismiss) data->dismiss = first;
    for(uint32_t i = 0; i < lv_obj_get_child_count(actions); i++) {
        lv_obj_t * action = lv_obj_get_child(actions, (int32_t)i);
        lv_group_add_obj(data->focus, action);
        lv_obj_add_event_cb(action, action_event, LV_EVENT_ALL, data);
    }
    lv_group_focus_obj(first);
    nn_ui_fade(scrim, LV_OPA_TRANSP, LV_OPA_COVER, t->motion_duration_enter, &t->motion_easing_standard, NULL);
    return scrim;
}

void nn_dialog_close(lv_obj_t * dialog)
{
    if(dialog) lv_obj_delete(dialog);
}
