/**
 * Slider specimen for LVGL: the embedded twin of the Slider part of design/specimen/slider.html.
 *   Top:     default, pressed, focused, disabled with the normal range 40-80 (forced, like the web's data-state;
 *            no hover on touch)
 *   Middle:  three sliders to drag, each with its label and value, as the web's "Slider - interactive"
 *   Bottom:  the last command: dragging shows the value (LV_EVENT_VALUE_CHANGED), lifting the finger sends it
 *            once (LV_EVENT_READY)
 * Values come from tokens only (AGENTS.md rule 1). Copy is English and ASCII until the product font exists
 * (PLAYBOOK §18 Q5).
 */
#include "nn_specimen_kit.h"
#include "nn_slider.h"

#define STATE_COUNT 4
#define FIELD_COUNT 3
#define TEXT_MAX 48

static const char * const state_names[STATE_COUNT] = { "Default", "Pressed", "Focused", "Disabled" };

/** Room for the halo: it reaches thumb-size / 2 past the slider's ends, where a section would clip it. */
static void halo_room(lv_obj_t * box)
{
    int32_t reach = nn_ui_tokens()->slider_thumb_size / 2;
    lv_obj_set_style_pad_left(box, reach, LV_PART_MAIN);
    lv_obj_set_style_pad_right(box, reach, LV_PART_MAIN);
}

/* ---------------------------------------------------------------- state matrix */

static void build_matrix(lv_obj_t * parent)
{
    /* LVGL keeps pointers to the track descriptors: they must be static. */
    static const int32_t columns[] = { LV_GRID_CONTENT, LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
                                       LV_GRID_TEMPLATE_LAST };
    static const int32_t rows[] = { LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_TEMPLATE_LAST };
    static const nn_specimen_force_t forces[STATE_COUNT] = { NN_SPECIMEN_FORCE_PRESSED, NN_SPECIMEN_FORCE_PRESSED,
                                                             NN_SPECIMEN_FORCE_FOCUSED, NN_SPECIMEN_FORCE_DISABLED };

    lv_obj_t * grid = nn_specimen_section(parent);
    lv_obj_set_width(grid, lv_pct(100));
    halo_room(grid);
    lv_obj_set_grid_dsc_array(grid, columns, rows);
    for(int c = 0; c < STATE_COUNT; c++) {
        lv_obj_t * head = nn_specimen_text(grid, NN_SPECIMEN_TEXT_CAPTION, state_names[c]);
        lv_obj_set_grid_cell(head, LV_GRID_ALIGN_START, c + 1, 1, LV_GRID_ALIGN_END, 0, 1);
    }
    lv_obj_t * name = nn_specimen_text(grid, NN_SPECIMEN_TEXT_CAPTION, "normal 40-80");
    lv_obj_set_grid_cell(name, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, 1, 1);
    for(int c = 0; c < STATE_COUNT; c++) {
        lv_obj_t * slider = nn_slider_create(grid);
        nn_slider_set_normal_range(slider, 40, 80);
        nn_slider_set_value(slider, 62);
        lv_obj_set_grid_cell(slider, LV_GRID_ALIGN_STRETCH, c + 1, 1, LV_GRID_ALIGN_CENTER, 1, 1);
        if(c > 0) nn_specimen_force(slider, forces[c]);
    }
}

/* ---------------------------------------------------------------- interactive fields */

typedef struct demo demo_t;

typedef struct {
    const char * label;
    int32_t min;
    int32_t max;
    int32_t step;
    int32_t value;
    int32_t normal_low; /* normal_low == normal_high: no band */
    int32_t normal_high;
    const char * prefix;
    const char * suffix;
} field_spec_t;

typedef struct {
    demo_t * demo;
    const field_spec_t * spec;
    lv_obj_t * slider;
    lv_obj_t * value;
} field_t;

struct demo {
    field_t fields[FIELD_COUNT];
    lv_obj_t * last;
};

/* Same fields as the web specimen. */
static const field_spec_t field_specs[FIELD_COUNT] = {
    { "Brightness", 0, 100, 1, 70, 0, 0, "", "%" },
    { "Fan speed", 1, 5, 1, 3, 2, 4, "Level ", "" },
    { "Target humidity", 30, 80, 5, 55, 40, 60, "", "%" },
};

static void format_value(const field_t * field, char * buf, size_t size)
{
    char number[TEXT_MAX];
    nn_format_number(number, sizeof(number), nn_slider_get_value(field->slider), 0);
    lv_snprintf(buf, size, "%s%s%s", field->spec->prefix, number, field->spec->suffix);
}

