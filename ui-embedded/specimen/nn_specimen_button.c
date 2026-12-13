/**
 * Button specimen for LVGL: the embedded twin of design/specimen/button.html.
 *   Rows:     primary, secondary, ghost, danger
 *   Columns:  default, pressed, focused, disabled, loading (forced, like the web's data-state)
 *   Below:    sizes sm / md / lg, with label and icon-only
 * Values come from tokens only (AGENTS.md rule 1).
 */
#include "nn_specimen_kit.h"
#include "nn_button.h"

typedef enum {
    STATE_DEFAULT,
    STATE_PRESSED,
    STATE_FOCUSED,
    STATE_DISABLED,
    STATE_LOADING,
    STATE_COUNT,
} specimen_state_t;

static const char * const state_names[STATE_COUNT] = { "Default", "Pressed", "Focused", "Disabled", "Loading" };

typedef struct {
    nn_button_variant_t variant;
    const char * name;
    const char * label;
    const char * icon;
} specimen_row_t;

/* Same copy and icons as the web specimen; LV_SYMBOL_* stand in until the icon font exists. */
static const specimen_row_t rows[] = {
    { NN_BUTTON_VARIANT_PRIMARY, "--primary", "Turn on", LV_SYMBOL_POWER },
    { NN_BUTTON_VARIANT_SECONDARY, "--secondary", "Settings", LV_SYMBOL_SETTINGS },
    { NN_BUTTON_VARIANT_GHOST, "--ghost", "Cancel", NULL },
    { NN_BUTTON_VARIANT_DANGER, "--danger", "Shut down system", LV_SYMBOL_POWER },
};

/* ---------------------------------------------------------------- building blocks */

static lv_obj_t * button(lv_obj_t * parent, nn_button_variant_t variant, nn_button_size_t size, const char * label,
                         const char * icon)
{
    lv_obj_t * b = nn_button_create(parent);
    nn_button_set_variant(b, variant);
    nn_button_set_size(b, size);
    nn_button_set_icon(b, icon);
    nn_button_set_text(b, label);
    return b;
}

/** Forces a state for the review, like data-state on the web. */
static void force_state(lv_obj_t * b, specimen_state_t state)
{
    switch(state) {
        case STATE_PRESSED:
            nn_specimen_force(b, NN_SPECIMEN_FORCE_PRESSED);
            break;
        case STATE_FOCUSED:
            nn_specimen_force(b, NN_SPECIMEN_FORCE_FOCUSED);
            break;
        case STATE_DISABLED:
            nn_specimen_force(b, NN_SPECIMEN_FORCE_DISABLED);
            break;
        case STATE_LOADING:
            nn_button_set_loading(b, true);
            lv_group_remove_obj(b);
            break;
        case STATE_DEFAULT:
        default:
            break;
    }
}

/* ---------------------------------------------------------------- page */

static void build_state_grid(lv_obj_t * screen)
{
    /* LVGL keeps pointers to the track descriptors: they must be static. */
    static const int32_t columns[] = { LV_GRID_CONTENT, LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
                                       LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST };
    static const int32_t grid_rows[] = { LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_CONTENT,
                                         LV_GRID_CONTENT, LV_GRID_TEMPLATE_LAST };

    lv_obj_t * grid = nn_specimen_section(screen);
    lv_obj_set_width(grid, lv_pct(100));
    lv_obj_set_grid_dsc_array(grid, columns, grid_rows);

    for(int c = 0; c < STATE_COUNT; c++) {
        lv_obj_t * head = nn_specimen_text(grid, NN_SPECIMEN_TEXT_CAPTION, state_names[c]);
        lv_obj_set_grid_cell(head, LV_GRID_ALIGN_START, c + 1, 1, LV_GRID_ALIGN_END, 0, 1);
    }
    for(int r = 0; r < (int)(sizeof(rows) / sizeof(rows[0])); r++) {
        lv_obj_t * name = nn_specimen_text(grid, NN_SPECIMEN_TEXT_CAPTION, rows[r].name);
        lv_obj_set_grid_cell(name, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, r + 1, 1);
        for(int c = 0; c < STATE_COUNT; c++) {
            lv_obj_t * b = button(grid, rows[r].variant, NN_BUTTON_SIZE_MD, rows[r].label, rows[r].icon);
            /* Stretched to the cell: a label longer than the cell ends in dots (the web's ellipsis). */
            lv_obj_set_grid_cell(b, LV_GRID_ALIGN_STRETCH, c + 1, 1, LV_GRID_ALIGN_CENTER, r + 1, 1);
            force_state(b, (specimen_state_t)c);
        }
    }
}

static void build_sizes(lv_obj_t * screen)
{
    lv_obj_t * section = nn_specimen_section(screen);
    lv_obj_set_flex_flow(section, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(section, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    static const nn_button_size_t sizes[] = { NN_BUTTON_SIZE_SM, NN_BUTTON_SIZE_MD, NN_BUTTON_SIZE_LG };
    static const char * const size_names[] = { "--sm", "--md (default)", "--lg" };
    for(int i = 0; i < 3; i++) {
        lv_obj_t * column = nn_specimen_section(section);
        lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
        nn_specimen_text(column, NN_SPECIMEN_TEXT_CAPTION, size_names[i]);
        lv_obj_t * pair = nn_specimen_section(column);
        lv_obj_set_flex_flow(pair, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(pair, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        button(pair, NN_BUTTON_VARIANT_PRIMARY, sizes[i], "Turn on", LV_SYMBOL_POWER);
        button(pair, NN_BUTTON_VARIANT_SECONDARY, sizes[i], NULL, LV_SYMBOL_SETTINGS);
    }
}

void nn_specimen_button(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "Button");
    build_state_grid(screen);
    build_sizes(screen);
}
