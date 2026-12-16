#include "nn_toast.h"
#include "nn_ui.h"

static struct {
    lv_style_t root, overlay, icon, text, text_with_icon;
    lv_style_t tone[NN_TOAST_STATUS_COUNT];
    bool ready;
} st;

static void begin(lv_style_t * style)
{
    if(st.ready) lv_style_reset(style); else lv_style_init(style);
}

static void build_styles(const nn_tokens_t * t)
{
    begin(&st.root);
    lv_style_set_bg_color(&st.root, nn_color(t->toast_bg));
    lv_style_set_bg_opa(&st.root, LV_OPA_COVER);
    lv_style_set_border_color(&st.root, nn_color(t->toast_border));
    lv_style_set_border_width(&st.root, t->stroke_border);
    lv_style_set_border_opa(&st.root, LV_OPA_COVER);
    lv_style_set_radius(&st.root, t->toast_radius);
    lv_style_set_pad_left(&st.root, t->toast_padding_x);
    lv_style_set_pad_right(&st.root, t->toast_padding_x);
    lv_style_set_pad_top(&st.root, t->toast_padding_y);
    lv_style_set_pad_bottom(&st.root, t->toast_padding_y);
    lv_style_set_pad_column(&st.root, t->toast_gap);
    lv_style_set_max_width(&st.root, t->toast_max_width);
    begin(&st.overlay);
    lv_style_set_align(&st.overlay, LV_ALIGN_BOTTOM_MID);
    lv_style_set_y(&st.overlay, -t->toast_margin);

    begin(&st.icon);
    const lv_font_t * icon_font = nn_ui_font(NN_FONT_ICON, t->toast_icon_size, t->font_weight_regular);
    int32_t top, bottom;
    nn_line_box(icon_font, t->toast_icon_size, &top, NULL);
    lv_style_set_text_font(&st.icon, icon_font);
    lv_style_set_text_align(&st.icon, LV_TEXT_ALIGN_CENTER);
    lv_style_set_width(&st.icon, t->toast_icon_size);
    lv_style_set_height(&st.icon, t->toast_icon_size);
    lv_style_set_pad_top(&st.icon, top);

    begin(&st.text);
    const lv_font_t * font = nn_ui_font(NN_FONT_TEXT, t->toast_text_size, t->font_weight_regular);
    nn_line_box(font, t->toast_text_line, &top, &bottom);
    lv_style_set_text_font(&st.text, font);
    lv_style_set_pad_top(&st.text, top);
    lv_style_set_pad_bottom(&st.text, bottom);
    lv_style_set_text_line_space(&st.text, top + bottom);
    lv_style_set_text_color(&st.text, nn_color(t->toast_fg));
    const int32_t room = t->toast_max_width - 2 * (t->toast_padding_x + t->stroke_border);
    lv_style_set_max_width(&st.text, room);
    begin(&st.text_with_icon);
    lv_style_set_max_width(&st.text_with_icon, room - t->toast_icon_size - t->toast_gap);

    begin(&st.tone[NN_TOAST_STATUS_INFO]);
    begin(&st.tone[NN_TOAST_STATUS_ERROR]);
    lv_style_set_text_color(&st.tone[NN_TOAST_STATUS_INFO], nn_color(t->toast_status_info));
    lv_style_set_text_color(&st.tone[NN_TOAST_STATUS_ERROR], nn_color(t->toast_status_error));
    st.ready = true;
}

void nn_toast_set_status(lv_obj_t * toast, nn_toast_status_t status)
{
    lv_obj_t * icon = lv_obj_get_child(toast, 0);
    if((unsigned)status >= NN_TOAST_STATUS_COUNT) status = NN_TOAST_STATUS_INFO;
    for(size_t i = 0; i < NN_TOAST_STATUS_COUNT; i++) lv_obj_remove_style(icon, &st.tone[i], LV_PART_MAIN);
    lv_obj_add_style(icon, &st.tone[status], LV_PART_MAIN);
}

