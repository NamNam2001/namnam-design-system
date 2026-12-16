#include "nn_module_fixtures.h"

#include <stdio.h>
#include <string.h>

#define T NN_DEMO_TIME
#define MINUTE UINT64_C(60000)

static nn_alarm_condition_t storage[8];
static nn_app_shell_t shell;
static const char *scenario;
static unsigned checks, failures;

#define EXPECT(condition) expect((condition), #condition)

static void expect(bool condition, const char *expression)
{
    checks++;
    if(!condition) {
        failures++;
        fprintf(stderr, "FAIL %s: %s\n", scenario, expression);
    }
}

static nn_alarm_change_t send(nn_shell_event_t event)
{
    return nn_app_shell_reduce(&shell, &event);
}

static nn_shell_view_t view(void)
{
    return nn_app_shell_view(&shell);
}

static void check_dialog(const char *id, size_t count)
{
    const nn_alarm_view_t v = view().alarms;
    EXPECT(v.dialog ? id && strcmp(v.dialog->record.id, id) == 0 : id == NULL);
    EXPECT(v.waiting == count && v.buzzer == (count != 0));
}

static void check_banner(const char *id, size_t count)
{
    const nn_alarm_view_t v = view().alarms;
    EXPECT(v.banner ? id && strcmp(v.banner->record.id, id) == 0 : id == NULL);
    EXPECT(v.count == count);
}

static void check_history(size_t newest, nn_alarm_log_kind_t kind, nn_model_alarm_level_t level)
{
    const nn_alarm_log_t *line = nn_alarm_center_history(&shell.center, newest);
    EXPECT(line && line->kind == kind && (kind == NN_ALARM_LOG_INFO || line->level == level));
}

static void check_connection(nn_connection_phase_t phase, bool locked, nn_model_timestamp_t since)
{
    const nn_connection_view_t v = view().connection;
    EXPECT(v.phase == phase && v.shown == locked && v.locked == locked && v.down_at == since);
}

static void alarm_opening(void)
{
    send(nn_demo_humidity(T));
    send(nn_demo_temperature(T));
    check_dialog("temperature", 1);
    check_banner("humidity", 2);
    EXPECT(view().alarms.dialog->record.at == T);
}

static void critical_lifecycle(void)
{
    check_dialog(NULL, 0);
    EXPECT(shell.center.history_count == 0);
    send(nn_demo_temperature(T));
    check_dialog("temperature", 1);
    check_banner(NULL, 1);
    EXPECT(strcmp(view().alarms.dialog->record.source.en, "Server room") == 0);
    check_history(0, NN_ALARM_LOG_RAISED, NN_MODEL_ALARM_LEVEL_CRITICAL);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "temperature", T + MINUTE));
    check_dialog(NULL, 0);
    check_banner("temperature", 1);
    EXPECT(view().alarms.banner->acked_at == T + MINUTE);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", T + 2 * MINUTE));
    check_banner(NULL, 0);
    check_history(0, NN_ALARM_LOG_CLEARED, NN_MODEL_ALARM_LEVEL_CRITICAL);
    check_history(1, NN_ALARM_LOG_ACKNOWLEDGED, NN_MODEL_ALARM_LEVEL_CRITICAL);
    check_history(2, NN_ALARM_LOG_RAISED, NN_MODEL_ALARM_LEVEL_CRITICAL);
}

static void latching(void)
{
    send(nn_demo_temperature(T));
    send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", T + MINUTE));
    check_dialog("temperature", 1);
    EXPECT(!view().alarms.dialog->active && view().alarms.dialog->cleared_at == T + MINUTE);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "temperature", T + 2 * MINUTE));
    check_dialog(NULL, 0);
    check_banner(NULL, 0);
}

static void queue(void)
{
    send(nn_demo_temperature(T));
    send(nn_demo_alarm(NN_MODEL_ALARM_KIND_RAISE, "leak", NN_MODEL_ALARM_LEVEL_CRITICAL,
         (nn_model_localized_text_t){ "Water leak", NULL }, (nn_model_localized_text_t){ "Plant room", NULL }, T + MINUTE));
    check_dialog("temperature", 2);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "temperature", T + 2 * MINUTE));
    check_dialog("leak", 1);
    check_banner("temperature", 2);
    EXPECT(strcmp(view().alarms.dialog->record.source.en, "Plant room") == 0);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "leak", T + 3 * MINUTE));
    check_dialog(NULL, 0);
    check_banner("leak", 2);
}

