#include "nn_specimen_kit.h"
#include "nn_module_fixtures.h"
#include "nn_app_shell_lvgl.h"
#include "nn_button.h"
#include "nn_connection_lvgl.h"
#include "nn_list.h"
#include "nn_module_format.h"
#include "nn_status_dot.h"
#include "nn_toggle.h"

#include <stdio.h>

typedef enum {
    ALARM_HOME, ALARM_LATCHED, ALARM_QUEUE, ALARM_TOAST, ALARM_BANNER,
    SHELL_HOME, SHELL_LOST, SHELL_RECONNECTING, SHELL_OFFLINE, SHELL_ALARMS, SHELL_RECOVERED, SHELL_VI,
    SHELL_PENDING, SHELL_TIMEOUT,
} sample_t;

typedef enum {
    SIM_WARNING, SIM_CRITICAL, SIM_LATCH, SIM_QUEUE, SIM_INFO, SIM_CLEAR, SIM_RESET,
    SIM_DOWN, SIM_GRACE, SIM_OFFLINE, SIM_UP, SIM_LOCALE,
} action_t;

/* The simulator has one active specimen at a time. It deletes the previous screen before building this one. */
static struct {
    nn_alarm_condition_t storage[16];
    nn_app_shell_t shell;
    nn_shell_renderer_t renderer;
    lv_obj_t *fan;
    lv_obj_t *body;
    lv_obj_t *history;
    lv_obj_t *summary;
    lv_obj_t *reading;
    lv_obj_t *alarm_list;
    nn_model_command_t pending;
    nn_model_command_result_t result;
    nn_model_device_t device;
    uintptr_t command_serial;
    bool command_pending;
    bool has_result;
    bool alarm_only;
} demo;

static void apply(nn_shell_event_t event)
{
    nn_app_shell_dispatch(&demo.renderer, &event);
}

static void clock_text(char *text, size_t capacity, nn_model_timestamp_t at, bool vi, void *context)
{
    (void)context;
    char hm[8];
    nn_module_hm(hm, sizeof(hm), at);
    snprintf(text, capacity, "%s | %s", hm, vi ? "T2, 16/11" : "Mon, 16 Nov");
}

static lv_obj_t *column(lv_obj_t *parent)
{
    lv_obj_t *box = nn_specimen_section(parent);
    lv_obj_set_width(box, lv_pct(100));
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    return box;
}

static void update_view(nn_shell_view_t view, void *context)
{
    (void)context;
    if(demo.alarm_only) {
        lv_label_set_text_fmt(demo.summary, "Alarms: %zu | Buzzer: %s", view.alarms.count, view.alarms.buzzer ? "on" : "off");
        return;
    }
    const bool vi = demo.renderer.vi;
    if(view.connection.locked && demo.command_pending) {
        demo.command_pending = false;
        demo.has_result = true;
        demo.result = (nn_model_command_result_t){
            .type = NN_MODEL_COMMAND_RESULT_TYPE, .device_id = demo.device.id, .command_id = demo.pending.id,
            .state = NN_MODEL_COMMAND_STATE_OFFLINE, .reported = demo.device.reported,
        };
    }
    const nn_shell_device_view_t device = nn_app_shell_device_view(view.connection, &demo.device,
        demo.command_pending ? &demo.pending : NULL, demo.has_result ? &demo.result : NULL);
    nn_toggle_set_checked(demo.fan, device.power);
    nn_toggle_set_pending(demo.fan, device.has_command && device.command == NN_MODEL_COMMAND_STATE_PENDING);
    if(view.connection.locked || !demo.device.available) lv_obj_add_state(demo.fan, LV_STATE_DISABLED);
    else lv_obj_remove_state(demo.fan, LV_STATE_DISABLED);
    if(device.has_command && device.command == NN_MODEL_COMMAND_STATE_PENDING)
        lv_label_set_text(demo.summary, demo.pending.desired.power ? "Turning on..." : "Turning off...");
    else if(device.has_command && device.command == NN_MODEL_COMMAND_STATE_TIMEOUT)
        lv_label_set_text(demo.summary, "Device not responding");
    else
        lv_label_set_text(demo.summary, vi ? u8"Qu\u1EA1t th\u00F4ng gi\u00F3" : "Exhaust fan");

    const nn_model_reading_t *reading = &device.reported->reading;
    char temperature[16], humidity[16];
    nn_format_number(temperature, sizeof(temperature), (int32_t)reading->temperature, 0);
    nn_format_number(humidity, sizeof(humidity), (int32_t)reading->humidity, 0);
    lv_label_set_text_fmt(demo.reading, "%s\xC2\xB0" "C | %s%%", temperature, humidity);
    lv_obj_set_hidden(demo.body, view.screen != NN_SHELL_HOME);
    lv_obj_set_hidden(demo.history, view.screen != NN_SHELL_ALARMS);
    lv_obj_set_hidden(demo.alarm_list, view.screen == NN_SHELL_HOME);
    if(view.screen == NN_SHELL_HOME) return;
    lv_obj_clean(demo.alarm_list);
    lv_obj_t *list = nn_list_create(demo.alarm_list);
    if(view.screen != NN_SHELL_ALARMS) {
        const char *label = view.screen == NN_SHELL_DEVICES ? "Devices" : "Settings";
        nn_list_item_set_title(nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC), label);
        return;
    }
    nn_list_set_header(list, vi ? u8"C\u1EA3nh b\u00E1o" : "Alarms");
    if(view.alarms.count == 0) nn_list_item_set_title(nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC), "No alarms");
    for(size_t i = 0; i < view.alarms.count; i++) {
        const nn_alarm_condition_t *condition = &demo.shell.center.alarms[i];
        lv_obj_t *row = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC);
        nn_list_item_set_title(row, nn_module_text(condition->record.title, vi));
        nn_list_item_set_icon(row, condition->record.level == NN_MODEL_ALARM_LEVEL_CRITICAL ? LV_SYMBOL_CLOSE : LV_SYMBOL_WARNING);
        if(condition->record.has_source) nn_list_item_set_subtitle(row, nn_module_text(condition->record.source, vi));
    }
}

