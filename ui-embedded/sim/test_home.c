#include "nn_panel_app.h"
#include "nn_hal_lvgl.h"
#include "nn_device_card.h"
#include "nn_dialog.h"
#include "nn_mock_hal.h"

#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
static uint32_t runtime_tick;
static uint16_t frame[1024 * 600];
static uint16_t draw[1024 * 40];
static nn_model_id_t opened;
static nn_shell_destination_t destination;

static uint32_t ticks(void) { return runtime_tick; }

static void wait_ms(uint32_t elapsed)
{
    for(uint32_t ms = 0; ms < elapsed; ms += 10) {
        runtime_tick += 10;
        lv_timer_handler();
    }
}

static void check(bool value, const char *what)
{
    checks++;
    if(!value) {
        failures++;
        fprintf(stderr, "FAIL Home: %s\n", what);
    }
}

static void open_area(nn_model_id_t id, void *context) { (void)context; opened = id; }
static void open_destination(nn_shell_destination_t next, void *context) { (void)context; destination = next; }

/* A new object may get the address of the old one, so identity is counted and not compared. */
static void count_delete(lv_event_t *event) { ++*(unsigned *)lv_event_get_user_data(event); }

static bool has_text(lv_obj_t *object, const char *text)
{
    if(lv_obj_check_type(object, &lv_label_class) && strstr(lv_label_get_text(object), text)) return true;
    for(uint32_t i = 0; i < lv_obj_get_child_count(object); i++)
        if(has_text(lv_obj_get_child(object, (int32_t)i), text)) return true;
    return false;
}

