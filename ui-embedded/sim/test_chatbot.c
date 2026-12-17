#include "nn_chatbot.h"
#include <stdio.h>
#include <string.h>

#define CHECK(test)                                                                                               \
    do {                                                                                                          \
        checks++;                                                                                                 \
        if (!(test)) {                                                                                            \
            fprintf(stderr, "FAIL chatbot line %d: %s\n", __LINE__, #test);                                       \
            return 1;                                                                                             \
        }                                                                                                         \
    } while (0)
#define SEND(...) nn_chat_reduce(&s, &(nn_chat_event_t){__VA_ARGS__}, now)

static int test_wmo(void)
{
    static const struct {
        int16_t code;
        bool is_day;
        nn_chat_sky_t sky;
    } cases[] = {
        {0, true, NN_CHAT_CLEAR}, {1, true, NN_CHAT_CLEAR},
        {2, true, NN_CHAT_PARTLY},
        {3, true, NN_CHAT_CLOUD},
        {45, true, NN_CHAT_FOG}, {48, true, NN_CHAT_FOG},
        {51, true, NN_CHAT_RAIN}, {53, true, NN_CHAT_RAIN}, {55, true, NN_CHAT_RAIN}, {56, true, NN_CHAT_RAIN},
        {57, true, NN_CHAT_RAIN}, {61, true, NN_CHAT_RAIN}, {63, true, NN_CHAT_RAIN}, {66, true, NN_CHAT_RAIN},
        {80, true, NN_CHAT_RAIN}, {81, true, NN_CHAT_RAIN},
        {65, true, NN_CHAT_HEAVY_RAIN}, {67, true, NN_CHAT_HEAVY_RAIN}, {82, true, NN_CHAT_HEAVY_RAIN},
        {71, true, NN_CHAT_SNOW}, {73, true, NN_CHAT_SNOW}, {75, true, NN_CHAT_SNOW},
        {77, true, NN_CHAT_SNOW}, {85, true, NN_CHAT_SNOW}, {86, true, NN_CHAT_SNOW},
        {95, true, NN_CHAT_STORM}, {96, true, NN_CHAT_STORM}, {97, true, NN_CHAT_STORM}, {99, true, NN_CHAT_STORM},
        {-1, true, NN_CHAT_UNKNOWN}, {4, true, NN_CHAT_UNKNOWN}, {100, true, NN_CHAT_UNKNOWN},
        {0, false, NN_CHAT_CLEAR_NIGHT}, {1, false, NN_CHAT_CLEAR_NIGHT},
    };
    nn_chatbot_t model;
    nn_chat_init(&model, false, 0, 0);
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        const nn_chat_event_t event = {
            .kind = NN_CHAT_WEATHER,
            .data.weather = {.state = NN_CHAT_FRESH, .has_wmo = true,
                             .wmo_code = cases[i].code, .is_day = cases[i].is_day},
        };
        nn_chat_reduce(&model, &event, 0);
        if (model.weather.sky != cases[i].sky) {
            fprintf(stderr, "WMO code %d (is_day=%d): expected sky %d, got %d\n",
                    cases[i].code, cases[i].is_day, (int)cases[i].sky, (int)model.weather.sky);
            return 1;
        }
    }
    printf("ok   Home weather: %zu WMO projection checks\n", sizeof cases / sizeof cases[0]);
    return 0;
}