static void input_cb(lv_event_t * e)
{
    field_t * field = lv_event_get_user_data(e);
    char text[TEXT_MAX];
    format_value(field, text, sizeof(text));
    lv_label_set_text(field->value, text);
}

static void commit_cb(lv_event_t * e)
{
    field_t * field = lv_event_get_user_data(e);
    char value[TEXT_MAX];
    char text[TEXT_MAX * 2];
    format_value(field, value, sizeof(value));
    lv_snprintf(text, sizeof(text), "Last command sent: %s %s", field->spec->label, value);
    lv_label_set_text(field->demo->last, text);
}

static void demo_deleted_cb(lv_event_t * e)
{
    lv_free(lv_event_get_user_data(e));
}

static void build_field(lv_obj_t * parent, field_t * field)
{
    const nn_tokens_t * t = nn_ui_tokens();
    const field_spec_t * spec = field->spec;

    lv_obj_t * column = nn_specimen_box(parent);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(column, t->space_2xs, LV_PART_MAIN);

    /* The web's .field__head: label left, value right, on one baseline. */
    lv_obj_t * head = nn_specimen_box(column);
    lv_obj_set_width(head, lv_pct(100));
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_t * label = nn_specimen_text(head, NN_SPECIMEN_TEXT_BODY, spec->label);
    lv_obj_set_style_text_font(label, nn_ui_font(NN_FONT_TEXT, t->slider_label_size, t->font_weight_regular),
                               LV_PART_MAIN);
    lv_obj_set_style_text_color(label, nn_color(t->text_secondary), LV_PART_MAIN);
    field->value = nn_specimen_text(head, NN_SPECIMEN_TEXT_BODY, "");
    lv_obj_set_style_text_font(field->value,
                               nn_ui_font(NN_FONT_TEXT, t->slider_value_size, t->font_weight_semibold), LV_PART_MAIN);

    field->slider = nn_slider_create(column);
    nn_slider_set_range(field->slider, spec->min, spec->max);
    nn_slider_set_step(field->slider, spec->step);
    nn_slider_set_value(field->slider, spec->value);
    if(spec->normal_low != spec->normal_high) nn_slider_set_normal_range(field->slider, spec->normal_low, spec->normal_high);
    lv_obj_add_event_cb(field->slider, input_cb, LV_EVENT_VALUE_CHANGED, field);
    lv_obj_add_event_cb(field->slider, commit_cb, LV_EVENT_READY, field);
    lv_obj_send_event(field->slider, LV_EVENT_VALUE_CHANGED, NULL); /* show the start value */
}

static void build_fields(lv_obj_t * parent)
{
    static const int32_t columns[] = { LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST };
    static const int32_t rows[] = { LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_TEMPLATE_LAST };

    demo_t * demo = lv_malloc_zeroed(sizeof(*demo));
    LV_ASSERT_MALLOC(demo);
    if(demo == NULL) return;

    lv_obj_t * grid = nn_specimen_section(parent);
    lv_obj_set_width(grid, lv_pct(100));
    halo_room(grid);
    lv_obj_set_grid_dsc_array(grid, columns, rows);
    lv_obj_add_event_cb(grid, demo_deleted_cb, LV_EVENT_DELETE, demo);

    for(int i = 0; i < FIELD_COUNT; i++) {
        demo->fields[i].demo = demo;
        demo->fields[i].spec = &field_specs[i];
        build_field(grid, &demo->fields[i]);
        lv_obj_t * column = lv_obj_get_child(grid, i);
        lv_obj_set_grid_cell(column, LV_GRID_ALIGN_STRETCH, i, 1, LV_GRID_ALIGN_START, 0, 1);
    }

    demo->last = nn_specimen_text(grid, NN_SPECIMEN_TEXT_CAPTION,
                                  "Drag a slider: the value follows the finger; lifting it sends one command");
    lv_obj_set_grid_cell(demo->last, LV_GRID_ALIGN_START, 0, FIELD_COUNT, LV_GRID_ALIGN_START, 1, 1);
}

void nn_specimen_slider(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "Slider");

    lv_obj_t * body = nn_specimen_box(screen);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(body, nn_ui_tokens()->space_lg, LV_PART_MAIN);
    nn_specimen_text(body, NN_SPECIMEN_TEXT_CAPTION,
                     "The thin line under the track is the normal range (ISA-101: values come with context).");
    build_matrix(body);
    build_fields(body);
}
