#include "nn_banner.h"
#include "nn_button.h"

static struct {
    lv_style_t root, content, icon, title, meta;
    lv_style_t tone[NN_BANNER_STATUS_COUNT];
    bool ready;
} st;

static void begin(lv_style_t * style)
{
    if(st.ready) lv_style_reset(style); else lv_style_init(style);
}

static void text_style(lv_style_t * style, const lv_font_t * font, int32_t line, uint32_t color)
{
    begin(style);
    int32_t top, bottom;
    nn_line_box(font, line, &top, &bottom);
    lv_style_set_text_font(style, font);
    lv_style_set_text_color(style, nn_color(color));
    lv_style_set_pad_top(style, top);
    lv_style_set_pad_bottom(style, bottom);
    lv_style_set_text_line_space(style, top + bottom);
}

static void build_styles(const nn_tokens_t * t)
{
    begin(&st.root);
    lv_style_set_bg_color(&st.root, nn_color(t->banner_bg));
    lv_style_set_bg_opa(&st.root, LV_OPA_COVER);
    lv_style_set_border_color(&st.root, nn_color(t->banner_border));
    lv_style_set_border_width(&st.root, t->stroke_border);
    lv_style_set_border_opa(&st.root, LV_OPA_COVER);
    lv_style_set_radius(&st.root, t->banner_radius);
    lv_style_set_min_height(&st.root, t->banner_min_height);
    lv_style_set_pad_left(&st.root, t->banner_padding_x);
    lv_style_set_pad_right(&st.root, t->banner_padding_x);
    lv_style_set_pad_top(&st.root, t->banner_padding_y);
    lv_style_set_pad_bottom(&st.root, t->banner_padding_y);
    begin(&st.content);
    lv_style_set_pad_column(&st.content, t->banner_gap);

    text_style(&st.icon, nn_ui_font(NN_FONT_ICON, t->banner_icon_size, t->font_weight_regular),
               t->banner_icon_size, t->banner_fg);
    lv_style_set_width(&st.icon, t->banner_icon_size);
    lv_style_set_height(&st.icon, t->banner_icon_size);
    lv_style_set_text_align(&st.icon, LV_TEXT_ALIGN_CENTER);
    text_style(&st.title, nn_ui_font(NN_FONT_TEXT, t->banner_title_size, t->font_weight_medium),
               t->banner_title_line, t->banner_fg);
    text_style(&st.meta, nn_ui_font(NN_FONT_TEXT, t->banner_meta_size, t->font_weight_regular),
               t->banner_meta_line, t->banner_meta_fg);
    lv_style_set_height(&st.meta, t->banner_meta_line);
    lv_style_set_max_width(&st.meta, lv_pct(35));
    const uint32_t colors[] = { t->banner_status_info, t->banner_status_warning, t->banner_status_critical };
    for(size_t i = 0; i < NN_BANNER_STATUS_COUNT; i++) {
        begin(&st.tone[i]);
        lv_style_set_text_color(&st.tone[i], nn_color(colors[i]));
    }
    st.ready = true;
}

static lv_obj_t * label(lv_obj_t * parent, const char * text, lv_style_t * style)
{
    lv_obj_t * obj = lv_label_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_add_style(obj, style, LV_PART_MAIN);
    lv_obj_set_clickable(obj, false);
    lv_label_set_text(obj, text ? text : "");
    return obj;
}

void nn_banner_set_status(lv_obj_t * banner, nn_banner_status_t status, const char * glyph)
{
    if((unsigned)status >= NN_BANNER_STATUS_COUNT) status = NN_BANNER_STATUS_INFO;
    const char * icons[] = { LV_SYMBOL_BELL, LV_SYMBOL_WARNING, LV_SYMBOL_CLOSE };
    lv_obj_t * mark = lv_obj_get_child(lv_obj_get_child(banner, 0), 0);
    for(size_t i = 0; i < NN_BANNER_STATUS_COUNT; i++) lv_obj_remove_style(mark, &st.tone[i], LV_PART_MAIN);
    lv_obj_add_style(mark, &st.tone[status], LV_PART_MAIN);
    lv_label_set_text(mark, glyph && *glyph ? glyph : icons[status]);
}

lv_obj_t * nn_banner_create(lv_obj_t * parent, const nn_banner_config_t * config)
{
    nn_ui_register_styles(build_styles);
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_scrollable(row, false);
    lv_obj_set_clickable(row, false);
    lv_obj_add_style(row, &st.root, LV_PART_MAIN);

    /* A content-sized flex row aligns its track at the start. Center that track
     * in the outer minimum-height surface while letting wrapped content grow it. */
    lv_obj_t * content = lv_obj_create(row);
    lv_obj_remove_style_all(content);
    lv_obj_set_size(content, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_scrollable(content, false);
    lv_obj_set_clickable(content, false);
    lv_obj_center(content);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_add_style(content, &st.content, LV_PART_MAIN);

    label(content, NULL, &st.icon);
    lv_obj_t * title = label(content, config->title, &st.title);
    lv_obj_set_flex_grow(title, 1);
    lv_label_set_long_mode(title, LV_LABEL_LONG_MODE_WRAP);
    if(config->meta && *config->meta) lv_label_set_long_mode(label(content, config->meta, &st.meta), LV_LABEL_LONG_MODE_DOTS);
    if(config->action && *config->action) {
        lv_obj_t * action = nn_button_create(content);
        nn_button_set_variant(action, NN_BUTTON_VARIANT_GHOST);
        nn_button_set_size(action, NN_BUTTON_SIZE_SM);
        nn_button_set_text(action, config->action);
        lv_obj_set_style_max_width(action, lv_pct(40), LV_PART_MAIN);
        if(config->on_action) lv_obj_add_event_cb(action, config->on_action, LV_EVENT_CLICKED, config->context);
    }
    nn_banner_set_status(row, config->status, config->icon);
    nn_ui_fade(row, LV_OPA_TRANSP, LV_OPA_COVER, t->motion_duration_enter, &t->motion_easing_standard, NULL);
    return row;
}