static void warnings(void)
{
    send(nn_demo_humidity(T));
    send(nn_demo_alarm(NN_MODEL_ALARM_KIND_RAISE, "filter", NN_MODEL_ALARM_LEVEL_WARNING,
         (nn_model_localized_text_t){ "Filter needs cleaning", NULL },
         (nn_model_localized_text_t){ "Air handling unit 2", NULL }, T + MINUTE));
    check_dialog(NULL, 0);
    check_banner("filter", 2);
    EXPECT(view().alarms.banner->record.at == T + MINUTE);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "filter", T + 2 * MINUTE));
    check_banner("humidity", 1);
    send(nn_demo_temperature(T + 3 * MINUTE));
    send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "temperature", T + 4 * MINUTE));
    check_banner("temperature", 2);
}

static void reraise(void)
{
    send(nn_demo_humidity(T));
    send(nn_demo_humidity(T + MINUTE));
    check_banner("humidity", 1);
    EXPECT(shell.center.history_count == 1);
    EXPECT(view().alarms.banner->record.at == T);
    send(nn_demo_temperature(T));
    send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", T + MINUTE));
    nn_shell_event_t refreshed = nn_demo_temperature(T + 2 * MINUTE);
    refreshed.data.alarm.title.en = "Temperature remains high";
    send(refreshed);
    check_dialog("temperature", 1);
    EXPECT(view().alarms.dialog->active && strcmp(view().alarms.dialog->record.title.en, refreshed.data.alarm.title.en) == 0);
    EXPECT(send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "unknown", T)) == NN_ALARM_UNCHANGED);
    EXPECT(send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "humidity", T)) == NN_ALARM_UNCHANGED);
    check_history(0, NN_ALARM_LOG_RAISED, NN_MODEL_ALARM_LEVEL_CRITICAL);
}

static void info(void)
{
    nn_shell_event_t event = nn_demo_info(T);
    send(event);
    EXPECT(nn_alarm_center_show_toast(view().alarms, &event.data.alarm));
    check_history(0, NN_ALARM_LOG_INFO, NN_MODEL_ALARM_LEVEL_WARNING);
    send(nn_demo_temperature(T));
    send(event);
    EXPECT(!nn_alarm_center_show_toast(view().alarms, &event.data.alarm));
    check_history(0, NN_ALARM_LOG_INFO, NN_MODEL_ALARM_LEVEL_WARNING);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "temperature", T + MINUTE));
    EXPECT(nn_alarm_center_show_toast(view().alarms, &event.data.alarm));
    EXPECT(!nn_alarm_center_show_toast(view().alarms, NULL));
    for(unsigned i = 0; i < NN_ALARM_HISTORY_CAPACITY + 2; i++) send(nn_demo_info(T + i));
    EXPECT(shell.center.history_count == NN_ALARM_HISTORY_CAPACITY);
    EXPECT(nn_alarm_center_history(&shell.center, NN_ALARM_HISTORY_CAPACITY - 1)->at == T + 2);
}

static void alarm_locale(void)
{
    send(nn_demo_temperature(T));
    send(nn_demo_humidity(T));
    check_dialog("temperature", 1);
    check_banner("humidity", 2);
    EXPECT(strcmp(view().alarms.dialog->record.title.vi, view().alarms.dialog->record.title.en) != 0);
    EXPECT(strcmp(view().alarms.banner->record.title.vi, view().alarms.banner->record.title.en) != 0);
    EXPECT(shell.center.history_count == 2 && nn_alarm_center_history(&shell.center, 0)->title.vi != NULL);
}

static const nn_model_device_t fan = {
    .id = "fan", .available = true,
    .reported = { .has_controls = true, .controls = { .has_power = true, .power = true },
                  .has_reading = true, .reading = { .has_temperature = true, .temperature = 24,
                                                      .has_humidity = true, .humidity = 55 } },
};

static nn_shell_device_view_t device(void)
{
    return nn_app_shell_device_view(view().connection, &fan, NULL, NULL);
}

static void shell_opening(void)
{
    check_connection(NN_CONNECTION_ONLINE, false, 0);
    check_banner(NULL, 0);
    EXPECT(view().screen == NN_SHELL_HOME && !device().locked && device().power);
}

static void blip(void)
{
    send(nn_demo_link(false, T));
    send(nn_demo_tick(T + 1000));
    check_connection(NN_CONNECTION_LOST, false, T);
    EXPECT(!device().locked);
    send(nn_demo_link(true, T + 2000));
    check_connection(NN_CONNECTION_ONLINE, false, 0);
    EXPECT(shell.center.history_count == 0);
}

