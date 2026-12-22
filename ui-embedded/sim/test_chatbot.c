#include "nn_chatbot.h"
#include "nn_chat_gesture.h"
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

/* T4 host reference cases. These are test data only. */
typedef struct {
    int year;
    int month;
    int day;
    int lunar_year;
    int lunar_month;
    bool leap;
} month_start_t;

/* Vietnam civil month starts, from https://amlichvn.net/en/calendar/2026/
 * and the corresponding 2025, 2027, 2028, 2029 and 2030 lunar year tables.
 * In 2030 the new moon is at 23:07 in Vietnam on February 2, so Tet starts
 * that day. The Chinese calendar starts on February 3 (00:07 at UTC+8).
 * The 16:07 UTC new moon is listed by the US Naval Observatory:
 * https://aa.usno.navy.mil/calculated/moon/phases?year=2030
 */
static const month_start_t starts[] = {
    {2025, 12, 20, 2025, 11, false},
    {2026,  1, 19, 2025, 12, false},
    {2026,  2, 17, 2026,  1, false},
    {2026,  3, 19, 2026,  2, false},
    {2026,  4, 17, 2026,  3, false},
    {2026,  5, 17, 2026,  4, false},
    {2026,  6, 15, 2026,  5, false},
    {2026,  7, 14, 2026,  6, false},
    {2026,  8, 13, 2026,  7, false},
    {2026,  9, 11, 2026,  8, false},
    {2026, 10, 10, 2026,  9, false},
    {2026, 11,  9, 2026, 10, false},
    {2026, 12,  9, 2026, 11, false},
    {2027,  1,  8, 2026, 12, false},
    {2027,  2,  6, 2027,  1, false},
    {2027,  3,  8, 2027,  2, false},
    {2027,  4,  7, 2027,  3, false},
    {2027,  5,  6, 2027,  4, false},
    {2027,  6,  5, 2027,  5, false},
    {2027,  7,  4, 2027,  6, false},
    {2027,  8,  2, 2027,  7, false},
    {2027,  9,  1, 2027,  8, false},
    {2027,  9, 30, 2027,  9, false},
    {2027, 10, 29, 2027, 10, false},
    {2027, 11, 28, 2027, 11, false},
    {2027, 12, 28, 2027, 12, false},
    {2028,  1, 26, 2028,  1, false},
    {2028,  2, 25, 2028,  2, false},
    {2028,  3, 26, 2028,  3, false},
    {2028,  4, 25, 2028,  4, false},
    {2028,  5, 24, 2028,  5, false},
    {2028,  6, 23, 2028,  5, true},
    {2028,  7, 22, 2028,  6, false},
    {2028,  8, 20, 2028,  7, false},
    {2028,  9, 19, 2028,  8, false},
    {2028, 10, 18, 2028,  9, false},
    {2028, 11, 16, 2028, 10, false},
    {2028, 12, 16, 2028, 11, false},
    {2029,  1, 15, 2028, 12, false},
    {2029,  2, 13, 2029,  1, false},
    {2029,  3, 15, 2029,  2, false},
    {2029,  4, 14, 2029,  3, false},
    {2029,  5, 13, 2029,  4, false},
    {2029,  6, 12, 2029,  5, false},
    {2029,  7, 11, 2029,  6, false},
    {2029,  8, 10, 2029,  7, false},
    {2029,  9,  8, 2029,  8, false},
    {2029, 10,  8, 2029,  9, false},
    {2029, 11,  6, 2029, 10, false},
    {2029, 12,  5, 2029, 11, false},
    {2030,  1,  4, 2029, 12, false},
    {2030,  2,  2, 2030,  1, false},
    {2030,  3,  4, 2030,  2, false},
    {2030,  4,  3, 2030,  3, false},
    {2030,  5,  2, 2030,  4, false},
    {2030,  6,  1, 2030,  5, false},
    {2030,  7,  1, 2030,  6, false},
    {2030,  7, 30, 2030,  7, false},
    {2030,  8, 29, 2030,  8, false},
    {2030,  9, 27, 2030,  9, false},
    {2030, 10, 27, 2030, 10, false},
    {2030, 11, 25, 2030, 11, false},
    {2030, 12, 25, 2030, 12, false},
};

/* Vietnamese Tet dates from https://agereckoner.com/reference/tet-dates/. */
static const struct {
    int year;
    int month;
    int day;
} tet_at_range_edges[] = {
    {2006, 1, 29},
    {2007, 2, 17},
    {2008, 2,  7},
    {2045, 2, 17},
    {2046, 2,  6},
    {2047, 1, 26},
    {2048, 2, 14},
    {2049, 2,  2},
};

