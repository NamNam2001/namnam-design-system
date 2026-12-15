#include "nn_specimen_kit.h"
#include "nn_status_bar.h"

static void tapped(uint32_t id, void * context)
{
    (void)id;
    nn_status_bar_set_time(context, "Alarms selected");
}

void nn_specimen_status_bar(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "StatusBar");
    const nn_specimen_force_t states[] = { NN_SPECIMEN_FORCE_PRESSED, NN_SPECIMEN_FORCE_FOCUSED, NN_SPECIMEN_FORCE_DISABLED };
    const char * times[] = { "14:30 | Mon, 16 Nov", "Pressed", "Focused", "Disabled" };
    for(size_t i = 0; i < sizeof(times) / sizeof(times[0]); i++) {
        lv_obj_t * bar = nn_status_bar_create(screen);
        nn_status_bar_set_time(bar, times[i]);
        const nn_status_bar_item_t items[] = {
            { .id = 1, .icon = LV_SYMBOL_WIFI },
            { .id = 2, .icon = LV_SYMBOL_BELL, .label = "Info", .status = NN_STATUS_BAR_STATUS_INFO, .on_tap = tapped, .context = bar },
            { .id = 3, .icon = LV_SYMBOL_WARNING, .label = "Warning", .status = NN_STATUS_BAR_STATUS_WARNING, .on_tap = tapped, .context = bar },
            { .id = 4, .icon = LV_SYMBOL_WARNING, .label = "3 critical", .status = NN_STATUS_BAR_STATUS_CRITICAL, .on_tap = tapped, .context = bar },
        };
        nn_status_bar_set_items(bar, items, sizeof(items) / sizeof(items[0]));
        if(i) {
            lv_obj_t * indicators = lv_obj_get_child(bar, 1);
            for(uint32_t j = 1; j < lv_obj_get_child_count(indicators); j++)
                nn_specimen_force(lv_obj_get_child(indicators, (int32_t)j), states[i - 1]);
        }
    }
}