static void reconnecting(void)
{
    send(nn_demo_link(false, T));
    send(nn_demo_tick(T + 5000));
    check_connection(NN_CONNECTION_RECONNECTING, true, T);
    check_banner(NULL, 0);
    EXPECT(device().locked && device().reported->reading.temperature == 24 && device().reported->reading.humidity == 55);
}

static void offline(void)
{
    reconnecting();
    send(nn_demo_tick(T + 35000));
    check_connection(NN_CONNECTION_OFFLINE, true, T);
    check_banner(NN_APP_CONNECTION_ALARM_ID, 1);
    check_dialog(NULL, 0);
    EXPECT(view().alarms.highest == NN_MODEL_ALARM_LEVEL_WARNING && view().alarms.banner->record.at == T + 30000);
    EXPECT(strcmp(view().alarms.banner->record.title.en, "Panel offline: controls are locked") == 0);
    check_history(0, NN_ALARM_LOG_RAISED, NN_MODEL_ALARM_LEVEL_WARNING);
}

static void back_online(void)
{
    offline();
    send(nn_demo_link(true, T + 40000));
    check_connection(NN_CONNECTION_ONLINE, false, 0);
    check_banner(NULL, 0);
    EXPECT(!device().locked);
    check_history(0, NN_ALARM_LOG_CLEARED, NN_MODEL_ALARM_LEVEL_WARNING);
    check_history(1, NN_ALARM_LOG_RAISED, NN_MODEL_ALARM_LEVEL_WARNING);
}

static void repeated_drops(void)
{
    send(nn_demo_link(false, T));
    send(nn_demo_tick(T + 5000));
    send(nn_demo_link(false, T + 5000));
    send(nn_demo_tick(T + 30000));
    check_connection(NN_CONNECTION_OFFLINE, true, T);
    EXPECT(shell.center.history_count == 1);
}

static void alarm_count(void)
{
    send(nn_demo_temperature(T));
    check_dialog("temperature", 1);
    EXPECT(view().alarms.count == 1 && view().alarms.highest == NN_MODEL_ALARM_LEVEL_CRITICAL);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "temperature", T + MINUTE));
    send(nn_demo_humidity(T + MINUTE));
    check_banner("temperature", 2);
    EXPECT(view().alarms.highest == NN_MODEL_ALARM_LEVEL_CRITICAL);
    send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", T + 2 * MINUTE));
    check_banner("humidity", 1);
    EXPECT(view().alarms.highest == NN_MODEL_ALARM_LEVEL_WARNING);
}

static void command_while_lost(void)
{
    send(nn_demo_link(false, T));
    const nn_model_command_t pending = { .id = "command", .device_id = "fan", .at = T, .desired = { .has_power = true } };
    nn_shell_device_view_t device_view = nn_app_shell_device_view(view().connection, &fan, &pending, NULL);
    EXPECT(device_view.has_command && device_view.command == NN_MODEL_COMMAND_STATE_PENDING && !device_view.power);
    const nn_model_command_result_t result = {
        .type = NN_MODEL_COMMAND_RESULT_TYPE, .command_id = "command", .device_id = "fan", .at = T + 2700,
        .state = NN_MODEL_COMMAND_STATE_TIMEOUT, .reported = fan.reported,
    };
    device_view = nn_app_shell_device_view(view().connection, &fan, &pending, &result);
    EXPECT(device_view.command == NN_MODEL_COMMAND_STATE_TIMEOUT && device_view.power && !device_view.locked);
}

static void navigate_to(nn_shell_destination_t to)
{
    send((nn_shell_event_t){ .kind = NN_SHELL_NAVIGATE, .data.destination = to });
    EXPECT(view().screen == to);
}

static void nav_rail(void)
{
    EXPECT(NN_SHELL_DESTINATIONS == 4 && view().screen == NN_SHELL_HOME && view().alarms.count == 0);
    send(nn_demo_humidity(T));
    EXPECT(view().alarms.count == 1 && view().alarms.highest == NN_MODEL_ALARM_LEVEL_WARNING);
    send(nn_demo_temperature(T));
    send(nn_demo_close(NN_MODEL_ALARM_KIND_ACKNOWLEDGE, "temperature", T + MINUTE));
    EXPECT(view().alarms.count == 2 && view().alarms.highest == NN_MODEL_ALARM_LEVEL_CRITICAL);
    navigate_to(NN_SHELL_ALARMS);
    navigate_to(NN_SHELL_HOME);
    send(nn_demo_link(false, T + MINUTE));
    send(nn_demo_tick(T + MINUTE + 30000));
    EXPECT(view().alarms.count == 3 && view().connection.locked);
    navigate_to(NN_SHELL_ALARMS);
    navigate_to(NN_SHELL_SETTINGS);
    send(nn_demo_link(true, T + 2 * MINUTE));
    send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", T + 2 * MINUTE));
    send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "humidity", T + 2 * MINUTE));
    navigate_to(NN_SHELL_ALARMS);
    EXPECT(view().alarms.count == 0);
}

