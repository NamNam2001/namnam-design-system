#include "nn_alarm_center_lvgl.h"
#include "nn_banner.h"
#include "nn_module_format.h"
#include "nn_dialog.h"
#include "nn_list.h"
#include "nn_toast.h"

#include <stdio.h>
#include <string.h>

static const nn_model_localized_text_t levels[] = {
    { "Warning", u8"C\u1EA3nh b\u00E1o" }, { "Critical", u8"Nghi\u00EAm tr\u1ECDng" },
};
static const nn_model_localized_text_t events[] = {
    { "Raised", u8"Ph\u00E1t sinh" }, { "Back to normal", u8"Tr\u1EDF l\u1EA1i b\u00ECnh th\u01B0\u1EDDng" },
    { "Acknowledged", u8"\u0110\u00E3 x\u00E1c nh\u1EADn" }, { "Info", u8"Th\u00F4ng tin" },
};

static const char *glyph(nn_model_alarm_level_t level)
{
    return level == NN_MODEL_ALARM_LEVEL_CRITICAL ? LV_SYMBOL_CLOSE : LV_SYMBOL_WARNING;
}

static const char *history_icon(const nn_alarm_log_t *line)
{
    if(line->kind == NN_ALARM_LOG_RAISED) return glyph(line->level);
    if(line->kind == NN_ALARM_LOG_INFO) return LV_SYMBOL_BELL;
    return LV_SYMBOL_OK;
}

static void forget(lv_event_t *event)
{
    lv_obj_t **handle = lv_event_get_user_data(event);
    *handle = NULL;
}

static void track(lv_obj_t **handle, lv_obj_t *object)
{
    *handle = object;
    if(object) lv_obj_add_event_cb(object, forget, LV_EVENT_DELETE, handle);
}

static void acknowledgment(nn_dialog_result_t result, void *context)
{
    nn_alarm_renderer_t *ui = context;
    if(result == NN_DIALOG_RESULT_CONFIRMED && ui->slots.acknowledge)
        ui->slots.acknowledge(ui->dialog_snapshot.record.id, ui->slots.context);
}

static void format_time(const nn_alarm_renderer_t *ui, char *text, size_t capacity, nn_model_timestamp_t at)
{
    if(ui->slots.format_time) ui->slots.format_time(text, capacity, at, ui->slots.context);
    else nn_module_hm(text, capacity, at);
}

static bool same_condition(const nn_alarm_condition_t *a, const nn_alarm_condition_t *b, bool vi)
{
    return a->record.id == b->record.id && a->record.at == b->record.at && a->record.level == b->record.level &&
           a->active == b->active && a->cleared_at == b->cleared_at && a->acked_at == b->acked_at &&
           strcmp(nn_module_text(a->record.title, vi), nn_module_text(b->record.title, vi)) == 0 &&
           a->record.has_body == b->record.has_body &&
           (!a->record.has_body || strcmp(nn_module_text(a->record.body, vi), nn_module_text(b->record.body, vi)) == 0) &&
           a->record.has_source == b->record.has_source &&
           (!a->record.has_source || strcmp(nn_module_text(a->record.source, vi), nn_module_text(b->record.source, vi)) == 0);
}

static void render_dialog(nn_alarm_renderer_t *ui, nn_alarm_view_t view, bool vi, bool refresh)
{
    const nn_alarm_condition_t *alarm = view.dialog;
    if(alarm && ui->dialog && !refresh && ui->waiting == view.waiting && same_condition(alarm, &ui->dialog_snapshot, vi))
        return;
    if(ui->dialog) nn_dialog_close(ui->dialog);
    if(!alarm) return;
    /* A critical alarm takes the modal slot without activating the previous dialog's action. */
    nn_dialog_close(nn_dialog_active());

    char time[8], meta[224];
    format_time(ui, time, sizeof(time), alarm->record.at);
    const char *source = alarm->record.has_source ? nn_module_text(alarm->record.source, vi) : "";
    snprintf(meta, sizeof(meta), "%s%s%s", time, *source ? " | " : "", source);
    if(!alarm->active) {
        format_time(ui, time, sizeof(time), alarm->cleared_at);
        const size_t offset = strlen(meta);
        snprintf(meta + offset, sizeof(meta) - offset, " | %s %s",
                 vi ? u8"B\u00ECnh th\u01B0\u1EDDng l\u1EA1i l\u00FAc" : "Back to normal at", time);
    }
    if(view.waiting > 1) {
        const size_t offset = strlen(meta);
        snprintf(meta + offset, sizeof(meta) - offset, vi ? " | 1/%zu" : " | 1 of %zu", view.waiting);
    }
    const nn_dialog_config_t config = {
        .status = NN_DIALOG_STATUS_CRITICAL, .icon = LV_SYMBOL_CLOSE,
        .title = nn_module_text(alarm->record.title, vi),
        .body = alarm->record.has_body ? nn_module_text(alarm->record.body, vi) : NULL, .meta = meta,
        .confirm = vi ? u8"X\u00E1c nh\u1EADn" : "Acknowledge", .on_done = acknowledgment, .context = ui,
    };
    ui->dialog_snapshot = *alarm;
    track(&ui->dialog, nn_dialog_create(ui->slots.owner, NULL, &config));
}

static void forget_banner(lv_event_t *event)
{
    nn_alarm_renderer_t *ui = lv_event_get_user_data(event);
    ui->banner = NULL;
    if(ui->banner_late) lv_timer_delete(ui->banner_late);
    ui->banner_late = NULL;
}

static void retry_banner(lv_timer_t *timer);

