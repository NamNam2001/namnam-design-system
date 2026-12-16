#ifndef NN_MODULE_FIXTURES_H
#define NN_MODULE_FIXTURES_H

#include "nn_app_shell.h"

#define NN_DEMO_TIME UINT64_C(52200000)

static inline nn_shell_event_t nn_demo_alarm(nn_model_alarm_kind_t kind, const char *id,
                                            nn_model_alarm_level_t level, nn_model_localized_text_t title,
                                            nn_model_localized_text_t source, nn_model_timestamp_t at)
{
    return (nn_shell_event_t){ .kind = NN_SHELL_ALARM, .data.alarm = {
        .type = NN_MODEL_ALARM_EVENT_TYPE, .kind = kind, .at = at,
        .has_id = id != NULL, .id = id, .has_level = kind == NN_MODEL_ALARM_KIND_RAISE, .level = level,
        .has_title = title.en != NULL, .title = title, .has_source = source.en != NULL, .source = source,
    }};
}

static inline nn_shell_event_t nn_demo_temperature(nn_model_timestamp_t at)
{
    nn_shell_event_t event = nn_demo_alarm(NN_MODEL_ALARM_KIND_RAISE, "temperature", NN_MODEL_ALARM_LEVEL_CRITICAL,
        (nn_model_localized_text_t){ "High temperature", u8"Nhi\u1EC7t \u0111\u1ED9 cao" },
        (nn_model_localized_text_t){ "Server room", u8"Ph\u00F2ng m\u00E1y ch\u1EE7" }, at);
    event.data.alarm.has_body = true;
    event.data.alarm.body = (nn_model_localized_text_t){ "The room reached 41 degrees. Check the cooling system.",
        u8"Ph\u00F2ng \u0111\u00E3 \u0111\u1EA1t 41 \u0111\u1ED9. Ki\u1EC3m tra h\u1EC7 th\u1ED1ng l\u00E0m m\u00E1t." };
    return event;
}

static inline nn_shell_event_t nn_demo_humidity(nn_model_timestamp_t at)
{
    return nn_demo_alarm(NN_MODEL_ALARM_KIND_RAISE, "humidity", NN_MODEL_ALARM_LEVEL_WARNING,
        (nn_model_localized_text_t){ "High humidity", u8"\u0110\u1ED9 \u1EA9m cao" },
        (nn_model_localized_text_t){ "Meeting room A", u8"Ph\u00F2ng h\u1ECDp A" }, at);
}

static inline nn_shell_event_t nn_demo_info(nn_model_timestamp_t at)
{
    nn_shell_event_t event = nn_demo_alarm(NN_MODEL_ALARM_KIND_INFO, NULL, NN_MODEL_ALARM_LEVEL_WARNING,
        (nn_model_localized_text_t){ "Exhaust fan turned off by schedule", u8"Qu\u1EA1t th\u00F4ng gi\u00F3 \u0111\u00E3 t\u1EAFt theo l\u1ECBch" },
        (nn_model_localized_text_t){0}, at);
    event.data.alarm.has_icon = true;
    event.data.alarm.icon = "info";
    return event;
}

static inline nn_shell_event_t nn_demo_close(nn_model_alarm_kind_t kind, const char *id, nn_model_timestamp_t at)
{
    return nn_demo_alarm(kind, id, NN_MODEL_ALARM_LEVEL_WARNING,
                         (nn_model_localized_text_t){0}, (nn_model_localized_text_t){0}, at);
}

static inline nn_shell_event_t nn_demo_link(bool available, nn_model_timestamp_t at)
{
    return (nn_shell_event_t){ .kind = NN_SHELL_LINK, .data.link = {
        .type = NN_MODEL_AVAILABILITY_EVENT_TYPE, .available = available, .at = at,
    }};
}

static inline nn_shell_event_t nn_demo_tick(nn_model_timestamp_t at)
{
    return (nn_shell_event_t){ .kind = NN_SHELL_TICK, .data.tick = at };
}
#endif
