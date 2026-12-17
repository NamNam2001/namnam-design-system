#include "sim_chatbot.h"
#include "nn_audit.h"
#include "nn_chat_app.h"
#include "nn_dialog.h"
#include "nn_mock_hal.h"
#include "nn_slider.h"
#include "sim_png.h"
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(nn_font_chat_20);
LV_FONT_DECLARE(nn_font_chat_22);
static int check_chat_font(const lv_font_t *font)
{
    static const uint16_t ranges[][2] = {
        {32, 126}, {192, 195}, {200, 202}, {204, 205}, {210, 213}, {217, 218}, {221, 221},
        {224, 227}, {232, 234}, {236, 237}, {242, 245}, {249, 250}, {253, 253},
        {0x102, 0x103}, {0x110, 0x111}, {0x128, 0x129}, {0x168, 0x169},
        {0x1a0, 0x1a1}, {0x1af, 0x1b0}, {0x1ea0, 0x1ef9}
    };
    for (unsigned i = 0; i < sizeof ranges / sizeof *ranges; i++)
        for (unsigned cp = ranges[i][0]; cp <= ranges[i][1]; cp++) {
            lv_font_glyph_dsc_t glyph;
            if (!lv_font_get_glyph_dsc(font, &glyph, cp, 0) || glyph.is_placeholder) {
                fprintf(stderr, "FAIL chat font U+%04X\n", cp);
                return 1;
            }
        }
    return 0;
}

