#include "nn_specimen_kit.h"
#include "nn_toast.h"
#include "nn_button.h"

static const nn_toast_config_t info = {
    NN_TOAST_STATUS_INFO, LV_SYMBOL_BELL, "Info: fan schedule applied", NN_TOAST_DEFAULT_DURATION,
};
static const nn_toast_config_t error = {
    NN_TOAST_STATUS_ERROR, LV_SYMBOL_WARNING, "Error: command failed", NN_TOAST_DEFAULT_DURATION,
};

static void show(lv_event_t * event)
{
    lv_obj_t * button = lv_event_get_current_target_obj(event);
    nn_toast_show(lv_obj_get_screen(button), lv_event_get_user_data(event));
}

static void dismiss(lv_event_t * event)
{
    (void)event;
    nn_toast_dismiss();
}

static lv_obj_t * launcher(lv_obj_t * parent, const char * text)
{
    lv_obj_t * button = nn_button_create(parent);
    nn_button_set_variant(button, NN_BUTTON_VARIANT_SECONDARY);
    nn_button_set_size(button, NN_BUTTON_SIZE_SM);
    nn_button_set_text(button, text);
    return button;
}

void nn_specimen_toast(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "Toast");
    lv_obj_t * controls = nn_specimen_section(screen);
    lv_obj_set_flex_flow(controls, LV_FLEX_FLOW_ROW);
    lv_obj_add_event_cb(launcher(controls, "Show info"), show, LV_EVENT_CLICKED, (void *)&info);
    lv_obj_add_event_cb(launcher(controls, "Show error"), show, LV_EVENT_CLICKED, (void *)&error);
    lv_obj_add_event_cb(launcher(controls, "Dismiss toast"), dismiss, LV_EVENT_CLICKED, NULL);
    lv_obj_t * examples = nn_specimen_section(screen);
    lv_obj_set_width(examples, lv_pct(100));
    lv_obj_set_flex_flow(examples, LV_FLEX_FLOW_COLUMN);
    lv_obj_t * with_icons = nn_specimen_section(examples);
    lv_obj_set_flex_flow(with_icons, LV_FLEX_FLOW_ROW);
    nn_toast_create_inline(with_icons, &info);
    nn_toast_create_inline(with_icons, &error);

    lv_obj_t * without_icons = nn_specimen_section(examples);
    lv_obj_set_flex_flow(without_icons, LV_FLEX_FLOW_ROW);
    const nn_toast_config_t text_only = { NN_TOAST_STATUS_INFO, NULL, "Info: changes saved", 0 };
    nn_toast_create_inline(without_icons, &text_only);
    const nn_toast_config_t error_text = { NN_TOAST_STATUS_ERROR, NULL, "Error: device unavailable", 0 };
    nn_toast_create_inline(without_icons, &error_text);
    const nn_toast_config_t open = { NN_TOAST_STATUS_ERROR, LV_SYMBOL_WARNING, "Error: command failed", 0 };
    nn_toast_show(screen, &open);
}