static void command_done(nn_specimen_outcome_t outcome, void *context)
{
    if(!demo.command_pending || (uintptr_t)context != demo.command_serial) return;
    if(outcome == NN_SPECIMEN_OUTCOME_ACK && !nn_app_shell_view(&demo.shell).connection.locked)
        demo.device.reported.controls.power = demo.pending.desired.power;
    demo.result = (nn_model_command_result_t){
        .type = NN_MODEL_COMMAND_RESULT_TYPE, .device_id = demo.device.id, .command_id = demo.pending.id,
        .state = outcome == NN_SPECIMEN_OUTCOME_ACK ? NN_MODEL_COMMAND_STATE_ACK : NN_MODEL_COMMAND_STATE_TIMEOUT,
        .reported = demo.device.reported,
    };
    demo.has_result = true;
    demo.command_pending = false;
    nn_app_shell_render(&demo.renderer, NULL);
}

static void fan_changed(lv_event_t *event)
{
    demo.pending = (nn_model_command_t){
        .id = "sim-fan", .device_id = demo.device.id, .at = demo.shell.clock,
        .desired = { .has_power = true, .power = nn_toggle_get_checked(lv_event_get_target_obj(event)) },
    };
    demo.command_pending = true;
    demo.has_result = false;
    demo.command_serial++;
    const bool dropped = demo.shell.connection.phase == NN_CONNECTION_LOST;
    nn_specimen_command(demo.fan, dropped ? NN_SPECIMEN_OUTCOME_TIMEOUT : NN_SPECIMEN_OUTCOME_ACK,
                        command_done, (void *)demo.command_serial);
    nn_app_shell_render(&demo.renderer, NULL);
}

static nn_shell_event_t leak(nn_model_timestamp_t at)
{
    return nn_demo_alarm(NN_MODEL_ALARM_KIND_RAISE, "leak", NN_MODEL_ALARM_LEVEL_CRITICAL,
        (nn_model_localized_text_t){ "Water leak", u8"R\u00F2 r\u1EC9 n\u01B0\u1EDBc" },
        (nn_model_localized_text_t){ "Plant room", u8"Ph\u00F2ng k\u1EF9 thu\u1EADt" }, at);
}

static void simulate(lv_event_t *event)
{
    const nn_model_timestamp_t at = demo.shell.clock;
    switch((action_t)(uintptr_t)lv_event_get_user_data(event)) {
        case SIM_WARNING: apply(nn_demo_humidity(at)); break;
        case SIM_CRITICAL: apply(nn_demo_temperature(at)); break;
        case SIM_LATCH:
            apply(nn_demo_temperature(at));
            apply(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", at + 60000));
            break;
        case SIM_QUEUE:
            apply(nn_demo_temperature(at));
            apply(leak(at + 60000));
            break;
        case SIM_INFO: apply(nn_demo_info(at)); break;
        case SIM_CLEAR:
            apply(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "humidity", at));
            apply(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", at));
            apply(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "leak", at));
            break;
        case SIM_RESET: {
            const nn_shell_event_t tick = nn_demo_tick(NN_DEMO_TIME);
            demo.shell.screen = NN_SHELL_HOME;
            nn_app_shell_replay(&demo.renderer, &tick, 1);
            break;
        }
        case SIM_DOWN: apply(nn_demo_link(false, at)); break;
        case SIM_GRACE: apply(nn_demo_tick(at + 5000)); break;
        case SIM_OFFLINE: apply(nn_demo_tick(at + 30000)); break;
        case SIM_UP: apply(nn_demo_link(true, at)); break;
        case SIM_LOCALE:
            demo.renderer.vi = !demo.renderer.vi;
            nn_app_shell_render(&demo.renderer, NULL);
            break;
    }
}