lv_obj_t * nn_toast_create_inline(lv_obj_t * parent, const nn_toast_config_t * config)
{
    nn_ui_register_styles(build_styles);
    lv_obj_t * toast = lv_obj_create(parent);
    lv_obj_remove_style_all(toast);
    lv_obj_set_size(toast, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_clickable(toast, false);
    lv_obj_set_scrollable(toast, false);
    lv_obj_set_flex_flow(toast, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(toast, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(toast, &st.root, LV_PART_MAIN);

    lv_obj_t * icon = lv_label_create(toast);
    lv_obj_remove_style_all(icon);
    lv_obj_set_clickable(icon, false);
    lv_obj_add_style(icon, &st.icon, LV_PART_MAIN);
    lv_label_set_text(icon, config->icon ? config->icon : "");
    lv_obj_set_hidden(icon, !config->icon || !*config->icon);

    lv_obj_t * text = lv_label_create(toast);
    lv_obj_remove_style_all(text);
    lv_obj_set_clickable(text, false);
    lv_obj_add_style(text, &st.text, LV_PART_MAIN);
    if(!lv_obj_is_hidden(icon)) lv_obj_add_style(text, &st.text_with_icon, LV_PART_MAIN);
    lv_label_set_long_mode(text, LV_LABEL_LONG_MODE_WRAP);
    lv_label_set_text(text, config->text ? config->text : "");
    nn_toast_set_status(toast, config->status);
    return toast;
}

typedef struct {
    lv_obj_t * toast;
    lv_obj_t * owner;
    lv_event_dsc_t * owner_event;
    lv_timer_t * timer;
    bool closing;
} toast_data_t;

static void deleted(lv_event_t * event)
{
    toast_data_t * data = lv_event_get_user_data(event);
    if(data->timer) lv_timer_delete(data->timer);
    if(data->owner_event) lv_obj_remove_event_dsc(data->owner, data->owner_event);
    lv_free(data);
}

static toast_data_t * active(lv_obj_t ** toast)
{
    lv_obj_t * top = lv_layer_top();
    if(!top) return NULL;
    for(uint32_t i = 0; i < lv_obj_get_child_count(top); i++) {
        lv_obj_t * obj = lv_obj_get_child(top, (int32_t)i);
        for(uint32_t j = 0; j < lv_obj_get_event_count(obj); j++) {
            lv_event_dsc_t * dsc = lv_obj_get_event_dsc(obj, j);
            if(lv_event_dsc_get_cb(dsc) != deleted) continue;
            if(toast) *toast = obj;
            return lv_event_dsc_get_user_data(dsc);
        }
    }
    return NULL;
}

static void fade_finished(lv_anim_t * animation)
{
    lv_obj_delete(lv_anim_get_user_data(animation));
}

static void close_toast(lv_obj_t * toast, toast_data_t * data)
{
    if(data->closing) return;
    data->closing = true;
    if(data->timer) {
        lv_timer_delete(data->timer);
        data->timer = NULL;
    }
    const nn_tokens_t * t = nn_ui_tokens();
    nn_ui_fade(toast, lv_obj_get_style_opa(toast, LV_PART_MAIN), LV_OPA_TRANSP,
               t->motion_duration_exit, &t->motion_easing_exit, fade_finished);
}

static void timeout(lv_timer_t * timer)
{
    toast_data_t * data = lv_timer_get_user_data(timer);
    close_toast(data->toast, data);
}

static void screen_event(lv_event_t * event)
{
    lv_event_code_t code = lv_event_get_code(event);
    if(code == LV_EVENT_SCREEN_UNLOAD_START || code == LV_EVENT_DELETE) lv_obj_delete(lv_event_get_user_data(event));
}

lv_obj_t * nn_toast_show(lv_obj_t * owner, const nn_toast_config_t * config)
{
    lv_obj_t * top = lv_layer_top();
    if(!top) return NULL;
    toast_data_t * data = lv_malloc_zeroed(sizeof(*data));
    if(!data) return NULL;
    lv_obj_t * previous = NULL;
    if(active(&previous)) lv_obj_delete(previous);

    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * toast = nn_toast_create_inline(top, config);
    data->toast = toast;
    lv_obj_add_style(toast, &st.overlay, LV_PART_MAIN);
    lv_obj_add_event_cb(toast, deleted, LV_EVENT_DELETE, data);
    data->owner = owner ? owner : lv_screen_active();
    data->owner_event = lv_obj_add_event_cb(data->owner, screen_event, LV_EVENT_ALL, toast);
    const uint32_t duration = config->duration == NN_TOAST_DEFAULT_DURATION ? t->toast_duration : config->duration;
    if(duration) {
        data->timer = lv_timer_create(timeout, duration, data);
        if(!data->timer) {
            lv_obj_delete(toast);
            return NULL;
        }
    }
    nn_ui_fade(toast, LV_OPA_TRANSP, LV_OPA_COVER, t->motion_duration_enter, &t->motion_easing_standard, NULL);
    return toast;
}

bool nn_toast_is_open(void)
{
    toast_data_t * data = active(NULL);
    return data && !data->closing;
}

void nn_toast_dismiss(void)
{
    lv_obj_t * toast = NULL;
    toast_data_t * data = active(&toast);
    if(data) close_toast(toast, data);
}
