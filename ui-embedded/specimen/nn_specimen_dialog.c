#include "nn_specimen_kit.h"
#include "nn_dialog.h"
#include "nn_button.h"

static const nn_dialog_config_t neutral = {
    .title = "Settings saved", .body = "The updated settings are ready to use.", .confirm = "OK",
};
static const nn_dialog_config_t info = {
    .status = NN_DIALOG_STATUS_INFO, .icon = LV_SYMBOL_BELL, .title = "Info: service window",
    .body = "The next service starts on Monday at 08:00.", .confirm = "OK",
};
static const nn_dialog_config_t warning = {
    .status = NN_DIALOG_STATUS_WARNING, .icon = LV_SYMBOL_WARNING, .title = "Warning: delete the schedule?",
    .body = "This removes the scheduled start and stop times. Devices keep their current settings.",
    .dismiss = "Cancel", .confirm = "Delete schedule", .destructive = true,
};
static const nn_dialog_config_t critical = {
    .status = NN_DIALOG_STATUS_CRITICAL, .icon = LV_SYMBOL_CLOSE, .title = "Critical: high temperature",
    .body = "Check the air conditioner in the equipment room.", .meta = "14:30 | Equipment room",
    .confirm = "Acknowledge",
};

static void open_example(lv_event_t * event)
{
    lv_obj_t * button = lv_event_get_current_target_obj(event);
    nn_dialog_create(lv_obj_get_screen(button), button, lv_event_get_user_data(event));
}

void nn_specimen_dialog(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "Dialog");
    nn_specimen_text(screen, NN_SPECIMEN_TEXT_CAPTION, "Choose a modal example");
    lv_obj_t * controls = nn_specimen_section(screen);
    lv_obj_set_flex_flow(controls, LV_FLEX_FLOW_ROW);
    const char * words[] = { "Notice", "Info", "Confirm", "Alarm" };
    const nn_dialog_config_t * examples[] = { &neutral, &info, &warning, &critical };
    for(size_t i = 0; i < sizeof(examples) / sizeof(examples[0]); i++) {
        lv_obj_t * button = nn_button_create(controls);
        nn_button_set_variant(button, NN_BUTTON_VARIANT_SECONDARY);
        nn_button_set_text(button, words[i]);
        lv_obj_add_event_cb(button, open_example, LV_EVENT_CLICKED, (void *)examples[i]);
    }
}

void nn_specimen_dialog_neutral(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_dialog(screen, config);
    nn_dialog_create(screen, NULL, &neutral);
}

void nn_specimen_dialog_info(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_dialog(screen, config);
    nn_dialog_create(screen, NULL, &info);
}

void nn_specimen_dialog_warning(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_dialog(screen, config);
    nn_dialog_create(screen, NULL, &warning);
}

void nn_specimen_dialog_critical(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_dialog(screen, config);
    nn_dialog_create(screen, NULL, &critical);
}