static void button(lv_obj_t *row, const char *text, action_t action)
{
    lv_obj_t *control = nn_button_create(row);
    nn_button_set_variant(control, NN_BUTTON_VARIANT_SECONDARY);
    nn_button_set_size(control, NN_BUTTON_SIZE_SM);
    nn_button_set_text(control, text);
    lv_obj_add_event_cb(control, simulate, LV_EVENT_CLICKED, (void *)(uintptr_t)action);
}

static lv_obj_t *toolbar(lv_obj_t *parent)
{
    lv_obj_t *row = nn_specimen_section(parent);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW_WRAP);
    return row;
}

static void start(lv_obj_t *screen, const nn_specimen_config_t *config, sample_t sample)
{
    demo.alarm_only = sample < SHELL_HOME;
    nn_app_shell_init(&demo.shell, demo.storage, sizeof(demo.storage) / sizeof(demo.storage[0]));
    demo.shell.clock = NN_DEMO_TIME;
    demo.fan = NULL;
    demo.command_pending = demo.has_result = false;
    demo.device = (nn_model_device_t){ .id = "fan", .available = true,
        .reported = { .has_controls = true, .controls = { .has_power = true, .power = true },
                      .has_reading = true, .reading = { .has_temperature = true, .temperature = 24,
                                                          .has_humidity = true, .humidity = 55 } }};
    nn_specimen_page(screen, config, demo.alarm_only ? "AlarmCenter" : NULL);
    nn_shell_slots_t slots = { .owner = screen, .clock_text = clock_text, .changed = update_view };
    if(demo.alarm_only) {
        if(sample == ALARM_HOME) {
            lv_obj_t *controls = toolbar(screen);
            button(controls, "Warning", SIM_WARNING);
            button(controls, "Critical", SIM_CRITICAL);
            button(controls, "Latch", SIM_LATCH);
            button(controls, "Queue", SIM_QUEUE);
            button(controls, "Info", SIM_INFO);
            button(controls, "Clear", SIM_CLEAR);
            button(controls, "Reset", SIM_RESET);
            button(controls, "EN / VI", SIM_LOCALE);
        }
        demo.summary = nn_specimen_text(screen, NN_SPECIMEN_TEXT_CAPTION, "");
        slots.banner_slot = column(screen);
        slots.history_slot = column(screen);
        lv_obj_set_flex_grow(slots.history_slot, 1);
        lv_obj_set_scrollable(slots.history_slot, true);
    } else {
        slots.bar_slot = nn_specimen_box(screen);
        lv_obj_set_width(slots.bar_slot, lv_pct(100));
        lv_obj_t *frame = nn_specimen_box(screen);
        lv_obj_set_width(frame, lv_pct(100));
        lv_obj_set_style_pad_column(frame, nn_ui_tokens()->space_md, LV_PART_MAIN);
        lv_obj_set_flex_flow(frame, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_grow(frame, 1);
        slots.rail_slot = nn_specimen_box(frame);
        lv_obj_set_height(slots.rail_slot, lv_pct(100));
        lv_obj_set_scrollable(slots.rail_slot, true);
        lv_obj_t *content = column(frame);
        lv_obj_set_flex_grow(content, 1);
        lv_obj_set_height(content, lv_pct(100));
        lv_obj_set_scrollable(content, true);
        slots.banner_slot = column(content);
        lv_obj_t *controls = toolbar(content);
        button(controls, "Down", SIM_DOWN);
        button(controls, "+5 s", SIM_GRACE);
        button(controls, "+30 s", SIM_OFFLINE);
        button(controls, "Up", SIM_UP);
        button(controls, "EN / VI", SIM_LOCALE);
        demo.body = column(content);
        slots.connection_dot = nn_status_dot_create(demo.body, NN_STATUS_DOT_LAYOUT_WRAP);
        demo.reading = nn_specimen_text(demo.body, NN_SPECIMEN_TEXT_CAPTION, "");
        lv_obj_t *fan_row = toolbar(demo.body);
        lv_obj_set_flex_align(fan_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        demo.summary = nn_specimen_text(fan_row, NN_SPECIMEN_TEXT_CAPTION, "Exhaust fan");
        demo.fan = nn_toggle_create(fan_row);
        lv_obj_add_event_cb(demo.fan, fan_changed, LV_EVENT_VALUE_CHANGED, NULL);
        demo.alarm_list = column(content);
        demo.history = column(content);
        slots.history_slot = demo.history;
    }
    nn_app_shell_bind(&demo.renderer, &demo.shell, &slots);
    if(sample == ALARM_LATCHED || sample == ALARM_BANNER) {
        apply(nn_demo_humidity(NN_DEMO_TIME));
        apply(nn_demo_temperature(NN_DEMO_TIME));
        const nn_model_alarm_kind_t kind = sample == ALARM_LATCHED ? NN_MODEL_ALARM_KIND_CLEAR : NN_MODEL_ALARM_KIND_ACKNOWLEDGE;
        apply(nn_demo_close(kind, "temperature", NN_DEMO_TIME + 60000));
    } else if(sample == ALARM_QUEUE) {
        apply(nn_demo_temperature(NN_DEMO_TIME));
        apply(leak(NN_DEMO_TIME + 60000));
    } else if(sample == ALARM_TOAST) {
        apply(nn_demo_info(NN_DEMO_TIME));
    } else if(sample > SHELL_HOME) {
        demo.renderer.vi = sample == SHELL_VI;
        apply(nn_demo_link(false, NN_DEMO_TIME));
        if(sample == SHELL_LOST || sample == SHELL_PENDING || sample == SHELL_TIMEOUT)
            apply(nn_demo_tick(NN_DEMO_TIME + 1000));
        else if(sample == SHELL_RECONNECTING) apply(nn_demo_tick(NN_DEMO_TIME + 5000));
        else apply(nn_demo_tick(NN_DEMO_TIME + 30000));
        if(sample == SHELL_RECOVERED) apply(nn_demo_link(true, NN_DEMO_TIME + 35000));
        if(sample == SHELL_ALARMS || sample == SHELL_RECOVERED)
            apply((nn_shell_event_t){ .kind = NN_SHELL_NAVIGATE, .data.destination = NN_SHELL_ALARMS });
        if(sample == SHELL_PENDING || sample == SHELL_TIMEOUT) {
            demo.pending = (nn_model_command_t){ .id = "sim-fan", .device_id = demo.device.id,
                .at = demo.shell.clock, .desired = { .has_power = true } };
            demo.command_pending = true;
            if(sample == SHELL_TIMEOUT) command_done(NN_SPECIMEN_OUTCOME_TIMEOUT, (void *)demo.command_serial);
            else nn_app_shell_render(&demo.renderer, NULL);
        }
    }
}

void nn_specimen_connection(lv_obj_t *screen, const nn_specimen_config_t *config)
{
    nn_specimen_page(screen, config, "ConnectionState");
    lv_obj_t *examples = column(screen);
    const nn_model_availability_event_t link = nn_demo_link(false, NN_DEMO_TIME).data.link;
    const nn_connection_t online = {0};
    const nn_connection_t lost = nn_connection_reduce(online, &link, 0);
    const nn_connection_t phases[] = { online, lost,
        nn_connection_reduce(lost, NULL, NN_DEMO_TIME + NN_CONNECTION_GRACE_MS),
        nn_connection_reduce(lost, NULL, NN_DEMO_TIME + NN_CONNECTION_OFFLINE_MS),
    };
    const char *names[] = { "Online", "Short drop", "Reconnecting", "Offline" };
    for(size_t i = 0; i < sizeof(phases) / sizeof(phases[0]); i++) {
        lv_obj_t *row = toolbar(examples);
        nn_specimen_text(row, NN_SPECIMEN_TEXT_CAPTION, names[i]);
        nn_connection_render_dot(nn_status_dot_create(row, NN_STATUS_DOT_LAYOUT_INLINE), nn_connection_view(phases[i]), false);
    }
}

#define SAMPLE(name, sample) \
    void nn_specimen_##name(lv_obj_t *screen, const nn_specimen_config_t *config) { start(screen, config, sample); }

SAMPLE(alarm_center, ALARM_HOME)
SAMPLE(alarm_latched, ALARM_LATCHED)
SAMPLE(alarm_queue, ALARM_QUEUE)
SAMPLE(alarm_toast, ALARM_TOAST)
SAMPLE(alarm_banner, ALARM_BANNER)
SAMPLE(app_shell, SHELL_HOME)
SAMPLE(app_shell_lost, SHELL_LOST)
SAMPLE(app_shell_reconnecting, SHELL_RECONNECTING)
SAMPLE(app_shell_offline, SHELL_OFFLINE)
SAMPLE(app_shell_alarms, SHELL_ALARMS)
SAMPLE(app_shell_recovered, SHELL_RECOVERED)
SAMPLE(app_shell_vi, SHELL_VI)
SAMPLE(app_shell_pending, SHELL_PENDING)
SAMPLE(app_shell_timeout, SHELL_TIMEOUT)