static int calendar_test(void)
{
    unsigned checks = 0, days = 0, boundary = 0;
    nn_chat_month_t month;
    nn_chat_lunar_t single;
    CHECK(!nn_chat_month(200512, &month) && !nn_chat_month(205001, &month) && !nn_chat_month(202713, &month));
    CHECK(!nn_chat_lunar(20260229, &single) && !nn_chat_lunar(20261200, &single));
    CHECK(nn_chat_next_day(20280228) == 20280229 && nn_chat_next_day(20261231) == 20270101);
    CHECK(nn_chat_month(202612, &month) && month.first_weekday == 1 && month.count == 31);
    for (unsigned i = 0; i < sizeof tet_at_range_edges / sizeof *tet_at_range_edges; i++) {
        unsigned date = (unsigned)(tet_at_range_edges[i].year * 10000 + tet_at_range_edges[i].month * 100 +
                                    tet_at_range_edges[i].day);
        CHECK(nn_chat_lunar(date, &single) && single.day == 1 && single.month == 1 && !single.leap);
    }
    unsigned lunar_day = 12;
    for (unsigned date = 20260101; date <= 20301231; date = nn_chat_next_day(date)) {
        if (date % 100 == 1) CHECK(nn_chat_month(date / 100, &month));
        if (boundary + 1 < sizeof starts / sizeof *starts) {
            const month_start_t *n = &starts[boundary + 1];
            if (date == (unsigned)(n->year * 10000 + n->month * 100 + n->day)) {
                boundary++;
                lunar_day = 0;
            }
        }
        const month_start_t *ref = &starts[boundary];
        const nn_chat_lunar_t *d = month.days + (date % 100 - 1);
        CHECK(d->date == date && d->day == ++lunar_day && d->month == (unsigned)ref->lunar_month &&
              d->year == (unsigned)ref->lunar_year && d->leap == ref->leap);
        CHECK(nn_chat_lunar(date, &single) && single.day == d->day && single.month == d->month &&
              single.year == d->year && single.leap == d->leap);
        days++;
    }
    CHECK(days == 1826);
    printf("ok   Vietnamese lunar calendar: %u reference days, %u checks\n", days, checks);
    return 0;
}

static int navigation_test(void)
{
    unsigned checks = 0;
    nn_chat_gesture_t g = {0};
    nn_swipe_limits_t limits = {24, 64, 32};
#define DRAG(o, y, dx, dy, expected) do { \
    nn_chat_gesture_start(&g, o, limits, 300, y, 480); \
    CHECK(nn_chat_gesture_end(&g, 300 + (dx), (y) + (dy)) == expected); \
    CHECK(nn_chat_gesture_end(&g, 0, 0) == NN_SWIPE_NONE); \
} while (0)
    DRAG(NN_SWIPE_HOME, 23, 32, 64, NN_SWIPE_CONTROLS);
    DRAG(NN_SWIPE_ROUTE, 24, 0, 64, NN_SWIPE_CANCEL);
    DRAG(NN_SWIPE_ROUTE, 5, 0, 63, NN_SWIPE_CANCEL);
    DRAG(NN_SWIPE_LAUNCHER, 5, 33, 64, NN_SWIPE_CANCEL);
    DRAG(NN_SWIPE_IGNORE, 0, 0, 80, NN_SWIPE_NONE);
    DRAG(NN_SWIPE_MONTH, 100, -80, 0, NN_SWIPE_MONTH_NEXT);
    DRAG(NN_SWIPE_HOME, 100, -80, 0, NN_SWIPE_CALENDAR);
    DRAG(NN_SWIPE_ROUTE, 456, 0, -80, NN_SWIPE_APPS);
    DRAG(NN_SWIPE_LAUNCHER, 100, 0, 80, NN_SWIPE_BACK);
    DRAG(NN_SWIPE_PANEL, 200, 0, -80, NN_SWIPE_BACK);
    DRAG(NN_SWIPE_SHADE, 430, 0, 0, NN_SWIPE_BACK);
    DRAG(NN_SWIPE_PANEL, 200, 0, 0, NN_SWIPE_NONE);
    nn_chat_gesture_start(&g, NN_SWIPE_HOME, limits, 200, 10, 480);
    nn_chat_gesture_cancel(&g);
    CHECK(nn_chat_gesture_end(&g, 200, 150) == NN_SWIPE_NONE);
    nn_chatbot_t s;
    uint32_t now = UINT32_MAX - 2;
    nn_chat_init(&s, false, 20, 10);
    SEND(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Lab", NULL, 3});
    CHECK(s.bars == 3);
    SEND(NN_CHAT_NAV, .data.route = NN_CHAT_CHAT);
    SEND(NN_CHAT_APPS);
    SEND(NN_CHAT_CONTROLS);
    CHECK(s.panel && s.launcher && !SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_MUTE, 1}).id);
    SEND(NN_CHAT_REPORT, .data.preference = {NN_CHAT_SET_MUTE, 0});
    SEND(NN_CHAT_REPORT, .data.preference = {NN_CHAT_SET_BRIGHTNESS, 65});
    CHECK(!SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_BRIGHTNESS, 101}).id);
    CHECK(!SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_MUTE, -1}).id);
    nn_chat_request_t b = SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_BRIGHTNESS, 0});
    nn_chat_request_t m = SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_MUTE, 1});
    CHECK(b.id && m.id && b.id != m.id && !s.muted && s.brightness == 65);
    SEND(NN_CHAT_BACK);
    CHECK(!s.panel && s.launcher);
    SEND(NN_CHAT_RESULT, .data.result = {m.id, true, 1});
    now += 31;
    SEND(NN_CHAT_TICK);
    SEND(NN_CHAT_RESULT, .data.result = {b.id, true, 0});
    CHECK(s.brightness == 65 && s.muted && s.save_error && s.route == NN_CHAT_CHAT);
    SEND(NN_CHAT_CALENDAR);
    CHECK(!s.launcher && s.route == NN_CHAT_HOME && s.calendar);
    SEND(NN_CHAT_MONTH, .data.index = 202613);
    CHECK(!s.month);
    nn_chat_event_t f = {.kind = NN_CHAT_FORECAST, .data.forecast = {.state = NN_CHAT_FRESH,
        .base = 20261231, .count = 1, .days = {{20270101, "Fri", NN_CHAT_CLEAR, -10, 20}}}};
    nn_chat_reduce(&s, &f, now);
    f.data.forecast.days[0].max = -20;
    nn_chat_reduce(&s, &f, now);
    CHECK(s.forecast.days[0].max == 20);
    f.data.forecast.count = 5;
    nn_chat_reduce(&s, &f, now);
    CHECK(s.forecast.count == 1);
    printf("ok   assistant navigation and v3: %u checks\n", checks);
    return 0;
}

