#include "sim_home.h"
#include "nn_mock_hal.h"
#include "nn_panel_app.h"
#include "nn_device_card.h"
#include "sim_png.h"

#include <stdio.h>

typedef enum { READY, LOADING, EMPTY, ERROR, OFFLINE, WARNING, PENDING, VI } scenario_t;
static const char *const names[SIM_HOME_SCENE_COUNT] = {
    "home", "home-loading", "home-empty", "home-error", "home-offline", "home-warning", "home-pending", "home-vi",
};
static const char *const tones[] = { "ok", "warning", "critical", "info", "offline" };
static nn_mock_hal_t transport;
static nn_alarm_condition_t alarms[16];
static nn_panel_app_t *app;

const char *sim_home_name(size_t index)
{
    return names[index];
}

bool sim_home_build(lv_obj_t *screen, size_t index)
{
    nn_mock_hal_init(&transport, NULL, 0, 0);
    if(index == LOADING) transport.configuration = NN_MOCK_CONFIG_HOLD;
    if(index == ERROR) transport.configuration = NN_MOCK_CONFIG_ERROR;
    if(index == EMPTY) transport.configuration = NN_MOCK_CONFIG_EMPTY;
    const nn_panel_config_t config = {
        .vi = index == VI, .alarms = alarms, .alarm_capacity = sizeof(alarms) / sizeof(alarms[0]),
    };
    app = nn_panel_app_create(screen, &transport.hal, &config);
    if(!app) return false;
    nn_panel_app_poll(app, 0);
    if(index == OFFLINE || index == VI) {
        nn_mock_hal_link(&transport, false);
        nn_panel_app_poll(app, 0);
        sim_home_poll(30000);
    }
    if(index == WARNING) {
        nn_mock_hal_humidity(&transport, true);
        nn_panel_app_poll(app, 0);
    }
    if(index == PENDING) {
        const nn_hal_request_t tx = { .kind = NN_HAL_SEND_COMMAND, .data.command = {
            .id = "specimen-fan", .device_id = "warehouse.fan", .at = NN_MOCK_START, .desired = { .has_power = true, .power = true },
        }};
        transport.hal.send(transport.hal.context, &tx);
        nn_panel_app_poll(app, 0);
    }
    return true;
}

void sim_home_poll(uint32_t elapsed)
{
    nn_mock_hal_advance(&transport, elapsed);
    nn_panel_app_poll(app, (uint32_t)(transport.now.at - NN_MOCK_START));
}

static void string(FILE *file, const char *text)
{
    fputc('"', file);
    while(text && *text) {
        if(*text == '"' || *text == '\\') fputc('\\', file);
        if(*text == '\n') fputs("\\n", file);
        else fputc(*text, file);
        text++;
    }
    fputc('"', file);
}

static void rect(FILE *file, lv_obj_t *object)
{
    if(!object) { fputs("null", file); return; }
    lv_area_t area;
    lv_obj_get_coords(object, &area);
    fprintf(file, "[%d,%d,%d,%d]", (int)area.x1, (int)area.y1,
            (int)lv_area_get_width(&area), (int)lv_area_get_height(&area));
}

static const char *text(lv_obj_t *label)
{
    return label ? lv_label_get_text(label) : "";
}

static void measure_card(FILE *file, lv_obj_t *card, const uint16_t *frame, int32_t width, int32_t height)
{
    lv_obj_t *reading = lv_obj_get_child(card, 2);
    lv_obj_t *unit = lv_obj_get_child(reading, 1);
    lv_obj_t *status = lv_obj_get_child(card, 3);
    fputs("{\"rect\":", file);
    rect(file, card);
    fputs(",\"title\":", file); string(file, text(lv_obj_get_child(card, 1)));
    fputs(",\"reading\":", file); string(file, text(lv_obj_get_child(reading, 0)));
    fputs(",\"unit\":", file); string(file, lv_obj_is_hidden(unit) ? "" : text(unit));
    fputs(",\"status\":", file); string(file, tones[nn_device_card_get_status(card)]);
    lv_obj_t *status_label = lv_obj_get_child(status, 1);
    fputs(",\"words\":", file); string(file, text(status_label));
    fprintf(file, ",\"statusHeight\":%d", (int)lv_obj_get_height(status_label));
    fprintf(file, ",\"interactive\":%s,\"pending\":%s,\"radius\":%d,\"border\":%d",
            lv_obj_is_clickable(card) ? "true" : "false",
            nn_device_card_get_pending(card) ? "true" : "false",
            (int)lv_obj_get_style_radius(card, LV_PART_MAIN), (int)lv_obj_get_style_border_width(card, LV_PART_MAIN));
    lv_area_t area;
    lv_obj_get_coords(card, &area);
    const int32_t x = area.x1 + lv_area_get_width(&area) / 2;
    const int32_t y = area.y1 + lv_obj_get_style_border_width(card, LV_PART_MAIN);
    if(x >= 0 && x < width && y >= 0 && y < height) {
        const uint16_t pixel = frame[(size_t)y * (size_t)width + (size_t)x];
        fprintf(file, ",\"surface\":%u", (unsigned)pixel);
    }
    fputc('}', file);
}

int sim_home_measure(const char *path, const uint16_t *frame, int32_t width, int32_t height)
{
    const nn_home_t *home = nn_panel_app_home(app);
    const nn_shell_renderer_t *shell = nn_panel_app_shell(app);
    FILE *file = fopen(path, "w");
    if(!file) return 1;
    fprintf(file, "{\"width\":%d,\"height\":%d,\"bar\":", (int)width, (int)height);
    rect(file, shell->bar);
    fputs(",\"rail\":", file); rect(file, shell->rail);
    fputs(",\"banner\":", file); rect(file, shell->alarm.banner);
    fputs(",\"bannerText\":", file);
    lv_obj_t *banner = shell->alarm.banner;
    string(file, banner ? text(lv_obj_get_child(lv_obj_get_child(banner, 0), 1)) : "");
    fputs(",\"message\":", file); rect(file, home->message);
    fputs(",\"title\":", file); string(file, text(home->title));
    fputs(",\"body\":", file); string(file, text(home->body));
    fputs(",\"retry\":", file); rect(file, home->retry);
    fputs(",\"clock\":", file); string(file, text(lv_obj_get_child(shell->bar, 0)));
    fputs(",\"cards\":[", file);
    bool first = true;
    if(home->phase == NN_HOME_READY) {
        for(uint32_t r = 0; r < lv_obj_get_child_count(home->root); r++) {
            lv_obj_t *row = lv_obj_get_child(home->root, r);
            for(uint32_t c = 0; c < lv_obj_get_child_count(row); c++) {
                lv_obj_t *card = lv_obj_get_child(lv_obj_get_child(row, c), 0);
                if(!card) continue;
                if(!first) fputc(',', file);
                first = false;
                measure_card(file, card, frame, width, height);
            }
        }
    }
    fputs("],\"placeholders\":[", file);
    first = true;
    if(home->phase == NN_HOME_LOADING) {
        for(uint32_t r = 0; r < lv_obj_get_child_count(home->root); r++) {
            lv_obj_t *row = lv_obj_get_child(home->root, r);
            for(uint32_t c = 0; c < lv_obj_get_child_count(row); c++) {
                if(!first) fputc(',', file);
                first = false;
                rect(file, lv_obj_get_child(lv_obj_get_child(row, c), 0));
            }
        }
    }
    fputs("]}\n", file);
    return fclose(file) == 0 ? 0 : 1;
}
