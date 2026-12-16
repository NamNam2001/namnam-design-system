#include "nn_specimen_kit.h"
#include "nn_status_dot.h"

void nn_specimen_status_dot(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "StatusDot");
    lv_obj_t * matrix = nn_specimen_section(screen);
    lv_obj_set_width(matrix, lv_pct(100));
    lv_obj_set_flex_flow(matrix, LV_FLEX_FLOW_ROW);
    const char * descriptions[] = { "Normal", "Warning", "Critical", "Info", "Offline" };
    const nn_status_dot_layout_t layouts[] = { NN_STATUS_DOT_LAYOUT_INLINE, NN_STATUS_DOT_LAYOUT_WRAP };
    for(size_t layout = 0; layout < sizeof(layouts) / sizeof(layouts[0]); layout++) {
        lv_obj_t * column = nn_specimen_section(matrix);
        lv_obj_set_flex_grow(column, 1);
        lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
        nn_specimen_text(column, NN_SPECIMEN_TEXT_CAPTION, layout ? "Wrap" : "One line");
        for(unsigned i = 0; i < NN_STATUS_DOT_STATUS_COUNT; i++) {
            lv_obj_t * dot = nn_status_dot_create(column, layouts[layout]);
            lv_obj_set_width(dot, lv_pct(100));
            nn_status_dot_set_status(dot, (nn_status_dot_status_t)i, descriptions[i]);
        }
        lv_obj_t * dot = nn_status_dot_create(column, layouts[layout]);
        lv_obj_set_width(dot, lv_pct(100));
        nn_status_dot_set_status(dot, NN_STATUS_DOT_STATUS_WARNING,
                                 "Supply filter needs cleaning before the next scheduled service to keep airflow within range");
    }
}
