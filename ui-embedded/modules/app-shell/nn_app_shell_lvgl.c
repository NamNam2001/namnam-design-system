#include "nn_app_shell_lvgl.h"
#include "nn_connection_lvgl.h"
#include "nn_module_format.h"
#include "nn_nav_rail.h"
#include "nn_status_bar.h"

#include <stdio.h>

static const nn_model_localized_text_t names[] = {
    { "Home", u8"Trang ch\u1EE7" }, { "Alarms", u8"C\u1EA3nh b\u00E1o" },
    { "Devices", u8"Thi\u1EBFt b\u1ECB" }, { "Settings", u8"C\u00E0i \u0111\u1EB7t" },
};
static const char *const icons[] = { LV_SYMBOL_HOME, LV_SYMBOL_BELL, LV_SYMBOL_LIST, LV_SYMBOL_SETTINGS };

static void select_screen(nn_shell_renderer_t *ui, nn_shell_destination_t screen)
{
    const bool reselected = ui->state->screen == screen;
    const nn_shell_event_t event = { .kind = NN_SHELL_NAVIGATE, .data.destination = screen };
    nn_app_shell_dispatch(ui, &event);
    if(ui->slots.select) ui->slots.select(screen, reselected, ui->slots.context);
}

static void rail_selected(lv_obj_t *rail, uint32_t id, bool reselected, void *context)
{
    (void)rail;
    (void)reselected;
    select_screen(context, (nn_shell_destination_t)id);
}

static void bar_alarms(uint32_t id, void *context)
{
    (void)id;
    select_screen(context, NN_SHELL_ALARMS);
}

static void banner_alarms(lv_event_t *event)
{
    select_screen(lv_event_get_user_data(event), NN_SHELL_ALARMS);
}

static void acknowledge(nn_model_id_t id, void *context)
{
    nn_shell_renderer_t *ui = context;
    const nn_model_timestamp_t at = ui->slots.now ? ui->slots.now(ui->slots.context) : ui->state->clock;
    const nn_shell_event_t event = { .kind = NN_SHELL_ALARM, .data.alarm = {
        .type = NN_MODEL_ALARM_EVENT_TYPE, .kind = NN_MODEL_ALARM_KIND_ACKNOWLEDGE, .has_id = true, .id = id, .at = at,
    }};
    if(ui->slots.send_ack && !ui->slots.send_ack(&event.data.alarm, ui->slots.context)) {
        nn_app_shell_render(ui, NULL);
        return;
    }
    nn_app_shell_dispatch(ui, &event);
}

static void alarm_time(char *text, size_t capacity, nn_model_timestamp_t at, void *context)
{
    const nn_shell_renderer_t *ui = context;
    ui->slots.alarm_time_text(text, capacity, at, ui->slots.context);
}

void nn_app_shell_bind(nn_shell_renderer_t *ui, nn_app_shell_t *state, const nn_shell_slots_t *slots)
{
    *ui = (nn_shell_renderer_t){ .state = state, .slots = *slots, .alarm.slots = {
        .owner = slots->owner, .banner_slot = slots->banner_slot, .history_slot = slots->history_slot,
        .acknowledge = acknowledge, .open_alarms = banner_alarms,
        .format_time = slots->alarm_time_text ? alarm_time : NULL, .context = ui,
    }};
    if(slots->bar_slot) ui->bar = nn_status_bar_create(slots->bar_slot);
    nn_app_shell_render(ui, NULL);
}

static void render_bar(nn_shell_renderer_t *ui, nn_shell_view_t view)
{
    nn_status_bar_item_t items[2];
    size_t count = 0;
    char clock[96], alarms[48];
    if(ui->slots.clock_text) ui->slots.clock_text(clock, sizeof(clock), view.clock, ui->vi, ui->slots.context);
    else nn_module_hm(clock, sizeof(clock), view.clock);
    nn_status_bar_set_time(ui->bar, clock);
    if(view.alarms.count) {
        const bool critical = view.alarms.highest == NN_MODEL_ALARM_LEVEL_CRITICAL;
        const char *name = critical ? (ui->vi ? u8"nghi\u00EAm tr\u1ECDng" : "critical")
                                    : (ui->vi ? u8"c\u1EA3nh b\u00E1o" : "warning");
        snprintf(alarms, sizeof(alarms), "%zu %s", view.alarms.count, name);
        items[count++] = (nn_status_bar_item_t){
            .id = 1, .icon = critical ? LV_SYMBOL_CLOSE : LV_SYMBOL_WARNING, .label = alarms,
            .status = critical ? NN_STATUS_BAR_STATUS_CRITICAL : NN_STATUS_BAR_STATUS_WARNING,
            .on_tap = bar_alarms, .context = ui,
        };
    }
    nn_connection_bar_item(&items[count++], 2, view.connection, ui->vi);
    nn_status_bar_set_items(ui->bar, items, count);
}

static void render_rail(nn_shell_renderer_t *ui, nn_shell_view_t view)
{
    if(!ui->rail || ui->rail_localized != ui->vi) {
        if(ui->rail) lv_obj_delete(ui->rail);
        ui->rail = nn_nav_rail_create(ui->slots.rail_slot, rail_selected, ui);
        for(uint32_t i = 0; i < NN_SHELL_DESTINATIONS; i++)
            nn_nav_rail_add(ui->rail, i, icons[i], nn_module_text(names[i], ui->vi));
        ui->rail_localized = ui->vi;
    }
    nn_nav_rail_set_current(ui->rail, (uint32_t)view.screen);
    nn_nav_rail_set_badge(ui->rail, NN_SHELL_ALARMS, (int32_t)view.alarms.count,
                         view.alarms.highest == NN_MODEL_ALARM_LEVEL_CRITICAL ? NN_BADGE_TONE_CRITICAL : NN_BADGE_TONE_NEUTRAL);
}

void nn_app_shell_render(nn_shell_renderer_t *ui, const nn_model_alarm_event_t *event)
{
    const nn_shell_view_t view = nn_app_shell_view(ui->state);
    if(ui->bar) render_bar(ui, view);
    if(ui->slots.rail_slot) render_rail(ui, view);
    if(ui->slots.connection_dot) nn_connection_render_dot(ui->slots.connection_dot, view.connection, ui->vi);
    nn_alarm_render(&ui->alarm, &ui->state->center, event, ui->vi);
    if(ui->slots.changed) ui->slots.changed(view, ui->slots.context);
}

nn_alarm_change_t nn_app_shell_dispatch(nn_shell_renderer_t *ui, const nn_shell_event_t *event)
{
    const nn_alarm_change_t change = nn_app_shell_reduce(ui->state, event);
    nn_app_shell_render(ui, event->kind == NN_SHELL_ALARM ? &event->data.alarm : NULL);
    return change;
}

nn_alarm_change_t nn_app_shell_replay(nn_shell_renderer_t *ui, const nn_shell_event_t *events, size_t count)
{
    const nn_shell_destination_t screen = ui->state->screen;
    nn_app_shell_init(ui->state, ui->state->center.alarms, ui->state->center.capacity);
    ui->state->screen = screen;
    nn_alarm_change_t replayed = NN_ALARM_APPLIED;
    for(size_t i = 0; i < count; i++) {
        if(nn_app_shell_reduce(ui->state, &events[i]) == NN_ALARM_FULL) replayed = NN_ALARM_FULL;
    }
    if(ui->alarm.toast) lv_obj_delete(ui->alarm.toast);
    ui->alarm.rendered = false;
    nn_app_shell_render(ui, NULL);
    return replayed;
}
