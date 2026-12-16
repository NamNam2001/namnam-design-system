#include "nn_specimen_kit.h"
#include "nn_nav_rail.h"

static void selected(lv_obj_t * rail, uint32_t id, bool reselected, void * context)
{
    (void)reselected;
    (void)context;
    nn_nav_rail_set_current(rail, id);
}

void nn_specimen_nav_rail(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "NavRail");
    lv_obj_t * matrix = nn_specimen_section(screen);
    lv_obj_set_flex_flow(matrix, LV_FLEX_FLOW_ROW);
    const char * names[] = { "Default", "Pressed", "Focused", "Disabled" };
    const nn_specimen_force_t states[] = { NN_SPECIMEN_FORCE_PRESSED, NN_SPECIMEN_FORCE_FOCUSED, NN_SPECIMEN_FORCE_DISABLED };
    for(size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        lv_obj_t * column = nn_specimen_section(matrix);
        lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
        nn_specimen_text(column, NN_SPECIMEN_TEXT_CAPTION, names[i]);
        lv_obj_t * rail = nn_nav_rail_create(column, selected, NULL);
        lv_obj_t * home = nn_nav_rail_add(rail, 1, LV_SYMBOL_HOME, "Home");
        lv_obj_t * alarms = nn_nav_rail_add(rail, 2, LV_SYMBOL_BELL, "Alarms");
        nn_nav_rail_add(rail, 3, LV_SYMBOL_LIST, "Devices");
        nn_nav_rail_set_current(rail, 1);
        nn_nav_rail_set_badge(rail, 2, i ? 3 : 12, i ? NN_BADGE_TONE_NEUTRAL : NN_BADGE_TONE_CRITICAL);
        if(i) {
            nn_specimen_force(home, states[i - 1]);
            nn_specimen_force(alarms, states[i - 1]);
        }
    }
}
