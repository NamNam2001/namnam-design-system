/**
 * List specimen for LVGL: the embedded twin of design/specimen/list-item.html.
 *   Left:    an interactive row x default, pressed, focused, disabled (forced, like the web's data-state; no hover)
 *   Middle:  settings: interactive rows with values and chevrons, one disabled with the reason
 *   Right:   devices with a toggle each (the row takes no taps, the toggle does; the offline plug is locked),
 *            then the edge cases: a title and subtitle too long for the row, and an empty subtitle
 * Values come from tokens only (AGENTS.md rule 1). Copy is English and ASCII until the product font exists
 * (PLAYBOOK §18 Q5); icons are LV_SYMBOL_* stand-ins until the icon font exists.
 */
#include "nn_specimen_kit.h"
#include "nn_list.h"
#include "nn_toggle.h"

#define STATE_COUNT 4
#define NUMBER_MAX 16
#define VALUE_MAX 24

static const char * const state_names[STATE_COUNT] = { "default", "pressed", "focused", "disabled" };

typedef struct {
    const char * icon;
    const char * title;
    const char * subtitle; /* NULL: none */
    const char * value;    /* NULL: none */
    bool disabled;
} row_t;

static lv_obj_t * column_create(lv_obj_t * parent)
{
    lv_obj_t * column = nn_specimen_section(parent);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(column, 1);
    lv_obj_set_width(column, 1); /* the columns share the width (flex-grow), whatever their content */
    return column;
}

static lv_obj_t * row_create(lv_obj_t * list, nn_list_item_behavior_t behavior, const row_t * row)
{
    lv_obj_t * item = nn_list_item_create(list, behavior);
    nn_list_item_set_icon(item, row->icon);
    nn_list_item_set_title(item, row->title);
    nn_list_item_set_subtitle(item, row->subtitle);
    nn_list_item_set_value(item, row->value);
    if(row->disabled) lv_obj_add_state(item, LV_STATE_DISABLED);
    return item;
}

static void build_states(lv_obj_t * parent)
{
    static const nn_specimen_force_t forces[STATE_COUNT] = { NN_SPECIMEN_FORCE_PRESSED, NN_SPECIMEN_FORCE_PRESSED,
                                                             NN_SPECIMEN_FORCE_FOCUSED, NN_SPECIMEN_FORCE_DISABLED };
    lv_obj_t * list = nn_list_create(parent);
    nn_list_set_header(list, "Interactive x state");
    for(int s = 0; s < STATE_COUNT; s++) {
        const row_t row = { LV_SYMBOL_SETTINGS, "Operating mode", state_names[s], "Auto", false };
        lv_obj_t * item = row_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE, &row);
        if(s > 0) nn_specimen_force(item, forces[s]);
    }
}

static void build_settings(lv_obj_t * parent)
{
    static const row_t rows[] = {
        { LV_SYMBOL_WIFI, "Wi-Fi", "Office-5G", "Connected", false },
        { LV_SYMBOL_EYE_OPEN, "Screen brightness", NULL, "70%", false },
        { LV_SYMBOL_KEYBOARD, "Language", NULL, "English", false },
        { LV_SYMBOL_DOWNLOAD, "Software update", "Cannot check while offline", NULL, true },
    };
    lv_obj_t * list = nn_list_create(parent);
    nn_list_set_header(list, "Settings");
    for(size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        row_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE, &rows[i]);
    }
}

static void build_devices(lv_obj_t * parent)
{
    typedef struct {
        row_t row;
        bool checked;
        bool offline;
    } device_t;
    /* Same devices as the web specimen. */
    static const device_t devices[] = {
        { { LV_SYMBOL_EYE_OPEN, "Ceiling light", "On", NULL, false }, true, false },
        { { LV_SYMBOL_REFRESH, "Exhaust fan", "Off", NULL, false }, false, false },
        { { LV_SYMBOL_POWER, "Smart plug", "Offline, 5 min ago", NULL, false }, false, true },
    };
    lv_obj_t * list = nn_list_create(parent);
    nn_list_set_header(list, "Devices, meeting room A");
    for(size_t i = 0; i < sizeof(devices) / sizeof(devices[0]); i++) {
        lv_obj_t * item = row_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC, &devices[i].row);
        lv_obj_t * toggle = nn_toggle_create(nn_list_item_get_trailing(item));
        nn_toggle_set_checked(toggle, devices[i].checked);
        if(devices[i].offline) lv_obj_add_state(toggle, LV_STATE_DISABLED);
    }
}

static void build_edge(lv_obj_t * parent)
{
    char number[NUMBER_MAX];
    char value[VALUE_MAX];
    nn_format_number(number, sizeof(number), 245, 1);
    lv_snprintf(value, sizeof(value), "%s°C", number);
    const row_t long_row = { LV_SYMBOL_SETTINGS, "Large meeting room AC, floor 3, zone B (window side)",
                             "Cooling, fan auto, office-hours schedule", value, false };
    const row_t empty_row = { LV_SYMBOL_HOME, "Sensor", "", "-", false };
    lv_obj_t * list = nn_list_create(parent);
    row_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE, &long_row);
    row_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC, &empty_row);
}

void nn_specimen_list(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "List");

    lv_obj_t * body = nn_specimen_section(screen);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(body, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    build_states(column_create(body));
    build_settings(column_create(body));
    lv_obj_t * right = column_create(body);
    build_devices(right);
    build_edge(right);
}
