/**
 * Toggle specimen for LVGL: the embedded twin of design/specimen/toggle.html.
 *   Left:   off and on x default, pressed, focused, disabled, pending (forced, like the web's data-state)
 *   Right:  desired vs reported: pick the outcome of a simulated command, then tap a toggle.
 *           The smart plug is offline, so its toggle is locked.
 * Values come from tokens only (AGENTS.md rule 1). Copy is English and ASCII until the product font exists
 * (PLAYBOOK §18 Q5): the built-in placeholder font has no Vietnamese and no typographic symbols.
 */
#include "nn_specimen_kit.h"
#include "nn_button.h"
#include "nn_toggle.h"

typedef enum {
    STATE_DEFAULT,
    STATE_PRESSED,
    STATE_FOCUSED,
    STATE_DISABLED,
    STATE_PENDING,
    STATE_COUNT,
} specimen_state_t;

static const char * const state_names[STATE_COUNT] = { "Default", "Pressed", "Focused", "Disabled", "Pending" };

/* ---------------------------------------------------------------- state matrix */

static void force_state(lv_obj_t * toggle, specimen_state_t state)
{
    switch(state) {
        case STATE_PRESSED:
            nn_specimen_force(toggle, NN_SPECIMEN_FORCE_PRESSED);
            break;
        case STATE_FOCUSED:
            nn_specimen_force(toggle, NN_SPECIMEN_FORCE_FOCUSED);
            break;
        case STATE_DISABLED:
            nn_specimen_force(toggle, NN_SPECIMEN_FORCE_DISABLED);
            break;
        case STATE_PENDING:
            nn_toggle_set_pending(toggle, true);
            lv_group_remove_obj(toggle);
            break;
        case STATE_DEFAULT:
        default:
            break;
    }
}

static void build_matrix(lv_obj_t * parent)
{
    /* LVGL keeps pointers to the track descriptors: they must be static. */
    static const int32_t columns[] = { LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_CONTENT,
                                       LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_TEMPLATE_LAST };
    static const int32_t rows[] = { LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_TEMPLATE_LAST };
    static const char * const row_names[] = { "off", "on" };

    lv_obj_t * grid = nn_specimen_section(parent);
    lv_obj_set_grid_dsc_array(grid, columns, rows);
    for(int c = 0; c < STATE_COUNT; c++) {
        lv_obj_t * head = nn_specimen_text(grid, NN_SPECIMEN_TEXT_CAPTION, state_names[c]);
        lv_obj_set_grid_cell(head, LV_GRID_ALIGN_CENTER, c + 1, 1, LV_GRID_ALIGN_END, 0, 1);
    }
    for(int r = 0; r < 2; r++) {
        lv_obj_t * name = nn_specimen_text(grid, NN_SPECIMEN_TEXT_CAPTION, row_names[r]);
        lv_obj_set_grid_cell(name, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, r + 1, 1);
        for(int c = 0; c < STATE_COUNT; c++) {
            lv_obj_t * toggle = nn_toggle_create(grid);
            nn_toggle_set_checked(toggle, r == 1);
            lv_obj_set_grid_cell(toggle, LV_GRID_ALIGN_CENTER, c + 1, 1, LV_GRID_ALIGN_CENTER, r + 1, 1);
            force_state(toggle, (specimen_state_t)c);
        }
    }
}

/* ---------------------------------------------------------------- desired vs reported demo */

#define DEVICE_COUNT 4
#define OUTCOME_COUNT 3

typedef struct demo demo_t;

typedef struct {
    demo_t * demo;
    lv_obj_t * toggle;
    lv_obj_t * subtitle;
    const char * on_text;
    const char * off_text;
} device_row_t;

struct demo {
    nn_specimen_outcome_t outcome;
    lv_obj_t * choices[OUTCOME_COUNT];
    device_row_t rows[DEVICE_COUNT];
};

typedef struct {
    const char * icon; /* LV_SYMBOL_* stand in until the icon font exists */
    const char * title;
    const char * on_text;
    const char * off_text;
    bool checked;
    bool offline;
} device_t;

/* Same devices as the web specimen. */
static const device_t devices[DEVICE_COUNT] = {
    { LV_SYMBOL_EYE_OPEN, "Ceiling light", "On", "Off", true, false },
    { LV_SYMBOL_REFRESH, "Exhaust fan", "Running", "Off", false, false },
    { LV_SYMBOL_TINT, "Air conditioner", "Cooling", "Off", true, false },
    { LV_SYMBOL_POWER, "Smart plug", "Powered", "Power cut", false, true },
};

static const char * const outcome_names[OUTCOME_COUNT] = { "Success", "Error", "Timeout" };

static void show_outcome(const demo_t * demo)
{
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        nn_button_set_variant(demo->choices[i], (int)demo->outcome == i ? NN_BUTTON_VARIANT_PRIMARY
                                                                         : NN_BUTTON_VARIANT_SECONDARY);
    }
}