int main(void)
{
    if (calendar_test() || navigation_test()) return 1;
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
    CHECK(nn_chat_theme_effective(NN_CHAT_THEME_AUTO, 5, 59));
    CHECK(!nn_chat_theme_effective(NN_CHAT_THEME_AUTO, 6, 0));
    CHECK(!nn_chat_theme_effective(NN_CHAT_THEME_AUTO, 17, 59));
    CHECK(nn_chat_theme_effective(NN_CHAT_THEME_AUTO, 18, 0));
    CHECK(nn_chat_theme_effective(NN_CHAT_THEME_AUTO, 0, 0));
    CHECK(nn_chat_theme_effective(NN_CHAT_THEME_DARK, 12, 0));
    CHECK(!nn_chat_theme_effective(NN_CHAT_THEME_LIGHT, 0, 0));
    nn_chat_init(&s, false, 0, 100);
    SEND(NN_CHAT_NAV, .data.route = NN_CHAT_SETTINGS);
    CHECK(!SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_THEME, NN_CHAT_THEME_LIGHT}).id);
    SEND(NN_CHAT_THEME_REPORT, .data.theme = {NN_CHAT_THEME_DARK, true});
    CHECK(!SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_THEME, 3}).id);
    r = SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_THEME, NN_CHAT_THEME_LIGHT});
    CHECK(r.id && r.kind == NN_CHAT_SET_THEME && r.value == NN_CHAT_THEME_LIGHT);
    SEND(NN_CHAT_RESULT, .data.result = {r.id, true, NN_CHAT_THEME_LIGHT});
    CHECK(s.theme_pending.id == r.id && s.theme == NN_CHAT_THEME_DARK && s.theme_dark);
    SEND(NN_CHAT_THEME_REPORT, .data.theme = {NN_CHAT_THEME_LIGHT, false});
    CHECK(!s.theme_pending.id && s.theme == NN_CHAT_THEME_LIGHT && !s.theme_dark);
    r = SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_THEME, NN_CHAT_THEME_AUTO});
    SEND(NN_CHAT_RESULT, .data.result = {r.id, false, 0});
    CHECK(!s.theme_pending.id && s.theme == NN_CHAT_THEME_LIGHT && s.theme_error);
    r = SEND(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_THEME, NN_CHAT_THEME_AUTO});
    now += 100;
    SEND(NN_CHAT_TICK);
    CHECK(r.id && !s.theme_pending.id && !s.theme_dark && s.theme_error);
    printf("ok   chatbot: %d checks\n", checks);
    return 0;
}