static bool accept(void *context, const nn_chat_request_t *r)
{
    *(nn_chat_request_t *)context = *r;
    return true;
}
static void problem(nn_audit_rule_t rule, const char *message, void *user)
{
    fprintf(stderr, "FAIL %s %s %s\n", (const char *)user, nn_audit_rule_name(rule), message);
}
#define EVENT(...) nn_chat_app_event(app, &(nn_chat_event_t){__VA_ARGS__}, now)
#define CHECK(expr)                                                                                               \
    do {                                                                                                          \
        if (!(expr)) {                                                                                            \
            fprintf(stderr, "FAIL chatbot app line %d: %s\n", __LINE__, #expr);                                   \
            failures++;                                                                                           \
        }                                                                                                         \
    } while (0)
static lv_obj_t *page(lv_obj_t *screen) { return lv_obj_get_child(lv_obj_get_child(screen, 1), 1); }
static int frame(const sim_parity_target_t *t, const char *dir, const char *theme, bool vi, const char *scene,
                 nn_chat_app_t *app, uint32_t now)
{
    char name[128], path[512];
    snprintf(name, sizeof name, "%s-%s-%s", scene, vi ? "vi" : "en", theme);
    nn_chat_app_poll(app, now);
    t->render();
    lv_obj_t *screen = lv_screen_active();
    int failures = (int)nn_audit(screen, problem, name);
    failures += (int)nn_audit(lv_layer_top(), problem, name);
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    if (sim_png_write_rgb565(path, t->frame, t->width, t->height)) failures++;
    if (!failures) printf("ok   chatbot audit %s\n", name);
    return failures;
}
#define FRAME(name) failures += frame(t, dir, theme, vi, name, app, now)
int sim_chatbot(const sim_parity_target_t *t, const char *dir, const char *theme)
{
    int failures = check_chat_font(&nn_font_chat_20) + check_chat_font(&nn_font_chat_22);
    for (unsigned locale = 0; locale < 2; locale++) {
        bool vi = locale != 0;
        uint32_t now = 100;
        lv_obj_t *previous = lv_screen_active();
        lv_obj_t *screen = lv_obj_create(NULL);
        lv_screen_load(screen);
        lv_obj_delete(previous);
        nn_mock_hal_t mock;
        nn_mock_hal_init(&mock, NULL, t->width, t->height);
        mock.now = (nn_hal_wall_time_t){UINT64_C(1798598460000), 420};
        nn_chat_request_t sent = {0};
        nn_chat_config_t cfg = {.vi = vi, .idle_ms = 60000, .request_ms = 5000, .send = accept, .context = &sent};
        nn_chat_app_t *app = nn_chat_app_create(screen, &mock.hal, &cfg);
        if (!app) return 1;
        const nn_chatbot_t *s = nn_chat_app_state(app);
        FRAME("home-clock-loading");
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Studio", "Studio"});
        EVENT(NN_CHAT_CLOCK, .data.lunar = {NN_CHAT_FRESH, 20261230, 22, 11, 2026, false, 0});
        EVENT(NN_CHAT_WEATHER, .data.weather = {NN_CHAT_FRESH, NN_CHAT_PARTLY, 20261230, 215, 180, 260, 0});
        FRAME("home-clock");
        lv_obj_t *root = page(screen);
        mock.now.at += 60000;
        EVENT(NN_CHAT_CLOCK, .data.lunar = {NN_CHAT_FRESH, 20261230, 22, 11, 2026, false, mock.now.at});
        nn_chat_app_poll(app, ++now);
        CHECK(root == page(screen));
        mock.now.at -= 60000;
        EVENT(NN_CHAT_WEATHER,
              .data.weather = {NN_CHAT_STALE, NN_CHAT_PARTLY, 20261230, 215, 180, 260, mock.now.at - 2760000});
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_RECONNECTING, false, NULL, "Studio"});
        FRAME("home-clock-stale");
        mock.now.utc_offset_minutes = -360;
        FRAME("home-clock-previous-day");
        mock.now.utc_offset_minutes = 420;
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Studio", "Studio"});
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_VOLUME, 45, 0, 100, 5});
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_LANGUAGE, vi});
        EVENT(NN_CHAT_ABOUT, .data.about = {"ESP32-S31-Korvo-1", "1.0.0"});
        EVENT(NN_CHAT_NAV, .data.route = NN_CHAT_CHAT);
        FRAME("chat-empty");
        EVENT(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_LISTENING});
        EVENT(NN_CHAT_MESSAGE, .data.message = {1, 1, 1, 1, false, false, "What"});
        FRAME("chat-listening");
        lv_obj_t *log = lv_obj_get_child(page(screen), 1);
        lv_obj_t *bubble = lv_obj_get_child(log, 0);
        EVENT(NN_CHAT_MESSAGE, .data.message = {1, 1, 1, 2, false, true,
                                                vi ? u8"Th\u1eddi ti\u1ebft h\u00f4m nay th\u1ebf n\u00e0o?"
                                                   : "What is the weather like today?"});
        nn_chat_app_poll(app, ++now);
        CHECK(bubble == lv_obj_get_child(log, 0));
        EVENT(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_THINKING});
        FRAME("chat-thinking");
        EVENT(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_SPEAKING});
        EVENT(
            NN_CHAT_MESSAGE,
            .data.message = {
                1, 1, 2, 1, true, false,
                vi ? u8"C\u00f3 m\u00e2y r\u1ea3i r\u00e1c, nhi\u1ec7t \u0111\u1ed9 cao nh\u1ea5t 26 \u0111\u1ed9."
                   : "Partly cloudy with a high of 26 degrees."});
        FRAME("chat");
        EVENT(NN_CHAT_MESSAGE, .data.message = {1, 1, 2, 2, true, true,
                                                u8"Xin ch\u00e0o, h\u00f4m nay tr\u1eddi \u0111\u1eb9p qu\u00e1!"});
        FRAME("chat-vietnamese");
        lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(page(screen), -1), -1), LV_EVENT_CLICKED, NULL);
        CHECK(sent.kind == NN_CHAT_STOP && sent.id);
        FRAME("chat-stopping");
        EVENT(NN_CHAT_RESULT, .data.result = {sent.id, false, 0});
        FRAME("chat-stop-error");
        for (unsigned i = 3; i <= 10; i++)
            EVENT(NN_CHAT_MESSAGE,
                  .data.message = {1, 1, i, 1, true, false,
                                   "ThisIsAnUnbrokenWordThatWrapsInsideTheBubbleOnTheSmallPanelForScrollTesting"});
        FRAME("chat-long");
        log = lv_obj_get_child(page(screen), 1);
        CHECK(lv_obj_get_scroll_bottom(log) <= 1);
        lv_obj_scroll_to_y(log, 32, LV_ANIM_OFF);
        EVENT(NN_CHAT_MESSAGE, .data.message = {1, 1, 10, 2, true, true, "Final"});
        nn_chat_app_poll(app, ++now);
        CHECK(lv_obj_get_scroll_y(log) == 32);
        EVENT(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_RETRY});
        FRAME("chat-interrupted");
        EVENT(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_IDLE});
        nn_chat_app_poll(app, now += 60001);
        CHECK(s->route == NN_CHAT_HOME);
        EVENT(NN_CHAT_NAV, .data.route = NN_CHAT_SETTINGS);
        FRAME("chatbot-settings");
        lv_obj_t *prefs = lv_obj_get_child(page(screen), 1);
        lv_obj_t *slider = lv_obj_get_child(prefs, 2);
        nn_slider_set_value(slider, 55);
        lv_obj_send_event(slider, LV_EVENT_VALUE_CHANGED, NULL);
        CHECK(!s->pending[NN_CHAT_VOLUME].id);
        lv_obj_send_event(slider, LV_EVENT_READY, NULL);
        CHECK(sent.kind == NN_CHAT_VOLUME && sent.value == 55 && s->volume == 45);
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_VOLUME, 50});
        lv_obj_t *languages = lv_obj_get_child(prefs, 4);
        lv_obj_send_event(lv_obj_get_child(languages, !vi), LV_EVENT_CLICKED, NULL);
        CHECK(sent.kind == NN_CHAT_LANGUAGE && sent.value == !vi && s->vi == vi);
        FRAME("chatbot-settings-saving");
        now += 5001;
        FRAME("chatbot-settings-error");
        CHECK(s->volume == 50 && s->vi == vi && s->save_error);
        prefs = lv_obj_get_child(page(screen), 1);
        lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(prefs, 0), 0), LV_EVENT_CLICKED, NULL);
        FRAME("chatbot-confirm");
        CHECK(nn_dialog_is_open());
        if (!nn_dialog_is_open()) return failures;
        lv_obj_t *actions = lv_obj_get_child(lv_obj_get_child(nn_dialog_active(), 0), -1);
        lv_obj_send_event(lv_obj_get_child(actions, -1), LV_EVENT_CLICKED, NULL);
        CHECK(!nn_dialog_is_open());
        CHECK(sent.kind == NN_CHAT_BEGIN);
        FRAME("wifi-start");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id,
                                                .phase = NN_CHAT_WAIT,
                                                .switchable = true,
                                                .cancelable = true,
                                                .ssid = "NamNam-Setup",
                                                .url = "http://192.168.4.1/",
                                                .payload = "WIFI:T:nopass;S:NamNam-Setup;;"});
        FRAME("wifi-setup");
        EVENT(NN_CHAT_METHOD);
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id,
                                                .phase = NN_CHAT_WAIT,
                                                .bluetooth = true,
                                                .switchable = true,
                                                .cancelable = true,
                                                .app = "BluFi",
                                                .device = "NamNam-Setup"});
        FRAME("wifi-bluetooth");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_JOIN, .percent = -1});
        FRAME("wifi-joining");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id,
                                                .phase = NN_CHAT_FAILURE,
                                                .reason = NN_CHAT_PASSWORD,
                                                .switchable = true,
                                                .cancelable = true});
        FRAME("wifi-error");
        EVENT(NN_CHAT_AGAIN);
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id,
                                                .phase = NN_CHAT_WAIT,
                                                .bluetooth = true,
                                                .app = "BluFi",
                                                .device = "NamNam-Setup"});
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_JOIN, .percent = -1});
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_WRITE, .percent = 70});
        FRAME("wifi-saving");
        EVENT(NN_CHAT_PROVISION,
              .data.setup = {
                  .id = sent.id, .phase = NN_CHAT_SUCCESS, .joined = true, .saved = true, .ssid = "Studio"});
        FRAME("wifi-success");
        EVENT(NN_CHAT_CONTINUE);
        CHECK(s->route == NN_CHAT_SETTINGS);
        EVENT(NN_CHAT_OPERATION, .data.operation = NN_CHAT_UPGRADING);
        FRAME("chatbot-upgrade");
    }
    nn_ui_set_decimal_mark('.');
    return failures;
}
