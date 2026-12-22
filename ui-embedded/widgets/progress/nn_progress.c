#include "nn_progress.h"
#include "nn_parts.h"

enum { ROOT, LABEL, VALUE, ERROR_TEXT, TRACK, FILL, ERROR_FILL, COUNT };
/* Three units per percent keep the indeterminate segment exactly one third of the track.
 * Its leading edge travels one extra segment so the trailing edge exits the track. */
enum {
    UNITS_PER_PERCENT = 3,
    TRACK_UNITS = 100 * UNITS_PER_PERCENT,
    SEGMENT_UNITS = TRACK_UNITS / 3,
    SWEEP_END = TRACK_UNITS + SEGMENT_UNITS
};
static lv_style_t st[COUNT];
static bool ready;
static void styles(const nn_tokens_t *t)
{
    nn_styles(st, COUNT, &ready);
    lv_style_set_pad_row(st + ROOT, t->progress_gap);
    nn_type(st + LABEL, t->progress_label_size, t->font_weight_regular, t->progress_label_line,
            t->progress_label_fg);
    nn_type(st + VALUE, t->progress_value_size, t->font_weight_regular, t->progress_value_line,
            t->progress_value_fg);
    lv_style_set_text_color(st + ERROR_TEXT, nn_color(t->progress_error_fg));
    nn_surface(st + TRACK, t->progress_track_bg, t->progress_radius);
    lv_style_set_border_width(st + TRACK, t->stroke_border);
    lv_style_set_border_color(st + TRACK, nn_color(t->progress_track_border));
    lv_style_set_height(st + TRACK, t->progress_track_height);
    nn_surface(st + FILL, t->progress_fill_bg, t->progress_radius);
    lv_style_set_bg_color(st + ERROR_FILL, nn_color(t->progress_error_bg));
}
static void sweep(void *bar, int32_t end)
{
    lv_bar_set_start_value(bar, LV_MAX(0, end - SEGMENT_UNITS), LV_ANIM_OFF);
    lv_bar_set_value(bar, LV_MIN(TRACK_UNITS, end), LV_ANIM_OFF);
}
void nn_progress_set(lv_obj_t *o, int value, const char *words, bool error)
{
    lv_obj_t *bar = lv_obj_get_child(o, 1);
    lv_obj_t *label = lv_obj_get_child(lv_obj_get_child(o, 0), 1);
    lv_obj_set_state(bar, LV_STATE_USER_1, error);
    lv_obj_set_state(label, LV_STATE_USER_1, error);
    if (words || value < 0)
        lv_label_set_text(label, words ? words : "");
    else
        lv_label_set_text_fmt(label, "%d%%", LV_MIN(100, value));
    lv_anim_delete(bar, sweep);
    lv_bar_set_start_value(bar, 0, LV_ANIM_OFF);
    lv_bar_set_value(bar, value < 0 ? SEGMENT_UNITS : UNITS_PER_PERCENT * LV_MIN(value, 100), LV_ANIM_OFF);
    if (value < 0 && !error) {
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, bar);
        lv_anim_set_exec_cb(&a, sweep);
        lv_anim_set_values(&a, 0, SWEEP_END);
        lv_anim_set_duration(&a, 2 * nn_ui_tokens()->motion_duration_spin);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&a);
    }
}
lv_obj_t *nn_progress_create(lv_obj_t *parent, const char *label, int value, const char *words, bool error)
{
    nn_ui_register_styles(styles);
    lv_obj_t *o = nn_stack(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_style(o, st + ROOT, LV_PART_MAIN);
    lv_obj_t *row = nn_stack(o, LV_FLEX_FLOW_ROW);
    lv_obj_t *title = nn_words(row, label, st + LABEL);
    lv_obj_set_flex_grow(title, 1);
    lv_label_set_long_mode(title, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_height(title, nn_ui_tokens()->progress_label_line);
    lv_obj_t *v = nn_words(row, "", st + VALUE);
    lv_obj_set_width(v, LV_SIZE_CONTENT);
    lv_obj_add_style(v, st + ERROR_TEXT, LV_STATE_USER_1);
    lv_obj_t *bar = lv_bar_create(o);
    lv_obj_remove_style_all(bar);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_add_style(bar, st + TRACK, LV_PART_MAIN);
    lv_obj_add_style(bar, st + FILL, LV_PART_INDICATOR);
    lv_obj_add_style(bar, st + ERROR_FILL, (lv_style_selector_t)LV_PART_INDICATOR | LV_STATE_USER_1);
    lv_bar_set_mode(bar, LV_BAR_MODE_RANGE);
    lv_bar_set_range(bar, 0, TRACK_UNITS);
    nn_progress_set(o, value, words, error);
    return o;
}