static void choice_cb(lv_event_t * e)
{
    demo_t * demo = lv_event_get_user_data(e);
    lv_obj_t * pressed = lv_event_get_current_target_obj(e);
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        if(demo->choices[i] == pressed) demo->outcome = (nn_specimen_outcome_t)i;
    }
    show_outcome(demo);
}

/** The device answered: ack keeps the desired state; error or timeout reverts it and says why. */
static void command_done(nn_specimen_outcome_t outcome, void * user_data)
{
    device_row_t * row = user_data;
    bool desired = nn_toggle_get_checked(row->toggle);
    if(outcome == NN_SPECIMEN_OUTCOME_ACK) {
        lv_label_set_text(row->subtitle, desired ? row->on_text : row->off_text);
    }
    else {
        nn_toggle_set_checked(row->toggle, !desired);
        lv_label_set_text(row->subtitle, outcome == NN_SPECIMEN_OUTCOME_TIMEOUT
                                             ? "Device not responding, kept previous state"
                                             : "Command rejected, kept previous state");
    }
    nn_toggle_set_pending(row->toggle, false);
}

static void toggle_changed_cb(lv_event_t * e)
{
    device_row_t * row = lv_event_get_user_data(e);
    nn_toggle_set_pending(row->toggle, true);
    lv_label_set_text(row->subtitle, nn_toggle_get_checked(row->toggle) ? "Turning on..." : "Turning off...");
    nn_specimen_command(row->toggle, row->demo->outcome, command_done, row);
}

static void demo_deleted_cb(lv_event_t * e)
{
    lv_free(lv_event_get_user_data(e));
}

static void build_device_row(lv_obj_t * parent, device_row_t * row, const device_t * device)
{
    lv_obj_t * line = nn_specimen_section(parent);
    lv_obj_set_width(line, lv_pct(100));
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(line, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    nn_specimen_text(line, NN_SPECIMEN_TEXT_ICON, device->icon);

    lv_obj_t * words = nn_specimen_box(line);
    lv_obj_set_flex_flow(words, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(words, 1);
    lv_obj_t * title = nn_specimen_text(words, NN_SPECIMEN_TEXT_BODY, device->title);
    row->subtitle = nn_specimen_text(words, NN_SPECIMEN_TEXT_CAPTION,
                                     device->offline ? "Offline, 5 min ago" : device->checked ? device->on_text
                                                                                               : device->off_text);
    /* The longest status must not push the toggle out: one line each, ending in dots. */
    lv_obj_t * texts[] = { title, row->subtitle };
    for(int i = 0; i < 2; i++) {
        lv_obj_set_width(texts[i], lv_pct(100));
        lv_label_set_long_mode(texts[i], LV_LABEL_LONG_MODE_DOTS);
    }

    row->toggle = nn_toggle_create(line);
    row->on_text = device->on_text;
    row->off_text = device->off_text;
    nn_toggle_set_checked(row->toggle, device->checked);
    if(device->offline) lv_obj_add_state(row->toggle, LV_STATE_DISABLED);
    lv_obj_add_event_cb(row->toggle, toggle_changed_cb, LV_EVENT_VALUE_CHANGED, row);
}

static void build_demo(lv_obj_t * parent)
{
    demo_t * demo = lv_malloc_zeroed(sizeof(*demo));
    LV_ASSERT_MALLOC(demo);
    if(demo == NULL) return;
    demo->outcome = NN_SPECIMEN_OUTCOME_ACK;

    lv_obj_t * column = nn_specimen_section(parent);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(column, 1);
    lv_obj_add_event_cb(column, demo_deleted_cb, LV_EVENT_DELETE, demo);
    nn_specimen_text(column, NN_SPECIMEN_TEXT_CAPTION, "Desired vs reported: pick an outcome, then tap a toggle");

    lv_obj_t * choices = nn_specimen_section(column);
    lv_obj_set_flex_flow(choices, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(choices, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        demo->choices[i] = nn_button_create(choices);
        nn_button_set_size(demo->choices[i], NN_BUTTON_SIZE_SM);
        nn_button_set_text(demo->choices[i], outcome_names[i]);
        lv_obj_add_event_cb(demo->choices[i], choice_cb, LV_EVENT_CLICKED, demo);
    }
    show_outcome(demo);

    lv_obj_t * list = nn_specimen_box(column);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    for(int i = 0; i < DEVICE_COUNT; i++) {
        demo->rows[i].demo = demo;
        build_device_row(list, &demo->rows[i], &devices[i]);
    }

    lv_obj_t * chart = nn_specimen_text(column, NN_SPECIMEN_TEXT_CAPTION,
                                        "tap: off -> pending -> ack: on  |  error or timeout: back to off + reason  "
                                        "|  offline: locked + \"Offline\"");
    lv_obj_set_width(chart, lv_pct(100));
    lv_label_set_long_mode(chart, LV_LABEL_LONG_MODE_WRAP);
}

void nn_specimen_toggle(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "Toggle");

    lv_obj_t * body = nn_specimen_section(screen);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(body, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    build_matrix(body);
    build_demo(body);
}
