#include "nn_status_dot.h"
#include "nn_ui.h"

static lv_style_t row_style;
static lv_style_t dot_style;
static lv_style_t wrapped_dot;
static lv_style_t label_style;
static lv_style_t inline_label;
static lv_style_t dot_tone[NN_STATUS_DOT_STATUS_COUNT];
static lv_style_t label_tone[NN_STATUS_DOT_STATUS_COUNT];
static bool ready;

static void style_begin(lv_style_t * style)
{
    if(ready) lv_style_reset(style); else lv_style_init(style);
}

static void build_styles(const nn_tokens_t * t)
{
    style_begin(&row_style);
    lv_style_set_pad_column(&row_style, t->status_dot_gap);
    style_begin(&dot_style);
    lv_style_set_width(&dot_style, nn_square_width(t, t->status_dot_size));
    lv_style_set_height(&dot_style, t->status_dot_size);
    lv_style_set_radius(&dot_style, t->radius_pill);
    lv_style_set_bg_opa(&dot_style, LV_OPA_COVER);
    style_begin(&wrapped_dot);
    const int32_t first_line_center = (t->status_dot_label_line - t->status_dot_size) / 2;
    lv_style_set_translate_y(&wrapped_dot, first_line_center);

    style_begin(&label_style);
    const lv_font_t * font = nn_ui_font(NN_FONT_TEXT, t->status_dot_label_size, t->font_weight_regular);
    int32_t top, bottom;
    nn_line_box(font, t->status_dot_label_line, &top, &bottom);
    lv_style_set_text_font(&label_style, font);
    lv_style_set_pad_top(&label_style, top);
    lv_style_set_pad_bottom(&label_style, bottom);
    lv_style_set_text_line_space(&label_style, top + bottom);
    style_begin(&inline_label);
    lv_style_set_height(&inline_label, t->status_dot_label_line);

    const uint32_t colors[] = { t->status_dot_status_ok, t->status_dot_status_warning, t->status_dot_status_critical,
                               t->status_dot_status_info, t->status_dot_status_offline };
    for(size_t i = 0; i < NN_STATUS_DOT_STATUS_COUNT; i++) {
        style_begin(&dot_tone[i]);
        style_begin(&label_tone[i]);
        const bool abnormal = i == NN_STATUS_DOT_STATUS_WARNING || i == NN_STATUS_DOT_STATUS_CRITICAL;
        lv_style_set_bg_color(&dot_tone[i], nn_color(colors[i]));
        lv_style_set_text_color(&label_tone[i], nn_color(abnormal ? colors[i] : t->status_dot_label_fg));
    }
    ready = true;
}

static void fit_label(lv_event_t * e)
{
    lv_obj_t * row = lv_event_get_current_target_obj(e);
    lv_obj_t * label = lv_obj_get_child(row, 1);
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_set_style_max_width(label, lv_obj_get_style_width(row, LV_PART_MAIN) == LV_SIZE_CONTENT
                              ? LV_COORD_MAX : LV_MAX(1, lv_obj_get_content_width(row) -
                                  nn_square_width(t, t->status_dot_size) - t->status_dot_gap), LV_PART_MAIN);
}

lv_obj_t * nn_status_dot_create(lv_obj_t * parent, nn_status_dot_layout_t layout)
{
    nn_ui_register_styles(build_styles);
    lv_obj_t * row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(row, false);
    lv_obj_set_clickable(row, false);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START,
                          layout == NN_STATUS_DOT_LAYOUT_WRAP ? LV_FLEX_ALIGN_START : LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_START);
    lv_obj_add_style(row, &row_style, LV_PART_MAIN);

    lv_obj_t * dot = lv_obj_create(row);
    lv_obj_remove_style_all(dot);
    lv_obj_set_scrollable(dot, false);
    lv_obj_set_clickable(dot, false);
    lv_obj_add_style(dot, &dot_style, LV_PART_MAIN);
    if(layout == NN_STATUS_DOT_LAYOUT_WRAP) lv_obj_add_style(dot, &wrapped_dot, LV_PART_MAIN);

    lv_obj_t * label = lv_label_create(row);
    lv_obj_remove_style_all(label);
    lv_obj_add_style(label, &label_style, LV_PART_MAIN);
    if(layout != NN_STATUS_DOT_LAYOUT_WRAP) lv_obj_add_style(label, &inline_label, LV_PART_MAIN);
    lv_label_set_long_mode(label, layout == NN_STATUS_DOT_LAYOUT_WRAP ? LV_LABEL_LONG_MODE_WRAP : LV_LABEL_LONG_MODE_DOTS);
    lv_obj_add_event_cb(row, fit_label, LV_EVENT_SIZE_CHANGED, NULL);
    lv_obj_add_event_cb(row, fit_label, LV_EVENT_STYLE_CHANGED, NULL);
    nn_status_dot_set_status(row, NN_STATUS_DOT_STATUS_OK, NULL);
    return row;
}

void nn_status_dot_set_status(lv_obj_t * row, nn_status_dot_status_t status, const char * text)
{
    const char * fallback[] = { "Normal", "Warning", "Critical", "Info", "Offline" };
    if((unsigned)status >= NN_STATUS_DOT_STATUS_COUNT) status = NN_STATUS_DOT_STATUS_OK;
    lv_obj_t * dot = lv_obj_get_child(row, 0);
    lv_obj_t * label = lv_obj_get_child(row, 1);
    for(size_t i = 0; i < NN_STATUS_DOT_STATUS_COUNT; i++) {
        lv_obj_remove_style(dot, &dot_tone[i], LV_PART_MAIN);
        lv_obj_remove_style(label, &label_tone[i], LV_PART_MAIN);
    }
    lv_obj_add_style(dot, &dot_tone[status], LV_PART_MAIN);
    lv_obj_add_style(label, &label_tone[status], LV_PART_MAIN);
    lv_label_set_text(label, text != NULL && *text != '\0' ? text : fallback[status]);
}
