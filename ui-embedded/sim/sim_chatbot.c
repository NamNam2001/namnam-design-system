#include "sim_chatbot.h"
#include "nn_audit.h"
#include "nn_button.h"
#include "nn_chat_app.h"
#include "../app/nn_chat_internal.h"
#include "nn_dialog.h"
#include "nn_mock_hal.h"
#include "nn_slider.h"
#include "nn_toast.h"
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
static lv_obj_t *page(lv_obj_t *screen) { return lv_obj_get_child(screen, 1); }
static bool press_key(lv_obj_t *screen, const char *key)
{
    lv_obj_t *board = lv_obj_get_child(lv_obj_get_child(screen, 0), -1);
    if (!lv_obj_has_class(board, &lv_buttonmatrix_class)) return false;
    for (uint32_t i = 0; i < 40; i++) {
        const char *text = lv_buttonmatrix_get_button_text(board, i);
        if (!text) break;
        if (!strcmp(key, text)) {
            lv_buttonmatrix_set_selected_button(board, i);
            lv_obj_send_event(board, LV_EVENT_VALUE_CHANGED, NULL);
            return true;
        }
    }
    return false;
}
#define CLICK(obj) lv_obj_send_event((obj), LV_EVENT_CLICKED, NULL)
#define CHILD(parent, i) lv_obj_get_child((parent), (i))
#define FIELD CHILD(CHILD(CHILD(CHILD(screen, 0), 1), 0), 0)
#define SUBMIT CLICK(CHILD(CHILD(CHILD(screen, 0), 0), -1))
#define KEY(label) CHECK(press_key(screen, label))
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
static lv_point_t point;
static lv_indev_state_t contact;
static void read_touch(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    data->point = point;
    data->state = contact;
}
static void touch(lv_indev_t *device, int x, int y, int end_x, int end_y)
{
    point = (lv_point_t){x, y};
    contact = LV_INDEV_STATE_PRESSED;
    lv_indev_read(device);
    point = (lv_point_t){end_x, end_y};
    lv_indev_read(device);
    contact = LV_INDEV_STATE_RELEASED;
    lv_indev_read(device);
}
#define TOUCH(...) do {                         \
    lv_obj_update_layout(screen);                \
    lv_obj_update_layout(lv_layer_top());        \
    touch(device, __VA_ARGS__);                  \
    nn_chat_app_poll(app, ++now);                \
} while (0)
#define FRAME(name) failures += frame(t, dir, theme, vi, name, app, now)
int sim_chatbot(const sim_parity_target_t *t, const char *dir, const char *theme)
{
    int failures = check_chat_font(&nn_font_chat_20) + check_chat_font(&nn_font_chat_22);
    lv_indev_t *device = lv_indev_create();
    lv_indev_set_type(device, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(device, read_touch);
    lv_indev_set_mode(device, LV_INDEV_MODE_EVENT);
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
        nn_chat_config_t cfg = {.vi = vi, .server_url = "wss://server.example/ws", .idle_ms = 60000, .request_ms = 5000, .send = accept, .context = &sent};
        nn_chat_app_t *app = nn_chat_app_create(screen, &mock.hal, &cfg);
        if (!app) return 1;
        const nn_chatbot_t *s = nn_chat_app_state(app);
        FRAME("home-clock-loading");
        EVENT(NN_CHAT_CLOCK, .data.lunar = {.state = NN_CHAT_UNAVAILABLE});
        EVENT(NN_CHAT_WEATHER, .data.weather = {.state = NN_CHAT_UNAVAILABLE});
        FRAME("home-clock-unavailable");
        EVENT(NN_CHAT_CALENDAR);
        FRAME("home-calendar-unavailable");
        EVENT(NN_CHAT_BACK);
        nn_chat_app_poll(app, ++now);
        TOUCH(400, 8, 400, 145);
        CHECK(s->panel);
        FRAME("controls-unavailable");
        TOUCH(400, 420, 400, 420);
        CHECK(!s->panel);
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Studio", "Studio", 4});
        EVENT(NN_CHAT_CLOCK, .data.lunar = {.state = NN_CHAT_FRESH});
        nn_chat_forecast_t forecast = {.state = NN_CHAT_FRESH, .base = 20261230, .count = 4,
            .days = {{20261231, "", NN_CHAT_CLEAR, 190, 270}, {20270101, "", NN_CHAT_PARTLY, 200, 260},
                     {20270102, "", NN_CHAT_RAIN, 180, 230}, {20270103, "", NN_CHAT_CLOUD, 170, 240}}};
        if (vi) {
            strcpy(forecast.days[0].label, u8"Th\u1ee9 N\u0103m");
            strcpy(forecast.days[1].label, u8"Th\u1ee9 S\u00e1u");
            strcpy(forecast.days[2].label, u8"Th\u1ee9 B\u1ea3y");
            strcpy(forecast.days[3].label, u8"Ch\u1ee7 Nh\u1eadt");
        }
        EVENT(NN_CHAT_FORECAST, .data.forecast = forecast);
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_VOLUME, 45, 0, 100, 5});
        EVENT(NN_CHAT_CONTROLS);
        FRAME("controls-fixed-backlight");
        EVENT(NN_CHAT_BACK);
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_SET_BRIGHTNESS, 70});
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_SET_MUTE, 0});
        EVENT(NN_CHAT_WEATHER, .data.weather = {NN_CHAT_FRESH, NN_CHAT_PARTLY, 20261230, 215, 180, 260, 0});
        FRAME("home-clock");
        lv_obj_t *root = page(screen);
        mock.now.at += 60000;
        EVENT(NN_CHAT_CLOCK, .data.lunar = {.state = NN_CHAT_FRESH, .last_sync_ms = mock.now.at});
        nn_chat_app_poll(app, ++now);
        CHECK(root == page(screen));
        mock.now.at -= 60000;
        TOUCH(400, 8, 400, 145);
        CHECK(s->panel);
        FRAME("controls-home");
        lv_obj_t *shade = app->shade, *wifi_tile = app->panel_wifi, *panel_slider = app->panel_slider[1];
        lv_obj_t *before_panel = page(screen);
        for (unsigned i = 0; i < 4; ++i) {
            EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Studio", "Studio", 3 + i % 2});
            CHECK(!app->dirty);
            nn_chat_app_poll(app, ++now);
            CHECK(app->shade == shade && app->panel_wifi == wifi_tile && page(screen) == before_panel);
            CHECK(!strcmp(lv_label_get_text(CHILD(wifi_tile, 0)), i % 2 ? u8"\ue1ba" : u8"\uebe1"));
        }
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_SET_BRIGHTNESS, 70});
        CHECK(app->dirty);
        nn_chat_app_poll(app, ++now);
        CHECK(app->shade == shade && app->panel_slider[1] == panel_slider);
        TOUCH(645, 155, 685, 155);
        CHECK(s->panel && s->brightness_pending.id);
        CHECK(sent.kind == NN_CHAT_SET_BRIGHTNESS && s->brightness == 70);
        FRAME("controls-saving");
        EVENT(NN_CHAT_RESULT, .data.result = {sent.id, false, 0});
        CHECK(s->save_error && s->brightness == 70);
        FRAME("controls-error");
        TOUCH(175, 235, 175, 235);
        CHECK(sent.kind == NN_CHAT_SET_MUTE && !s->muted);
        FRAME("controls-mute-pending");
        EVENT(NN_CHAT_RESULT, .data.result = {sent.id, true, 1});
        CHECK(s->muted);
        FRAME("controls-muted");
        TOUCH(190, 155, 275, 155);
        CHECK(sent.kind == NN_CHAT_VOLUME && s->pending[NN_CHAT_VOLUME].id && s->volume == 45);
        FRAME("controls-volume-pending");
        TOUCH(400, 420, 400, 420);
        CHECK(!s->panel && s->pending[NN_CHAT_VOLUME].id);
        now += cfg.request_ms;
        EVENT(NN_CHAT_CONTROLS);
        FRAME("controls-timeout");
        CHECK(s->save_error && !s->pending[NN_CHAT_VOLUME].id && s->volume == 45);
        EVENT(NN_CHAT_SAVE, .data.preference = {NN_CHAT_SET_MUTE, 0});
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_SET_MUTE, 0});
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Long-network-name-on-floor-00001", NULL, 1});
        FRAME("controls-long-ssid");
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_OFFLINE});
        FRAME("controls-disconnected");
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_RECONNECTING, false, NULL, "Studio"});
        FRAME("controls-reconnecting");
        TOUCH(400, 325, 400, 190);
        CHECK(!s->panel);
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Studio", "Studio", 4});
        nn_chat_app_poll(app, ++now);
        TOUCH(650, 185, 350, 185);
        CHECK(s->calendar);
        FRAME("home-calendar");
        CHECK(!strcmp(lv_label_get_text(CHILD(CHILD(screen, 0), 1)),
                      vi ? u8"Th\u00e1ng 12 / 2026" : "December 2026"));
        TOUCH(250, 180, 420, 180);
        CHECK(s->month == 202611);
        FRAME("home-calendar-six-weeks");
        TOUCH(420, 180, 250, 180);
        CHECK(s->month == 202612);
        EVENT(NN_CHAT_MONTH, .data.index = 202806);
        FRAME("home-calendar-leap");
        EVENT(NN_CHAT_MONTH, .data.index = 202612);
        nn_chat_app_poll(app, ++now);
        TOUCH(440, 185, 260, 185);
        CHECK(s->month == 202701);
        FRAME("home-calendar-next-year");
        TOUCH(46, 32, 46, 32);
        CHECK(s->month == 202612);
        EVENT(NN_CHAT_MONTH, .data.index = NN_CHAT_FIRST_MONTH);
        FRAME("home-calendar-first");
        EVENT(NN_CHAT_MONTH, .data.index = NN_CHAT_LAST_MONTH);
        FRAME("home-calendar-last");
        EVENT(NN_CHAT_MONTH, .data.index = 0);
        EVENT(NN_CHAT_CONTROLS);
        FRAME("controls-calendar");
        TOUCH(340, 235, 340, 235);
        CHECK(!s->panel && s->confirm && nn_dialog_is_open());
        FRAME("controls-confirm");
        EVENT(NN_CHAT_DECLINE);
        nn_chat_app_poll(app, ++now);
        TOUCH(275, 432, 460, 432);
        CHECK(!s->calendar);
        TOUCH(400, 475, 400, 340);
        CHECK(s->launcher);
        FRAME("launcher");
        TOUCH(400, 8, 400, 145);
        CHECK(s->panel && s->launcher);
        FRAME("controls-launcher");
        EVENT(NN_CHAT_BACK);
        nn_chat_app_poll(app, ++now);
        TOUCH(400, 125, 400, 250);
        CHECK(!s->launcher && !s->panel && s->route == NN_CHAT_HOME);
        EVENT(NN_CHAT_APPS);
        nn_chat_app_poll(app, ++now);
        TOUCH(680, 250, 680, 250);
        CHECK(!s->launcher && s->calendar);
        EVENT(NN_CHAT_NAV, .data.route = NN_CHAT_HOME);
        EVENT(NN_CHAT_WEATHER,
              .data.weather = {NN_CHAT_STALE, NN_CHAT_PARTLY, 20261230, 215, 180, 260, mock.now.at - 2760000});
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_RECONNECTING, false, NULL, "Studio"});
        FRAME("home-clock-stale");
        mock.now.utc_offset_minutes = -360;
        FRAME("home-clock-previous-day");
        mock.now.utc_offset_minutes = 420;
        uint64_t morning = mock.now.at;
        mock.now.at += (24 * 60 - 9 * 60 - 41) * 60000;
        FRAME("home-clock-midnight");
        mock.now.at = UINT64_C(1845340860000);
        EVENT(NN_CHAT_WEATHER, .data.weather = {.state = NN_CHAT_UNAVAILABLE});
        FRAME("home-clock-leap");
        mock.now.at = morning;
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Studio", "Studio"});
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_VOLUME, 45, 0, 100, 5});
        EVENT(NN_CHAT_ABOUT, .data.about = {"ESP32-S31-Korvo-1", "1.0.0"});
        EVENT(NN_CHAT_NAV, .data.route = NN_CHAT_CHAT);
        FRAME("chat-empty");
        TOUCH(400, 475, 400, 340);
        CHECK(s->launcher);
        TOUCH(280, 255, 280, 255);
        CHECK(!s->launcher && s->route == NN_CHAT_SETTINGS);
        TOUCH(725, 435, 725, 435);
        TOUCH(480, 255, 480, 255);
        CHECK(s->confirm && nn_dialog_is_open());
        FRAME("launcher-wifi-confirm");
        EVENT(NN_CHAT_DECLINE);
        EVENT(NN_CHAT_APPS);
        nn_chat_app_poll(app, ++now);
        TOUCH(100, 255, 100, 255);
        CHECK(s->route == NN_CHAT_CHAT && !s->launcher);
        TOUCH(725, 435, 725, 435);
        CHECK(s->launcher);
        FRAME("launcher-chat");
        EVENT(NN_CHAT_BACK);
        EVENT(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_LISTENING});
        EVENT(NN_CHAT_MESSAGE, .data.message = {1, 1, 1, 1, false, false, "What"});
        FRAME("chat-listening");
        lv_obj_t *log = app->log;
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
        TOUCH(400, 8, 400, 145);
        CHECK(s->panel && s->route == NN_CHAT_CHAT);
        FRAME("controls-chat");
        TOUCH(340, 235, 340, 235);
        CHECK(!s->panel && s->confirm && nn_dialog_is_open() && s->voice == NN_CHAT_SPEAKING);
        EVENT(NN_CHAT_DECLINE);
        nn_chat_app_poll(app, ++now);
        CLICK(app->controls[NN_CHAT_INTERRUPT]);
        CHECK(sent.kind == NN_CHAT_STOP && sent.id);
        FRAME("chat-stopping");
        CHECK(nn_button_get_loading(app->controls[NN_CHAT_INTERRUPT]));
        CLICK(app->controls[NN_CHAT_INTERRUPT]);
        CHECK(s->pending[NN_CHAT_STOP].id == sent.id);
        EVENT(NN_CHAT_RESULT, .data.result = {sent.id, false, 0});
        FRAME("chat-stop-error");
        CHECK(nn_toast_is_open() && !nn_button_get_loading(app->controls[NN_CHAT_INTERRUPT]));
        FRAME("chat-stop-failure-toast");
        lv_area_t toast_box, nav_box;
        lv_obj_get_coords(app->toast, &toast_box);
        lv_obj_get_coords(app->footer, &nav_box);
        CHECK(nav_box.y1 - toast_box.y2 - 1 == nn_ui_tokens()->toast_margin);
        nn_toast_dismiss();
        t->render();
        const char *long_message = vi
            ? u8"Bu\u1ed5i s\u00e1ng \u1edf H\u00e0 N\u1ed9i c\u00f3 m\u00e2y r\u1ea3i r\u00e1c. Nhi\u1ec7t \u0111\u1ed9 s\u1ebd t\u0103ng d\u1ea7n \u0111\u1ebfn tr\u01b0a, "
                u8"r\u1ed3i gi\u1ea3m nh\u1eb9 v\u00e0o chi\u1ec1u t\u1ed1i. N\u1ebfu b\u1ea1n \u0111i b\u1ed9 quanh h\u1ed3, h\u00e3y mang theo n\u01b0\u1edbc "
                u8"v\u00e0 d\u00e0nh th\u00eam th\u1eddi gian \u0111\u1ec3 ngh\u1ec9 d\u01b0\u1edbi b\u00f3ng c\u00e2y. Tr\u1eddi c\u00f3 th\u1ec3 m\u01b0a nh\u1eb9 sau s\u00e1u gi\u1edd."
            : "ThisIsAnUnbrokenWordThatWrapsInsideTheBubbleOnTheSmallPanelForScrollTesting";
        for (unsigned i = 3; i <= 10; i++)
            EVENT(NN_CHAT_MESSAGE,
                  .data.message = {1, 1, i, 1, true, false, long_message});
        FRAME("chat-long");
        log = app->log;
        lv_obj_t *interrupt = app->controls[NN_CHAT_INTERRUPT];
        lv_area_t transcript_area, button_area, bubble_area, chat_area, status_area, touch_area;
        lv_obj_get_coords(log, &transcript_area);
        lv_obj_get_coords(interrupt, &button_area);
        lv_obj_get_coords(CHILD(log, -1), &bubble_area);
        lv_obj_get_coords(page(screen), &chat_area);
        lv_obj_get_coords(CHILD(page(screen), 0), &status_area);
        lv_obj_get_click_area(interrupt, &touch_area);
        CHECK(transcript_area.y2 == chat_area.y2 && lv_obj_get_style_pad_bottom(log, 0) == 0);
        CHECK(lv_area_get_height(&button_area) == nn_ui_tokens()->button_height_sm);
        CHECK(lv_area_get_height(&status_area) == lv_area_get_height(&button_area) + 2 * nn_ui_tokens()->space_2xs);
        CHECK(button_area.y1 - status_area.y1 == status_area.y2 - button_area.y2);
        CHECK(lv_area_get_height(&touch_area) >= nn_ui_tokens()->hit_area_min);
        CHECK(lv_area_get_width(&touch_area) >= nn_ui_tokens()->hit_area_min);
        const int32_t center_x = (button_area.x1 + button_area.x2) / 2;
        lv_point_t top_hit = {center_x, touch_area.y1};
        lv_point_t bottom_hit = {center_x, touch_area.y2};
        CHECK(lv_indev_search_obj(screen, &top_hit) == interrupt);
        CHECK(lv_indev_search_obj(screen, &bottom_hit) == interrupt);
        CHECK(bubble_area.y2 <= transcript_area.y2 && bubble_area.y1 >= transcript_area.y1);
        CHECK(lv_obj_get_scroll_bottom(log) <= 1);
        lv_obj_scroll_to_y(log, 32, LV_ANIM_OFF);
        EVENT(NN_CHAT_MESSAGE, .data.message = {1, 1, 10, 2, true, true, "Final"});
        nn_chat_app_poll(app, ++now);
        CHECK(lv_obj_get_scroll_y(log) == 32);
        TOUCH(400, 8, 400, 145);
        FRAME("controls-chat-scrolled");
        TOUCH(400, 410, 400, 410);
        CHECK(!s->panel && lv_obj_get_scroll_y(app->log) == 32);
        EVENT(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_RETRY});
        FRAME("chat-interrupted");
        CHECK(!app->controls[NN_CHAT_INTERRUPT] && lv_obj_get_style_pad_bottom(app->log, 0) == 0);
        CHECK(lv_obj_get_height(CHILD(page(screen), 0)) == nn_ui_tokens()->status_dot_label_line);
        TOUCH(400, 8, 400, 145);
        FRAME("controls-chat-history");
        TOUCH(400, 420, 400, 420);
        TOUCH(400, 475, 400, 340);
        CHECK(s->launcher);
        TOUCH(400, 125, 400, 250);
        CHECK(!s->launcher && lv_obj_get_scroll_y(app->log) == 32);
        EVENT(NN_CHAT_PHASE, .data.phase = {1, 1, NN_CHAT_IDLE});
        nn_chat_app_poll(app, now += 60001);
        CHECK(s->route == NN_CHAT_HOME);
        EVENT(NN_CHAT_NAV, .data.route = NN_CHAT_SETTINGS);
        FRAME("chatbot-settings");
        const bool dark = !strcmp(theme, "dark");
        const nn_chat_theme_t native_mode = dark ? NN_CHAT_THEME_DARK : NN_CHAT_THEME_LIGHT;
        EVENT(NN_CHAT_THEME_REPORT, .data.theme = {native_mode, dark});
        lv_obj_scroll_to_view(app->theme_group, LV_ANIM_OFF);
        FRAME(dark ? "settings-theme-dark" : "settings-theme-light");
        lv_obj_t *theme_group = app->theme_group;
        CLICK(CHILD(theme_group, NN_CHAT_THEME_AUTO));
        CHECK(sent.kind == NN_CHAT_SET_THEME && sent.value == NN_CHAT_THEME_AUTO && s->theme == native_mode);
        EVENT(NN_CHAT_CONTROLS);
        FRAME(dark ? "controls-theme-dark" : "controls-theme-light");
        EVENT(NN_CHAT_THEME_REPORT, .data.theme = {NN_CHAT_THEME_AUTO, dark});
        FRAME(dark ? "controls-theme-auto-dark-now" : "controls-theme-auto-light-now");
        lv_obj_t *theme_tile = app->theme_tile;
        theme_group = app->theme_group;
        lv_obj_t *old_page = page(screen);
        if (!vi) {
            // Warm both appearance paths, then compare the same live view after 20 switches.
            nn_chat_apply_appearance(!dark);
            EVENT(NN_CHAT_THEME_REPORT, .data.theme = {NN_CHAT_THEME_AUTO, !dark});
            nn_chat_app_poll(app, now);
            t->render();
            nn_chat_apply_appearance(dark);
            EVENT(NN_CHAT_THEME_REPORT, .data.theme = {NN_CHAT_THEME_AUTO, dark});
            nn_chat_app_poll(app, now);
            t->render();
            lv_mem_monitor_t before, after;
            lv_mem_monitor(&before);
            for (unsigned i = 0; i < 20; ++i) {
                bool appearance = i % 2 ? dark : !dark;
                nn_chat_apply_appearance(appearance);
                EVENT(NN_CHAT_THEME_REPORT, .data.theme = {NN_CHAT_THEME_AUTO, appearance});
                nn_chat_app_poll(app, now);
                t->render();
                CHECK(old_page == page(screen) && theme_group == app->theme_group && theme_tile == app->theme_tile);
            }
            lv_mem_monitor(&after);
            size_t used_before = before.total_size - before.free_size;
            size_t used_after = after.total_size - after.free_size;
            printf("theme heap %dx%d %s: %zu -> %zu live bytes after 20 switches\n",
                   t->width, t->height, theme, used_before, used_after);
            /* TLSF may retain a few padding bytes when a block is reused.
             * Check the live allocation count as well as the byte budget. */
            const size_t allocator_slack = 64;
            CHECK(before.total_size && after.total_size && after.used_cnt == before.used_cnt &&
                  used_after <= used_before + allocator_slack);
        }
        lv_obj_t *dim = lv_obj_create(lv_layer_sys());
        lv_obj_remove_style_all(dim);
        lv_obj_set_size(dim, lv_pct(100), lv_pct(100));
        lv_obj_set_clickable(dim, false);
        lv_obj_set_scrollable(dim, false);
        lv_obj_set_style_bg_color(dim, nn_color(nn_ui_tokens()->bg_scrim), 0);
        lv_obj_set_style_bg_opa(dim, LV_OPA_30, 0); /* Simulated firmware dimmer at 70% brightness. */
        FRAME("controls-theme-dimmed");
        lv_obj_delete(dim);
        CLICK(theme_tile);
        CHECK(sent.kind == NN_CHAT_SET_THEME && sent.value == NN_CHAT_THEME_DARK && s->theme == NN_CHAT_THEME_AUTO);
        EVENT(NN_CHAT_THEME_REPORT, .data.theme = {NN_CHAT_THEME_DARK, true});
        EVENT(NN_CHAT_BACK);
        EVENT(NN_CHAT_THEME_REPORT, .data.theme = {NN_CHAT_THEME_AUTO, dark});
        nn_chat_app_poll(app, now);
        lv_obj_scroll_to_view(app->theme_detail, LV_ANIM_OFF);
        FRAME(dark ? "settings-theme-auto-dark-now" : "settings-theme-auto-light-now");
        TOUCH(400, 8, 400, 145);
        CHECK(s->panel);
        FRAME("controls-settings");
        EVENT(NN_CHAT_BACK);
        nn_chat_app_poll(app, ++now);
        TOUCH(400, 475, 400, 340);
        CHECK(s->launcher && s->route == NN_CHAT_SETTINGS);
        FRAME("launcher-settings");
        EVENT(NN_CHAT_BACK);
        nn_chat_app_poll(app, ++now);
        lv_obj_t *prefs = lv_obj_get_child(page(screen), 1);
        lv_obj_send_event(lv_obj_get_child(lv_obj_get_child(prefs, 0), 0), LV_EVENT_CLICKED, NULL);
        FRAME("chatbot-confirm");
        CHECK(nn_dialog_is_open());
        if (!nn_dialog_is_open()) return failures;
        lv_obj_t *confirm = nn_dialog_active(), *wifi_row = app->wifi_row, *bar = app->bar;
        for (unsigned i = 0; i < 4; ++i) {
            EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_CONNECTED, true, "Studio", "Studio", 3 + i % 2});
            CHECK(!app->dirty);
            nn_chat_app_poll(app, ++now);
            CHECK(nn_dialog_active() == confirm && app->wifi_row == wifi_row && app->bar == bar);
            CHECK(lv_obj_get_style_opa(confirm, 0) == LV_OPA_COVER);
        }
        EVENT(NN_CHAT_ABOUT, .data.about = {"Review panel", "v1"});
        CHECK(app->dirty);
        nn_chat_app_poll(app, ++now);
        CHECK(nn_dialog_active() == confirm && lv_obj_get_style_opa(confirm, 0) == LV_OPA_COVER);
        lv_obj_t *actions = lv_obj_get_child(lv_obj_get_child(nn_dialog_active(), 0), -1);
        lv_obj_send_event(lv_obj_get_child(actions, -1), LV_EVENT_CLICKED, NULL);
        CHECK(!nn_dialog_is_open());
        CHECK(sent.kind == NN_CHAT_SCAN);
        FRAME("wifi-scanning");
        nn_chat_network_t nets[] = {{"Studio", 4, true}, {"Guest", 3, false}, {"Demo Lab", 2, true},
                                    {"Long-network-name-on-floor-00001", 1, true}};
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_NETWORKS, .networks = nets, .count = 4});
        FRAME("wifi-setup");
        TOUCH(400, 8, 400, 145);
        CHECK(s->panel);
        FRAME("controls-wifi-setup");
        TOUCH(340, 235, 340, 235);
        CHECK(!s->panel && !s->confirm && s->route == NN_CHAT_SETUP && s->setup.phase == NN_CHAT_NETWORKS);
        nn_chat_app_poll(app, ++now);
        CLICK(CHILD(CHILD(page(screen), -1), -1));
        FRAME("wifi-advanced");
        TOUCH(400, 8, 400, 145);
        CHECK(!s->panel);
        CHECK(!strcmp(lv_textarea_get_text(FIELD), cfg.server_url));
        KEY("s");
        SUBMIT;
        CHECK(sent.kind == NN_CHAT_SET_SERVER_URL && !strcmp(sent.data.server_url, "wss://server.example/wss"));
        FRAME("wifi-server-saving");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_URL_SAVED, .server_url = sent.data.server_url});
        nn_chat_app_poll(app, ++now);
        CLICK(CHILD(CHILD(page(screen), 0), -1));
        CHECK(sent.kind == NN_CHAT_SCAN);
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_NETWORKS});
        FRAME("wifi-empty");
        CLICK(CHILD(CHILD(page(screen), -1), 1));
        FRAME("wifi-other");
        KEY(LV_SYMBOL_UP);
        KEY("L");
        FRAME("wifi-uppercase");
        KEY(LV_SYMBOL_DOWN);
        KEY("a");
        KEY("b");
        KEY("c");
        KEY(LV_SYMBOL_BACKSPACE);
        SUBMIT;
        FRAME("wifi-hidden-password");
        CHECK(!strcmp(s->setup.selected, "Lab"));
        CLICK(CHILD(CHILD(CHILD(screen, 0), 0), 0));
        nn_chat_app_poll(app, ++now);
        CLICK(CHILD(CHILD(page(screen), 0), -1));
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_NETWORKS, .networks = nets, .count = 4});
        nn_chat_app_poll(app, ++now);
        CLICK(CHILD(CHILD(CHILD(page(screen), 1), 0), 0));
        FRAME("wifi-password");
        CHECK(lv_textarea_get_password_mode(FIELD));
        KEY("d");
        KEY("e");
        KEY("m");
        KEY("o");
        KEY("123");
        KEY("2");
        KEY("0");
        KEY("2");
        KEY("6");
        FRAME("wifi-numbers");
        KEY("#+=");
        FRAME("wifi-symbols");
        KEY("abc");
        EVENT(NN_CHAT_NETWORK, .data.network = {NN_CHAT_OFFLINE, false, NULL, "Studio"});
        FRAME("wifi-masked");
        CLICK(CHILD(CHILD(CHILD(screen, 0), 1), -1));
        CHECK(!lv_textarea_get_password_mode(FIELD));
        FRAME("wifi-visible");
        CLICK(CHILD(CHILD(CHILD(screen, 0), 1), -1));
        SUBMIT;
        CHECK(sent.kind == NN_CHAT_CONNECT && !strcmp(sent.data.connect.password, "demo2026"));
        FRAME("wifi-joining");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_FAILURE, .reason = NN_CHAT_PASSWORD});
        FRAME("wifi-password-error");
        CLICK(CHILD(CHILD(page(screen), -1), -1));
        nn_chat_app_poll(app, ++now);
        CHECK(!*lv_textarea_get_text(FIELD));
        lv_textarea_set_text(FIELD, "sample-only");
        SUBMIT;
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_FAILURE, .reason = NN_CHAT_TIMEOUT});
        FRAME("wifi-timeout");
        EVENT(NN_CHAT_AGAIN);
        EVENT(NN_CHAT_SUBMIT, .data.text = "sample-only");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_WRITE, .percent = 70});
        FRAME("wifi-saving");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_FAILURE, .reason = NN_CHAT_STORAGE});
        FRAME("wifi-storage-error");
        EVENT(NN_CHAT_AGAIN);
        EVENT(NN_CHAT_SUBMIT, .data.text = "sample-only");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_SUCCESS,
                                                .joined = true, .saved = true, .ssid = "Studio"});
        FRAME("wifi-success");
        EVENT(NN_CHAT_CONTINUE);
        CHECK(s->route == NN_CHAT_SETTINGS);
        EVENT(NN_CHAT_ASK);
        EVENT(NN_CHAT_CONFIRM);
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_FAILURE});
        FRAME("wifi-failed");
        EVENT(NN_CHAT_BACK);
        CHECK(sent.kind == NN_CHAT_CANCEL);
        FRAME("wifi-canceling");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_CANCELED});
        CHECK(s->route == NN_CHAT_SETTINGS);
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_LANGUAGE, vi});
        nn_chat_app_poll(app, ++now);
        prefs = lv_obj_get_child(page(screen), 1);
        lv_obj_t *slider = lv_obj_get_child(prefs, 4);
        nn_slider_set_value(slider, 55);
        lv_obj_send_event(slider, LV_EVENT_VALUE_CHANGED, NULL);
        CHECK(!s->pending[NN_CHAT_VOLUME].id);
        lv_obj_send_event(slider, LV_EVENT_READY, NULL);
        CHECK(sent.kind == NN_CHAT_VOLUME && sent.value == 55 && s->volume == 45);
        EVENT(NN_CHAT_REPORT, .data.preference = {NN_CHAT_VOLUME, 50});
        lv_obj_t *languages = lv_obj_get_child(prefs, 6);
        lv_obj_send_event(lv_obj_get_child(languages, !vi), LV_EVENT_CLICKED, NULL);
        CHECK(sent.kind == NN_CHAT_LANGUAGE && sent.value == !vi && s->vi == vi);
        FRAME("chatbot-settings-saving");
        now += 5001;
        FRAME("chatbot-settings-error");
        CHECK(s->volume == 50 && s->vi == vi && s->save_error);
        EVENT(NN_CHAT_SAVE, .data.preference = {NN_CHAT_VOLUME, 45});
        EVENT(NN_CHAT_RESULT, .data.result = {sent.id, true, 45});
        CHECK(!s->save_error && s->volume == 45);
        EVENT(NN_CHAT_OPERATION, .data.operation = NN_CHAT_UPGRADING);
        FRAME("chatbot-upgrade");
        EVENT(NN_CHAT_CONTROLS);
        FRAME("controls-locked");
        TOUCH(340, 235, 340, 235);
        CHECK(s->panel && !s->confirm);
        previous = screen;
        screen = lv_obj_create(NULL);
        lv_screen_load(screen);
        lv_obj_delete(previous);
        cfg.no_saved_wifi = true;
        app = nn_chat_app_create(screen, &mock.hal, &cfg);
        CHECK(app && sent.kind == NN_CHAT_SCAN && nn_chat_app_state(app)->first);
        FRAME("wifi-first-boot");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_NETWORKS, .networks = nets, .count = 4});
        FRAME("wifi-first-list");
        lv_obj_t *area = CHILD(page(screen), 1);
        lv_obj_scroll_to_y(area, lv_obj_get_scroll_bottom(area), LV_ANIM_OFF);
        FRAME("wifi-scrolled");
        CLICK(CHILD(CHILD(area, 0), 3));
        CHECK(nn_chat_app_state(app)->setup.editor == NN_CHAT_SECRET);
        FRAME("wifi-long-name");
        EVENT(NN_CHAT_DISCARD);
        EVENT(NN_CHAT_ADVANCED);
        nn_chat_app_poll(app, ++now);
        char long_url[NN_CHAT_URL_BYTES + 1] = "wss://server.example/";
        size_t prefix = strlen(long_url);
        memset(long_url + prefix, 'a', NN_CHAT_URL_BYTES - prefix);
        long_url[NN_CHAT_URL_BYTES] = 0;
        lv_textarea_set_text(FIELD, long_url);
        KEY("x");
        CHECK(!strcmp(lv_textarea_get_text(FIELD), long_url));
        FRAME("wifi-long-url");
        SUBMIT;
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_FAILURE});
        FRAME("wifi-server-error");
        EVENT(NN_CHAT_AGAIN);
        nn_chat_app_poll(app, ++now);
        CHECK(!strcmp(lv_textarea_get_text(FIELD), cfg.server_url));
        EVENT(NN_CHAT_DISCARD);
        EVENT(NN_CHAT_PICK, .data.index = 1);
        CHECK(sent.kind == NN_CHAT_CONNECT && !*sent.data.connect.password);
        FRAME("wifi-open");
        EVENT(NN_CHAT_PROVISION, .data.setup = {.id = sent.id, .phase = NN_CHAT_SUCCESS,
                                                .joined = true, .saved = true, .ssid = "Guest"});
        EVENT(NN_CHAT_CONTINUE);
        CHECK(nn_chat_app_state(app)->route == NN_CHAT_HOME);
        nn_chat_app_id_t apps[NN_CHAT_APP_YOUTUBE];
        for (unsigned i = 0; i < NN_CHAT_APP_YOUTUBE; i++) apps[i] = (nn_chat_app_id_t)i;
        cfg.apps = apps;
        cfg.no_saved_wifi = false;
        for (unsigned full = 0; full < 2; full++) {
            previous = screen;
            screen = lv_obj_create(NULL);
            lv_screen_load(screen);
            lv_obj_delete(previous);
            cfg.app_count = full ? NN_CHAT_APP_YOUTUBE : 0;
            app = nn_chat_app_create(screen, &mock.hal, &cfg);
            if (!app) return 1;
            s = nn_chat_app_state(app);
            EVENT(NN_CHAT_APPS);
            if (!full) {
                FRAME("launcher-empty");
                continue;
            }
            FRAME("launcher-page-1");
            lv_obj_t *grid = CHILD(screen, 1);
            for (int col = 0; col < 4; col++) {
                lv_obj_t *top = CHILD(CHILD(grid, 0), col);
                lv_obj_t *bottom = CHILD(CHILD(grid, 1), col);
                CHECK(lv_obj_get_x(top) == lv_obj_get_x(bottom));
                CHECK(lv_obj_get_width(top) == lv_obj_get_width(bottom));
            }
            TOUCH(650, 180, 350, 180);
            CHECK(s->app_page == 1 && s->launcher && !s->calendar);
            FRAME("launcher-page-2");
            TOUCH(200, 180, 390, 180);
            CHECK(s->app_page == 0 && s->launcher && !s->panel);
        }
    }
    lv_indev_delete(device);
    nn_ui_set_decimal_mark('.');
    return failures;
}