static void shell_locale(void)
{
    send(nn_demo_link(false, T));
    send(nn_demo_tick(T + 30000));
    check_connection(NN_CONNECTION_OFFLINE, true, T);
    EXPECT(view().alarms.banner->record.title.vi != NULL);
    EXPECT(strcmp(view().alarms.banner->record.title.vi, view().alarms.banner->record.title.en) != 0);
}

static void connection_boundaries(void)
{
    nn_shell_event_t link = nn_demo_link(false, T);
    link.data.link.has_device_id = true;
    link.data.link.device_id = "fan";
    send(link);
    check_connection(NN_CONNECTION_ONLINE, false, 0);
    send(nn_demo_link(false, T));
    send(nn_demo_tick(T - 1));
    check_connection(NN_CONNECTION_LOST, false, T);
    send(nn_demo_tick(T + 2999));
    check_connection(NN_CONNECTION_LOST, false, T);
    send(nn_demo_tick(T + 3000));
    check_connection(NN_CONNECTION_RECONNECTING, true, T);
    send(nn_demo_tick(T + 29999));
    check_connection(NN_CONNECTION_RECONNECTING, true, T);
    send(nn_demo_link(true, T + 29999));
    check_connection(NN_CONNECTION_ONLINE, false, 0);
    send(nn_demo_link(false, T));
    send(nn_demo_tick(T + 30000));
    send(nn_demo_tick(T + 60000));
    check_connection(NN_CONNECTION_OFFLINE, true, T);
    EXPECT(shell.center.history_count == 1);
}

static void full_storage_keeps_latch(void)
{
    nn_app_shell_init(&shell, storage, 2);
    send(nn_demo_temperature(T));
    send(nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", T));
    EXPECT(send(nn_demo_humidity(T)) == NN_ALARM_FULL);
    send(nn_demo_link(false, T));
    send(nn_demo_tick(T + 30000));
    check_dialog("temperature", 1);
    check_banner(NN_APP_CONNECTION_ALARM_ID, 2);
}

typedef struct {
    const char *name;
    void (*run)(void);
} scenario_t;

static const scenario_t alarm_center_scenarios[] = {
    { "opening", alarm_opening },
    { "critical lifecycle", critical_lifecycle },
    { "latching", latching },
    { "queue", queue },
    { "warnings", warnings },
    { "re-raise", reraise },
    { "info", info },
    { "locale switch", alarm_locale },
};

static const scenario_t app_shell_scenarios[] = {
    { "opening", shell_opening },
    { "blip", blip },
    { "reconnecting", reconnecting },
    { "offline", offline },
    { "back online", back_online },
    { "repeated drops", repeated_drops },
    { "alarm count", alarm_count },
    { "command while lost", command_while_lost },
    { "nav rail", nav_rail },
    { "locale switch", shell_locale },
};

static const scenario_t connection_scenarios[] = {
    { "connection boundaries", connection_boundaries },
    { "full storage keeps latch", full_storage_keeps_latch },
};

static void run(const char *suite, const scenario_t *scenarios, size_t count, bool list)
{
    for(size_t i = 0; i < count; i++) {
        if(list) printf("%s\t%s\n", suite, scenarios[i].name);
        else {
            scenario = scenarios[i].name;
            nn_app_shell_init(&shell, storage, sizeof(storage) / sizeof(storage[0]));
            scenarios[i].run();
        }
    }
}

int main(int argc, char **argv)
{
    const bool list = argc == 2 && strcmp(argv[1], "--list") == 0;
    run("alarm-center", alarm_center_scenarios, sizeof(alarm_center_scenarios) / sizeof(alarm_center_scenarios[0]), list);
    run("app-shell", app_shell_scenarios, sizeof(app_shell_scenarios) / sizeof(app_shell_scenarios[0]), list);
    run("connection", connection_scenarios, sizeof(connection_scenarios) / sizeof(connection_scenarios[0]), list);
    if(!list) printf("%s  modules: %u scenario checks, %u failed\n", failures ? "FAIL" : "ok", checks, failures);
    return failures ? 1 : 0;
}