/* True: a finger is down, and the timer paints the banner after the release. It does not wait for another render. */
static bool postpone_banner(nn_alarm_renderer_t *ui)
{
    if(!ui->banner_late) ui->hold = (nn_press_hold_t){0}; /* Nobody watched the finger since the last wait. */
    if(!nn_press_hold(&ui->hold)) return false;
    if(!ui->banner_late) ui->banner_late = lv_timer_create(retry_banner, LV_DEF_REFR_PERIOD, ui);
    return ui->banner_late != NULL;
}

static void render_banner(nn_alarm_renderer_t *ui, nn_alarm_view_t view, bool vi, bool refresh)
{
    if(!ui->slots.banner_slot) return;
    const nn_alarm_condition_t *alarm = view.banner;
    refresh |= ui->banner_late != NULL;
    lv_obj_set_hidden(ui->slots.banner_slot, alarm == NULL);
    if(alarm && ui->banner && !refresh && ui->banner_count == view.count && same_condition(alarm, &ui->banner_snapshot, vi))
        return;
    if(alarm && ui->banner && postpone_banner(ui)) return;
    if(ui->banner) lv_obj_delete(ui->banner);
    if(!alarm) return;
    const bool critical = alarm->record.level == NN_MODEL_ALARM_LEVEL_CRITICAL;
    const char *source = alarm->record.has_source ? nn_module_text(alarm->record.source, vi) : "";
    char title[256], meta[64], action[32], time[8];
    snprintf(title, sizeof(title), "%s%s%s", nn_module_text(alarm->record.title, vi), *source ? " | " : "", source);
    format_time(ui, time, sizeof(time), critical ? alarm->acked_at : alarm->record.at);
    snprintf(meta, sizeof(meta), "%s%s", critical ? (vi ? u8"\u0110\u00E3 x\u00E1c nh\u1EADn " : "Acknowledged ") : "", time);
    snprintf(action, sizeof(action), vi ? "%zu c\xE1\xBA\xA3nh b\xC3\xA1o" : "%zu alarms", view.count);
    const nn_banner_config_t config = {
        .status = critical ? NN_BANNER_STATUS_CRITICAL : NN_BANNER_STATUS_WARNING,
        .title = title, .meta = meta,
        .action = ui->slots.open_alarms ? (view.count > 1 ? action : (vi ? "Xem" : "View")) : NULL,
        .on_action = ui->slots.open_alarms, .context = ui->slots.context,
    };
    ui->banner_snapshot = *alarm;
    ui->banner_count = view.count;
    ui->banner = nn_banner_create(ui->slots.banner_slot, &config);
    if(ui->banner) lv_obj_add_event_cb(ui->banner, forget_banner, LV_EVENT_DELETE, ui);
}

static void retry_banner(lv_timer_t *timer)
{
    nn_alarm_renderer_t *ui = lv_timer_get_user_data(timer);
    render_banner(ui, nn_alarm_center_view(ui->state), ui->vi, true); /* Waits on while the finger is down. */
}

static void render_history(const nn_alarm_renderer_t *ui, const nn_alarm_center_t *state, bool vi)
{
    lv_obj_t *slot = ui->slots.history_slot;
    if(!slot) return;
    lv_obj_clean(slot);
    lv_obj_t *list = nn_list_create(slot);
    nn_list_set_header(list, vi ? u8"L\u1ECBch s\u1EED s\u1EF1 ki\u1EC7n" : "Event history");
    if(!state->history_count) {
        nn_list_item_set_title(nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC),
                               vi ? u8"Ch\u01B0a c\u00F3 s\u1EF1 ki\u1EC7n" : "No events");
    }
    for(size_t i = 0; i < state->history_count; i++) {
        const nn_alarm_log_t *line = nn_alarm_center_history(state, i);
        const char *source = nn_module_text(line->source, vi);
        char title[256], subtitle[128], time[8];
        snprintf(title, sizeof(title), "%s%s%s", nn_module_text(line->title, vi), *source ? " | " : "", source);
        const char *event = nn_module_text(events[line->kind], vi);
        snprintf(subtitle, sizeof(subtitle), "%s%s%s",
                 line->kind != NN_ALARM_LOG_INFO ? nn_module_text(levels[line->level], vi) : "",
                 line->kind != NN_ALARM_LOG_INFO ? " | " : "", event);
        format_time(ui, time, sizeof(time), line->at);
        lv_obj_t *row = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC);
        nn_list_item_set_icon(row, history_icon(line));
        nn_list_item_set_title(row, title);
        nn_list_item_set_subtitle(row, subtitle);
        nn_list_item_set_value(row, time);
    }
}

void nn_alarm_render(nn_alarm_renderer_t *ui, const nn_alarm_center_t *state,
                     const nn_model_alarm_event_t *event, bool vi)
{
    const nn_alarm_view_t view = nn_alarm_center_view(state);
    const bool refresh = !ui->rendered || ui->vi != vi;
    ui->state = state;
    if(view.dialog && ui->toast) lv_obj_delete(ui->toast);
    render_dialog(ui, view, vi, refresh);
    render_banner(ui, view, vi, refresh);
    if(refresh || ui->history_revision != state->history_revision)
        render_history(ui, state, vi);
    if(nn_alarm_center_show_toast(view, event)) {
        const nn_toast_config_t toast = {
            .status = NN_TOAST_STATUS_INFO, .icon = event->has_icon ? LV_SYMBOL_BELL : NULL,
            .text = nn_module_text(event->title, vi), .duration = NN_TOAST_DEFAULT_DURATION,
        };
        lv_obj_t *shown = nn_toast_show(ui->slots.owner, &toast);
        track(&ui->toast, shown);
    }
    ui->waiting = view.waiting;
    ui->count = view.count;
    ui->vi = vi;
    ui->rendered = true;
    ui->history_revision = state->history_revision;
}