int main(void)
{
    if (test_wmo()) return 1;
    int checks = 0;
    char text[NN_CHAT_BYTES + 1] = "previous";
    nn_chat_text(text, NULL);
    CHECK(text[0] == 0);
    nn_chatbot_t s;
    uint32_t now = UINT32_MAX - 20;
    nn_chat_init(&s, false, 100, 10);
    SEND(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Lab", "Lab"});
    SEND(NN_CHAT_NAV, .data.route = NN_CHAT_CHAT);
    CHECK(!nn_chat_active(&s));
    now += 90;
    SEND(NN_CHAT_ACTIVITY);
    now += 90;
    SEND(NN_CHAT_TICK);
    CHECK(s.route == NN_CHAT_CHAT);
    now += 11;
    SEND(NN_CHAT_TICK);
    CHECK(s.route == NN_CHAT_HOME);
    SEND(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_CONNECTING});
    CHECK(!SEND(NN_CHAT_INTERRUPT).id);
    SEND(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_LISTENING});
    SEND(NN_CHAT_MESSAGE, .data.message = {1, 1, 1, 1, false, false, "hello"});
    SEND(NN_CHAT_MESSAGE, .data.message = {1, 1, 1, 2, false, true, "A\xCC\x82\xCC\x81\xF0\x9F\x8E\x89"});
    SEND(NN_CHAT_MESSAGE, .data.message = {1, 1, 1, 3, false, true, "late"});
    CHECK(s.count == 1 && !strcmp(s.lines[0].text, "\xE1\xBA\xA4?"));
    SEND(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_THINKING});
    SEND(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_SPEAKING});
    SEND(NN_CHAT_MESSAGE, .data.message = {1, 1, 2, 1, true, false, "hello"});
    nn_chat_request_t r = SEND(NN_CHAT_INTERRUPT);
    CHECK(r.id && r.turn == 1 && !SEND(NN_CHAT_INTERRUPT).id);
    SEND(NN_CHAT_RESULT, .data.result = {r.id + 1, true});
    SEND(NN_CHAT_NAV, .data.route = NN_CHAT_SETTINGS);
    CHECK(s.route == NN_CHAT_CHAT && s.pending[NN_CHAT_STOP].id == r.id);
    now += 20;
    SEND(NN_CHAT_TICK);
    CHECK(s.stop_error && s.voice == NN_CHAT_SPEAKING);
    r = SEND(NN_CHAT_INTERRUPT);
    SEND(NN_CHAT_RESULT, .data.result = {r.id, false});
    CHECK(s.stop_error);
    r = SEND(NN_CHAT_INTERRUPT);
    SEND(NN_CHAT_RESULT, .data.result = {r.id, true});
    SEND(NN_CHAT_MESSAGE, .data.message = {1, 1, 2, 2, true, true, "late"});
    SEND(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_SPEAKING});
    CHECK(s.voice == NN_CHAT_IDLE && s.lines[1].incomplete);
    SEND(NN_CHAT_PHASE, .data.phase = {2, 1, NN_CHAT_LISTENING});
    for (unsigned i = 1; i <= 20; i++)
        SEND(NN_CHAT_MESSAGE, .data.message = {2, 1, i, 1, false, false, "test"});
    CHECK(s.count == NN_CHAT_LINES && s.lines[0].id == 9);
    SEND(NN_CHAT_NETWORK, .data.network = {NN_CHAT_OFFLINE, false, NULL, "Lab"});
    CHECK(!nn_chat_locked(&s) && s.lines[11].incomplete);
    SEND(NN_CHAT_NAV, .data.route = NN_CHAT_SETTINGS);
    SEND(NN_CHAT_REPORT, .data.preference = {NN_CHAT_VOLUME, 40, 0, 100, 5});
    r = SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_VOLUME, 55});
    CHECK(r.id && s.volume == 40 && !SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_VOLUME, 75}).id);
    SEND(NN_CHAT_REPORT, .data.preference = {NN_CHAT_VOLUME, 45});
    now += 11;
    SEND(NN_CHAT_TICK);
    CHECK(s.save_error && s.volume == 45);
    nn_chat_request_t newer = SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_VOLUME, 75});
    SEND(NN_CHAT_RESULT, .data.result = {r.id, true, 55});
    CHECK(s.pending[0].id == newer.id);
    SEND(NN_CHAT_RESULT, .data.result = {newer.id, true, 75});
    CHECK(s.volume == 75);
    SEND(NN_CHAT_REPORT, .data.preference = {NN_CHAT_LANGUAGE, 0});
    r = SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_LANGUAGE, 1});
    CHECK(!s.vi && r.id);
    SEND(NN_CHAT_RESULT, .data.result = {r.id, true, 1});
    CHECK(s.vi);
    SEND(NN_CHAT_ASK);
    SEND(NN_CHAT_OPERATION, .data.operation = NN_CHAT_ACTIVATING);
    CHECK(!s.confirm && !SEND(NN_CHAT_CONFIRM).id);
    SEND(NN_CHAT_OPERATION, .data.operation = NN_CHAT_NORMAL);
    SEND(NN_CHAT_ASK);
    SEND(NN_CHAT_DECLINE);
    CHECK(s.route == NN_CHAT_SETTINGS);
    SEND(NN_CHAT_ASK);
    r = SEND(NN_CHAT_CONFIRM);
    CHECK(r.id && r.kind == NN_CHAT_SCAN && s.route == NN_CHAT_SETUP);
    nn_chat_network_t nets[] = {{"Lab", 4, true}, {"Guest", 2, false}};
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = r.id, .phase = NN_CHAT_NETWORKS, .count = 1});
    CHECK(s.setup.phase == NN_CHAT_SCANNING && !SEND(NN_CHAT_REFRESH).id);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = r.id, .phase = NN_CHAT_NETWORKS, .networks = nets, .count = 2});
    nets[0].ssid[0] = 'X';
    CHECK(!strcmp(s.setup.networks[0].ssid, "Lab"));
    CHECK(!SEND(NN_CHAT_PICK, .data.index = 2).id && s.setup.editor == NN_CHAT_LIST);
    SEND(NN_CHAT_ADVANCED);
    newer = SEND(NN_CHAT_SUBMIT, .data.text = "wss://example.org/api");
    CHECK(newer.kind == NN_CHAT_SET_SERVER_URL && !strcmp(newer.data.server_url, "wss://example.org/api"));
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = r.id, .phase = NN_CHAT_URL_SAVED, .server_url = "late"});
    CHECK(!*s.server_url && s.setup.phase == NN_CHAT_URL_PENDING);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_URL_SAVED, .server_url = newer.data.server_url});
    CHECK(!strcmp(s.server_url, newer.data.server_url));
    newer = SEND(NN_CHAT_PICK, .data.index = 1);
    CHECK(newer.kind == NN_CHAT_CONNECT && !*newer.data.connect.password && !strcmp(newer.data.connect.ssid, "Guest"));
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_FAILURE, .reason = NN_CHAT_TIMEOUT});
    r = SEND(NN_CHAT_AGAIN);
    CHECK(r.id != newer.id && r.kind == NN_CHAT_CONNECT && !*r.data.connect.password);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = r.id, .phase = NN_CHAT_FAILURE});
    newer = SEND(NN_CHAT_NAV, .data.route = NN_CHAT_SETTINGS);
    CHECK(newer.kind == NN_CHAT_CANCEL && newer.id != r.id && s.setup.phase == NN_CHAT_TEARDOWN);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = r.id, .phase = NN_CHAT_CANCELED});
    CHECK(s.route == NN_CHAT_SETUP);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_CANCELED});
    CHECK(s.route == NN_CHAT_SETTINGS);

    r = SEND(NN_CHAT_FIRST);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = r.id, .phase = NN_CHAT_FAILURE, .reason = NN_CHAT_TIMEOUT});
    CHECK(!SEND(NN_CHAT_BACK).id);
    newer = SEND(NN_CHAT_AGAIN);
    CHECK(newer.id > r.id && newer.kind == NN_CHAT_SCAN);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_NETWORKS});
    SEND(NN_CHAT_OTHER);
    CHECK(!SEND(NN_CHAT_SUBMIT, .data.text = "123456789012345678901234567890123").id);
    CHECK(s.setup.editor == NN_CHAT_HIDDEN);
    SEND(NN_CHAT_SUBMIT, .data.text = "Lab");
    CHECK(s.setup.editor == NN_CHAT_SECRET);
    r = SEND(NN_CHAT_SUBMIT, .data.text = "example1");
    CHECK(r.kind == NN_CHAT_CONNECT && !strcmp(r.data.connect.ssid, "Lab") && !strcmp(r.data.connect.password, "example1"));
    CHECK(!SEND(NN_CHAT_BACK).id && !SEND(NN_CHAT_SUBMIT, .data.text = "duplicate").id);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = r.id, .phase = NN_CHAT_FAILURE, .reason = NN_CHAT_PASSWORD});
    SEND(NN_CHAT_AGAIN);
    CHECK(s.setup.editor == NN_CHAT_SECRET && !SEND(NN_CHAT_SUBMIT, .data.text = "").id);
    newer = SEND(NN_CHAT_SUBMIT, .data.text = "example2");
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = r.id, .phase = NN_CHAT_FAILURE});
    CHECK(s.setup.phase == NN_CHAT_JOIN);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_WRITE});
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_JOIN});
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_SUCCESS, .joined = true, .ssid = "Lab"});
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_SUCCESS, .joined = true,
                                           .saved = true, .ssid = "Guest"});
    CHECK(s.setup.phase == NN_CHAT_WRITE);
    SEND(NN_CHAT_PROVISION, .data.setup = {.id = newer.id, .phase = NN_CHAT_SUCCESS, .joined = true,
                                           .saved = true, .ssid = "Lab"});
    SEND(NN_CHAT_CONTINUE);
    CHECK(s.route == NN_CHAT_HOME && s.wifi == NN_CHAT_CONNECTED && !s.online);
    printf("ok   chatbot: %d checks\n", checks);
    return 0;
}