static void tap(nn_mock_hal_t *mock, lv_obj_t *object)
{
    lv_obj_update_layout(object);
    lv_area_t area;
    lv_obj_get_coords(object, &area);
    mock->touch = (nn_hal_touch_t){ (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2, true };
    wait_ms(100);
    mock->touch.pressed = false;
    wait_ms(100);
}

static const char *reading(lv_obj_t *card)
{
    return lv_label_get_text(lv_obj_get_child(lv_obj_get_child(card, 2), 0));
}

static bool left_of(lv_obj_t *a, lv_obj_t *b)
{
    lv_area_t left, right;
    lv_obj_update_layout(a);
    lv_obj_get_coords(a, &left);
    lv_obj_get_coords(b, &right);
    return left.x1 < right.x1;
}

static void tests(int32_t width, int32_t height, const nn_tokens_t *tokens)
{
    nn_mock_hal_t mock;
    nn_mock_hal_init(&mock, frame, width, height);
    nn_hal_set_backlight(&mock.hal, 130);
    check(mock.brightness == 100, "backlight bridge clamps percentages");
    const nn_hal_flush_t flush = { .x = 1, .y = 1, .width = 2, .height = 2, .stride_bytes = 6,
                                   .rgb565 = (const uint8_t *)(const uint16_t[]){ 1, 2, 99, 3, 4, 99 } };
    mock.hal.flush(mock.hal.context, &flush);
    check(frame[width + 1] == 1 && frame[width + 2] == 2 && frame[2 * width + 1] == 3 && frame[2 * width + 2] == 4,
          "mock flush honors offset and row stride");

    lv_display_t *display = lv_display_create(width, height);
    lv_display_set_buffers(display, draw, NULL, sizeof(draw), LV_DISPLAY_RENDER_MODE_PARTIAL);
    nn_hal_display_binding_t binding = { &mock.hal, 0 };
    nn_hal_bind_display(display, &binding);
    lv_indev_t *input = nn_hal_bind_touch(display, &mock.hal);
    nn_ui_init(tokens);
    nn_alarm_condition_t alarms[8];
    const nn_panel_config_t config = { .alarms = alarms, .alarm_capacity = sizeof(alarms) / sizeof(alarms[0]),
                                       .open_area = open_area, .open_destination = open_destination };
    lv_obj_t *screen = lv_display_get_screen_active(display);
    nn_panel_app_t *app = nn_panel_app_create(screen, &mock.hal, &config);
    const nn_home_t *home = nn_panel_app_home(app);
    check(home->phase == NN_HOME_LOADING && home->first_placeholder, "boot renders loading placeholders");
    mock.configuration = NN_MOCK_CONFIG_HOLD;
    nn_panel_app_poll(app, 0);
    mock.configuration = NN_MOCK_CONFIG_READY;
    nn_mock_hal_snapshot(&mock, mock.last_request_id + 1);
    nn_panel_app_poll(app, 0);
    check(home->phase == NN_HOME_LOADING, "a stale snapshot cannot settle the current request");
    nn_mock_hal_snapshot(&mock, mock.last_request_id);
    nn_panel_app_poll(app, 0);
    check(home->phase == NN_HOME_READY && home->count == 6, "P1 snapshot produces six Home areas");
    lv_obj_t *first = home->areas[0].card;
    lv_obj_t *second = home->areas[1].card;
    check(strcmp(reading(first), "24") == 0 && strcmp(reading(second), "55") == 0, "initial cards show their primary readings");
    if(height == 480) {
        lv_obj_t *content = lv_obj_get_parent(home->root);
        lv_obj_update_layout(content);
        lv_obj_scroll_to_y(content, lv_obj_get_scroll_bottom(content), LV_ANIM_OFF);
        lv_area_t last, bar;
        lv_obj_get_coords(home->areas[5].card, &last);
        lv_obj_get_coords(nn_panel_app_shell(app)->bar, &bar);
        check(last.y2 < height && bar.y1 == 0 && lv_obj_get_scroll_y(content) > 0,
              "the compact grid scrolls its last area into view while the status bar stays fixed");
        lv_obj_scroll_to_y(content, 0, LV_ANIM_OFF);
        lv_area_t left, right;
        lv_obj_get_coords(first, &left);
        lv_obj_get_coords(second, &right);
        const int32_t x = (left.x2 + right.x1) / 2, y = (left.y1 + left.y2) / 2;
        for(int32_t step = 0; step <= 4; step++) {
            mock.touch = (nn_hal_touch_t){ x, y - 15 * step, true };
            wait_ms(50);
        }
        wait_ms(200);
        mock.touch.pressed = false;
        wait_ms(100);
        check(right.x1 > left.x2 + 1 && lv_obj_get_scroll_y(content) > 20, "a drag from between two areas scrolls Home");
        lv_obj_scroll_to_y(content, 0, LV_ANIM_OFF);
    }
    nn_mock_hal_emit(&mock, (nn_hal_event_t){ .kind = NN_HAL_DEVICE_REPORT, .data.report = {
        .type = NN_MODEL_DEVICE_REPORT_TYPE, .device_id = "server-room.temp",
        .reported = { .at = NN_MOCK_START - 1, .has_reading = true,
                      .reading = { .has_temperature = true, .temperature = 99.0f } },
    }});
    nn_panel_app_poll(app, 0);
    check(strcmp(reading(first), "24") == 0, "a stale report cannot replace the last confirmed reading");
    opened = NULL;
    tap(&mock, first);
    check(opened && strcmp(opened, "server-room") == 0 && mock.commands == 0, "native touch opens the area without sending a device command");

    nn_mock_hal_humidity(&mock, true);
    nn_panel_app_poll(app, 0);
    check(home->areas[0].card == first && left_of(first, second) &&
          nn_device_card_get_status(second) == NN_DEVICE_CARD_STATUS_WARNING && strcmp(reading(second), "72") == 0,
          "a warning and report update in place without moving the area");
    nn_panel_app_enter_home(app);
    lv_obj_update_layout(home->root);
    check(left_of(home->areas[1].card, home->areas[0].card), "Home re-entry sorts warnings above normal areas");

    nn_mock_hal_advance(&mock, 1);
    nn_mock_hal_link(&mock, false);
    nn_panel_app_poll(app, 1);
    nn_mock_hal_advance(&mock, 30000);
    nn_panel_app_poll(app, 30001);
    check(nn_device_card_get_status(home->areas[1].card) == NN_DEVICE_CARD_STATUS_OFFLINE &&
          strcmp(reading(home->areas[1].card), "72") == 0 && nn_panel_app_shell(app)->alarm.banner,
          "offline Home preserves reports and displays the link warning");
    destination = NN_SHELL_HOME;
    lv_obj_t *alarm_button = lv_obj_get_child(lv_obj_get_child(nn_panel_app_shell(app)->bar, 1), 0);
    tap(&mock, alarm_button);
    check(destination == NN_SHELL_ALARMS, "the status bar sends Alarms navigation intent while offline");

    lv_obj_t *banner = nn_panel_app_shell(app)->alarm.banner;
    unsigned deleted = 0;
    lv_obj_add_event_cb(banner, count_delete, LV_EVENT_DELETE, &deleted);
    nn_shell_renderer_t *shell = (nn_shell_renderer_t *)nn_panel_app_shell(app);
    const size_t alarms_before = nn_panel_app_shell(app)->alarm.banner_count;
    lv_area_t place;
    lv_obj_update_layout(banner);
    lv_obj_get_coords(banner, &place);
    mock.touch = (nn_hal_touch_t){ (place.x1 + place.x2) / 2, (place.y1 + place.y2) / 2, true };
    wait_ms(100);
    nn_hal_event_t extra = { .kind = NN_HAL_ALARM, .data.alarm = {
        .type = NN_MODEL_ALARM_EVENT_TYPE, .kind = NN_MODEL_ALARM_KIND_RAISE, .at = mock.now.at,
        .has_id = true, .id = "filter", .has_level = true, .level = NN_MODEL_ALARM_LEVEL_WARNING,
        .has_title = true, .title = { "Filter is due", NULL },
    }};
    nn_mock_hal_emit(&mock, extra);
    nn_panel_app_poll(app, 30001);
    check(nn_panel_app_shell(app)->alarm.banner && !deleted && nn_panel_app_shell(app)->alarm.count == alarms_before + 1,
          "the banner outlives a press while another alarm arrives");
    shell->vi = true;
    nn_app_shell_render(shell, NULL);
    nn_app_shell_render(shell, NULL); /* Nothing new here, but the banner still waits. */
    check(!deleted, "the banner outlives a press while the language changes");
    mock.touch.pressed = false;
    wait_ms(100); /* Only LVGL runs: the host renders nothing. */
    check(shell->alarm.banner_count == alarms_before + 1 && deleted == 1 && !shell->alarm.banner_late &&
          has_text(shell->alarm.banner, u8"c\u1EA3nh b\u00E1o"), "the release alone paints the new alarm in the new language");

    /* A finger that never lifts, and after it a new press, which counts from its own start. */
    for(int round = 0; round < 2; round++) {
        deleted = 0;
        lv_obj_add_event_cb(shell->alarm.banner, count_delete, LV_EVENT_DELETE, &deleted);
        mock.touch.pressed = true;
        wait_ms(100);
        shell->vi = !shell->vi;
        nn_app_shell_render(shell, NULL);
        nn_app_shell_render(shell, NULL); /* Only the language differs, and this render does not see it any more. */
        wait_ms(NN_PRESS_HOLD_MS - 500);
        check(!deleted, "the banner waits for a long press");
        if(!round) wait_ms(1000);
        else {
            mock.touch.pressed = false;
            wait_ms(100);
        }
        check(deleted == 1 && !shell->alarm.banner_late, "a stuck press holds the banner for a while only");
        mock.touch.pressed = false;
        wait_ms(100);
    }
    shell->vi = false;
    nn_app_shell_render(shell, NULL);
    extra.data.alarm.kind = NN_MODEL_ALARM_KIND_CLEAR;
    extra.data.alarm.at = mock.now.at;
    nn_mock_hal_emit(&mock, extra);

    nn_mock_hal_link(&mock, true);
    nn_panel_app_poll(app, 30001);
    check(nn_device_card_get_status(home->areas[1].card) == NN_DEVICE_CARD_STATUS_WARNING, "recovery reveals the live area status");

    nn_hal_request_t command = { .kind = NN_HAL_SEND_COMMAND, .data.command = {
        .id = "test-fan", .device_id = "warehouse.fan", .at = mock.now.at, .desired = { .has_power = true, .power = true },
    }};
    check(mock.hal.send(mock.hal.context, &command), "mock transport accepts a P1 command");
    nn_panel_app_poll(app, 30001);
    check(!nn_device_card_get_pending(home->areas[5].card) && strcmp(reading(home->areas[5].card), "19") == 0,
          "pending fan command never changes the warehouse overview reading");
    nn_mock_hal_advance(&mock, 900);
    nn_panel_app_poll(app, 30901);
    check(mock.devices[6].reported.controls.power && strcmp(reading(home->areas[5].card), "19") == 0,
          "an acknowledged fan command changes its report without changing the area temperature");

    nn_mock_hal_emit(&mock, (nn_hal_event_t){ .kind = NN_HAL_ALARM, .data.alarm = {
        .type = NN_MODEL_ALARM_EVENT_TYPE, .kind = NN_MODEL_ALARM_KIND_RAISE, .at = mock.now.at,
        .has_id = true, .id = "temperature", .has_level = true, .level = NN_MODEL_ALARM_LEVEL_CRITICAL,
        .has_area_id = true, .area_id = "server-room", .has_title = true, .title = { "High temperature", NULL },
    }});
    nn_panel_app_poll(app, 30901);
    lv_obj_t *dialog = nn_dialog_active();
    check(dialog != NULL, "critical alarm appears above Home");
    nn_mock_hal_emit(&mock, (nn_hal_event_t){ .kind = NN_HAL_ALARM, .data.alarm = {
        .type = NN_MODEL_ALARM_EVENT_TYPE, .kind = NN_MODEL_ALARM_KIND_CLEAR, .at = mock.now.at,
        .has_id = true, .id = "temperature",
    }});
    nn_panel_app_poll(app, 30901);
    dialog = nn_dialog_active();
    check(dialog != NULL, "clearing the source preserves the unacknowledged critical modal");
    lv_obj_t *ack = lv_obj_get_child(lv_obj_get_child(lv_obj_get_child(dialog, 0), -1), 0);
    tap(&mock, ack);
    check(mock.acknowledgments == 1 && !nn_dialog_is_open(), "acknowledgment uses the typed HAL send interface");

    mock.configuration = NN_MOCK_CONFIG_EMPTY;
    nn_panel_app_retry(app);
    nn_panel_app_poll(app, 30901);
    check(home->phase == NN_HOME_EMPTY && home->count == 0 && home->message, "empty snapshot shows the controller setup message");
    mock.configuration = NN_MOCK_CONFIG_ERROR;
    nn_panel_app_retry(app);
    nn_panel_app_poll(app, 30901);
    check(home->phase == NN_HOME_ERROR && home->retry, "configuration error offers retry");
    mock.configuration = NN_MOCK_CONFIG_HOLD;
    tap(&mock, home->retry);
    check(home->phase == NN_HOME_LOADING && home->first_placeholder, "a real Retry tap re-enters loading");
    nn_mock_hal_advance(&mock, 3000);
    nn_panel_app_poll(app, 33901);
    check(home->phase == NN_HOME_ERROR, "missing snapshot follows monotonic request deadline");
    mock.configuration = NN_MOCK_CONFIG_READY;
    nn_mock_hal_advance(&mock, 5000);
    nn_panel_app_poll(app, 38901);
    nn_panel_app_poll(app, 38901);
    check(home->phase == NN_HOME_READY && mock.requests >= 5, "background retry reloads Home");
    mock.now.utc_offset_minutes = 420;
    nn_panel_app_poll(app, 38901);
    lv_obj_t *clock = lv_obj_get_child(nn_panel_app_shell(app)->bar, 0);
    check(strncmp(lv_label_get_text(clock), "21:30", 5) == 0, "clock applies the HAL wall-time offset");
    lv_indev_delete(input);
    lv_display_delete(display);
}

int main(void)
{
    lv_init();
    lv_tick_set_cb(ticks);
    tests(1024, 600, &nn_tokens_dark_7in);
    tests(800, 480, &nn_tokens_light_4in3);
    printf("%s Home: %u HAL and screen checks, %u failed\n", failures ? "FAIL" : "ok ", checks, failures);
    return failures ? 1 : 0;
}
