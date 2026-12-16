#include "nn_specimen_kit.h"
#include "nn_banner.h"

static void viewed(lv_event_t * event)
{
    lv_label_set_text(lv_event_get_user_data(event), "Details opened");
}

void nn_specimen_banner(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "Banner");
    lv_obj_t * rows = nn_specimen_section(screen);
    lv_obj_set_width(rows, lv_pct(100));
    lv_obj_set_flex_flow(rows, LV_FLEX_FLOW_COLUMN);
    lv_obj_t * note = nn_specimen_text(screen, NN_SPECIMEN_TEXT_CAPTION, "Persistent status and optional action");
    const nn_banner_config_t banners[] = {
        { .status = NN_BANNER_STATUS_INFO, .title = "Info: service scheduled", .meta = "14:26" },
        { .status = NN_BANNER_STATUS_WARNING, .title = "Warning: replace the supply filter",
          .meta = "14:28", .action = "Details", .on_action = viewed, .context = note },
        { .status = NN_BANNER_STATUS_CRITICAL,
          .title = "Critical: the temperature remains above the limit after acknowledgment",
          .meta = "14:30", .action = "View", .on_action = viewed, .context = note },
    };
    for(size_t i = 0; i < sizeof(banners) / sizeof(banners[0]); i++) nn_banner_create(rows, &banners[i]);
}
