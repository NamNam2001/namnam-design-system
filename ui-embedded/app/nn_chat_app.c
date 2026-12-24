/* Native chatbot shell. Dispatch on the UI task and apply coalesced updates between LVGL callbacks. */
#include "nn_chat_internal.h"
#include "nn_bubble.h"
#include "nn_button.h"
#include "nn_dialog.h"
#include "nn_empty_state.h"
#include "nn_list.h"
#include "nn_parts.h"
#include "nn_progress.h"
#include "nn_chat_keyboard.h"
#include "nn_segmented.h"
#include "nn_slider.h"
#include "nn_status_bar.h"
#include "nn_status_dot.h"
#include "nn_toast.h"
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

enum { CANVAS, BODY, CAPTION, LUNAR_VI, TITLE, CLOCK, TEMP, WEATHER_ICON, NETWORK_ICON, DIVIDER, HORIZONTAL,
       TODAY, FIRST, HEADER_RULE, STYLES };
static lv_style_t *st;

LV_FONT_DECLARE(nn_font_network_28);
LV_FONT_DECLARE(nn_font_lunar_vi_16);
LV_FONT_DECLARE(nn_font_chat_20);
LV_FONT_DECLARE(nn_font_weather_24);
LV_FONT_DECLARE(nn_font_weather_28);
LV_FONT_DECLARE(nn_font_chat_stop_24);

static void styles(const nn_tokens_t *t)
{
    if (!nn_style_array(&st, STYLES)) return;
    nn_surface(st + CANVAS, t->bg_canvas, 0);
    nn_type(st + BODY, t->type_body_size, t->font_weight_regular, t->type_body_line_height, t->text_primary);
    nn_type(st + CAPTION, t->type_caption_size, t->font_weight_regular, t->type_caption_line_height,
            t->text_secondary);
    /* The provisional panel text font does not include the lunar caption's Vietnamese letters. */
    lv_style_set_text_font(st + LUNAR_VI, &nn_font_lunar_vi_16);
    nn_type(st + TITLE, t->type_title_size, t->font_weight_semibold, t->type_title_line_height, t->text_primary);
    nn_type(st + CLOCK, t->type_idle_clock_size, t->font_weight_semibold, t->type_idle_clock_line_height,
            t->text_primary);
    nn_type(st + TEMP, t->type_display_size, t->font_weight_semibold, t->type_display_line_height,
            t->text_primary);
    const lv_font_t *weather_font = t->icon_size_md >= 28 ? &nn_font_weather_28 : &nn_font_weather_24;
    lv_style_set_text_font(st + WEATHER_ICON, weather_font);
    lv_style_set_text_color(st + WEATHER_ICON, nn_color(t->text_primary));
    lv_style_set_text_font(st + NETWORK_ICON, &nn_font_network_28);
    lv_style_set_text_color(st + NETWORK_ICON, nn_color(t->text_secondary));
    lv_style_set_border_width(st + DIVIDER, t->stroke_border);
    lv_style_set_border_color(st + DIVIDER, nn_color(t->border_default));
    lv_style_set_border_side(st + DIVIDER, LV_BORDER_SIDE_LEFT);
    lv_style_set_pad_left(st + DIVIDER, t->space_lg);
    lv_style_set_border_width(st + HORIZONTAL, t->stroke_border);
    lv_style_set_border_color(st + HORIZONTAL, nn_color(t->border_default));
    lv_style_set_border_side(st + HORIZONTAL, LV_BORDER_SIDE_TOP);
    lv_style_set_border_width(st + HEADER_RULE, t->stroke_border);
    lv_style_set_border_color(st + HEADER_RULE, nn_color(t->border_default));
    lv_style_set_border_side(st + HEADER_RULE, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_border_width(st + TODAY, t->stroke_focus);
    lv_style_set_border_color(st + TODAY, nn_color(t->accent_text));
    lv_style_set_radius(st + TODAY, t->radius_sm);
    lv_style_set_text_color(st + FIRST, nn_color(t->text_primary));
    lv_style_set_text_decor(st + FIRST, LV_TEXT_DECOR_UNDERLINE);
}
static lv_obj_t *column(lv_obj_t *p)
{
    lv_obj_t *o = nn_stack(p, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(o, nn_ui_tokens()->space_sm, 0);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    return o;
}
static lv_obj_t *row(lv_obj_t *p)
{
    lv_obj_t *o = nn_stack(p, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(o, nn_ui_tokens()->space_sm, 0);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    return o;
}
static lv_obj_t *scroll(lv_obj_t *p)
{
    lv_obj_t *o = column(p);
    lv_obj_set_flex_grow(o, 1);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    nn_scrolls(o, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_AUTO);
    return o;
}
static lv_obj_t *short_text(lv_obj_t *p, const char *text, int role)
{
    lv_obj_t *l = nn_words(p, text, st + role);
    lv_obj_set_width(l, LV_SIZE_CONTENT);
    return l;
}
static void dot(lv_obj_t *p, nn_status_dot_status_t tone, const char *label)
{
    nn_status_dot_set_status(nn_status_dot_create(p, NN_STATUS_DOT_LAYOUT_INLINE), tone, label);
}
static bot_key_t link_key(const app_t *a)
{
    return a->model.wifi == NN_CHAT_CONNECTED      ? BOT_CONNECTED
           : a->model.wifi == NN_CHAT_RECONNECTING ? BOT_RECONNECTING
                                                   : BOT_OFFLINE;
}
static bot_key_t op_key(const app_t *a)
{
    return a->model.operation == NN_CHAT_ACTIVATING ? BOT_ACTIVATION : BOT_UPGRADE;
}
void nn_chat_update_voice_dot(app_t *a, lv_obj_t *indicator)
{
    const nn_chatbot_t *s = &a->model;
    static const bot_key_t keys[] = {BOT_IDLE,     BOT_CONNECTING, BOT_LISTENING, BOT_THINKING,
                                     BOT_SPEAKING, BOT_RETRYVOICE, BOT_FATAL};
    bot_key_t key = s->operation                ? op_key(a)
                    : s->voice == NN_CHAT_FATAL ? BOT_FATAL
                    : !nn_chat_available(s)     ? BOT_UNREACHABLE
                                                : keys[s->voice];
    nn_status_dot_set_status(indicator,
        key == BOT_FATAL         ? NN_STATUS_DOT_STATUS_CRITICAL
        : key == BOT_UNREACHABLE ? NN_STATUS_DOT_STATUS_OFFLINE
        : key == BOT_RETRYVOICE  ? NN_STATUS_DOT_STATUS_WARNING
                                 : NN_STATUS_DOT_STATUS_OK,
        tr(a, key));
}
lv_obj_t *nn_chat_voice_dot(app_t *a, lv_obj_t *parent)
{
    lv_obj_t *indicator = nn_status_dot_create(parent, NN_STATUS_DOT_LAYOUT_INLINE);
    nn_chat_update_voice_dot(a, indicator);
    return indicator;
}
static void click(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    for (int i = 0; i <= NN_CHAT_TICK; i++)
        if (lv_event_get_target_obj(e) == a->controls[i]) {
            nn_chat_event_t event = {.kind = (nn_chat_event_kind_t)i};
            if (i == NN_CHAT_SUBMIT && a->field) event.data.text = lv_textarea_get_text(a->field);
            nn_chat_app_event(a, &event, a->now);
            return;
        }
}
static lv_obj_t *bind_action(app_t *a, lv_obj_t *b, nn_chat_event_kind_t kind)
{
    a->controls[kind] = b;
    lv_obj_add_event_cb(b, click, LV_EVENT_CLICKED, a);
    return b;
}
static lv_obj_t *button(app_t *a, lv_obj_t *p, bot_key_t key, const char *icon, nn_chat_event_kind_t kind)
{
    lv_obj_t *b = nn_button_create(p);
    nn_button_set_variant(b, kind == NN_CHAT_CONTINUE || kind == NN_CHAT_AGAIN || kind == NN_CHAT_SUBMIT ? NN_BUTTON_VARIANT_PRIMARY
                             : kind == NN_CHAT_BACK                            ? NN_BUTTON_VARIANT_GHOST
                                                                               : NN_BUTTON_VARIANT_SECONDARY);
    nn_button_set_size(b, NN_BUTTON_SIZE_SM);
    nn_button_set_text(b, tr(a, key));
    if (icon) nn_button_set_icon(b, icon);
    return bind_action(a, b, kind);
}
static void done(nn_dialog_result_t result, void *ctx)
{
    app_t *a = ctx;
    a->dialog = NULL;
    nn_chat_app_event(
        a, &(nn_chat_event_t){.kind = result == NN_DIALOG_RESULT_CONFIRMED ? NN_CHAT_CONFIRM : NN_CHAT_DECLINE},
        a->now);
}

static void local_time(char *out, size_t size, uint64_t at, int16_t offset)
{
    int hm = (int)((at / 60000) % 1440);
    hm = (hm + offset + 1440) % 1440;
    snprintf(out, size, "%02d:%02d", hm / 60, hm % 60);
}
static uint32_t local_date(nn_hal_wall_time_t time, struct tm *date)
{
    time_t seconds = (time_t)((int64_t)(time.at / 1000) + time.utc_offset_minutes * 60);
#ifdef _WIN32
    if (gmtime_s(date, &seconds) != 0) return 0;
#else
    if (!gmtime_r(&seconds, date)) return 0;
#endif
    return (uint32_t)((date->tm_year + 1900) * 10000 + (date->tm_mon + 1) * 100 + date->tm_mday);
}
static void temperature(char *dst, size_t n, int v)
{
    if (v == INT_MIN) {
        snprintf(dst, n, "%s", u8"\u2014");
        return;
    }
    char value[24];
    nn_format_number(value, sizeof value, v, 1);
    snprintf(dst, n, "%s %s", value, u8"\u00b0C");
}

static void lunar_date(const app_t *a, char *dst, size_t size)
{
    const nn_chat_lunar_t *date = &a->today;
    char day[4], month[4], year[8], leap[40] = "";
    nn_format_number(day, sizeof day, date->day, 0);
    nn_format_number(month, sizeof month, date->month, 0);
    nn_format_number(year, sizeof year, date->year, 0);
    if (date->leap) snprintf(leap, sizeof leap, " (%s)", tr(a, BOT_LEAP));
    if (a->model.vi)
        snprintf(dst, size, u8"%s: Ng\u00e0y %s th\u00e1ng %s%s, n\u0103m %s", tr(a, DESK_LUNAR), day, month, leap, year);
    else
        snprintf(dst, size, "%s: Month %s%s, day %s, %s", tr(a, DESK_LUNAR), month, leap, day, year);
}

static const struct {
    bot_key_t label;
    const char *icon;
} conditions[] = {
    [NN_CHAT_CLEAR] = {BOT_CLEAR, u8"\uf157"},
    [NN_CHAT_CLEAR_NIGHT] = {BOT_CLEAR, u8"\uf159"},
    [NN_CHAT_PARTLY] = {BOT_PARTLY, u8"\uf172"},
    [NN_CHAT_CLOUD] = {BOT_CLOUDY, u8"\uf15c"},
    [NN_CHAT_FOG] = {BOT_FOG, u8"\ue818"},
    [NN_CHAT_RAIN] = {BOT_RAIN, u8"\uf176"},
    [NN_CHAT_HEAVY_RAIN] = {BOT_HEAVY_RAIN, u8"\uf61f"},
    [NN_CHAT_STORM] = {BOT_STORM, u8"\uebdb"},
    [NN_CHAT_SNOW] = {BOT_SNOW, u8"\ue2cd"},
    [NN_CHAT_UNKNOWN] = {BOT_UNKNOWN, NULL},
};

static const char *const month_names[] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

static const char *weekday_short(const app_t *a, unsigned monday_index)
{
    static const char *const names[][7] = {
        {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"},
        {"T2", "T3", "T4", "T5", "T6", "T7", "CN"}
    };
    return names[a->model.vi][monday_index % 7];
}

static void degrees(char *dst, size_t size, int value)
{
    if (value == INT_MIN) {
        snprintf(dst, size, "-");
        return;
    }
    char number[24];
    nn_format_number(number, sizeof number, value % 10 ? value : value / 10, value % 10 ? 1 : 0);
    snprintf(dst, size, "%s%s", number, u8"\u00b0");
}

static void forecast(app_t *a, const struct tm *date)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const nn_chat_forecast_t *f = &a->model.forecast;
    lv_obj_t *strip = row(a->page);
    lv_obj_add_style(strip, st + HORIZONTAL, 0);
    lv_obj_set_style_pad_top(strip, t->space_sm, 0);
    lv_obj_set_style_pad_column(strip, 0, 0);
    uint32_t next = a->day;
    for (unsigned i = 0; i < NN_CHAT_FORECAST_DAYS; i++) {
        next = nn_chat_next_day(next);
        const nn_chat_forecast_day_t *d = NULL;
        for (unsigned j = 0; j < f->count; j++) if (next && next == f->days[j].date) d = f->days + j;
        lv_obj_t *cell = column(strip);
        lv_obj_set_flex_grow(cell, 1);
        lv_obj_set_style_pad_row(cell, t->space_2xs, 0);
        lv_obj_set_flex_align(cell, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        if (i) {
            lv_obj_add_style(cell, st + DIVIDER, 0);
            lv_obj_set_style_pad_left(cell, 0, 0);
        }
        lv_obj_t *heading = row(cell);
        lv_obj_set_flex_align(heading, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        if (d && conditions[d->sky].icon) short_text(heading, conditions[d->sky].icon, WEATHER_ICON);
        const char *name = d && d->label[0] ? d->label : next ? weekday_short(a, (unsigned)date->tm_wday + i) : "-";
        lv_obj_t *label = short_text(heading, name, CAPTION);
        if (d && d->label[0]) lv_obj_set_style_text_font(label, &nn_font_chat_20, 0);
        lv_obj_set_style_max_width(label, lv_pct(65), 0);
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
        char range[72] = "-";
        if (d) {
            char low[28], high[28];
            degrees(low, sizeof low, d->min);
            degrees(high, sizeof high, d->max);
            snprintf(range, sizeof range, "%s - %s", low, high);
        }
        short_text(cell, range, BODY);
    }
}

static void calendar(app_t *a)
{
    const nn_tokens_t *t = nn_ui_tokens();
    uint32_t ym = !a->day ? 0 : a->model.month ? a->model.month : a->day / 100;
    if (ym != a->dates_key) {
        a->dates_key = nn_chat_month(ym, &a->dates) ? ym : 0;
    }
    if (!a->dates_key) {
        nn_chat_month_header(a, 0, tr(a, DESK_CALENDAR));
        lv_obj_t *empty = column(a->screen);
        lv_obj_set_flex_grow(empty, 1);
        nn_empty_state_create(empty, NN_EMPTY_STATE_EMPTY, LV_SYMBOL_LIST,
                              tr(a, a->day ? BOT_NOLUNAR : BOT_NOTIME), NULL, NULL, NULL, NULL);
        return;
    }
    char title[64];
    if (a->model.vi)
        snprintf(title, sizeof title, "%s %" PRIu32 " / %" PRIu32, tr(a, DESK_MONTH), ym % 100, ym / 100);
    else snprintf(title, sizeof title, "%s %" PRIu32, month_names[ym % 100 - 1], ym / 100);
    nn_chat_month_header(a, ym, title);
    lv_obj_t *table = a->month_grid = column(a->screen);
    lv_obj_set_flex_grow(table, 1);
    lv_obj_set_clickable(table, true);
    lv_obj_set_press_lock(table, true);
    lv_obj_set_style_pad_hor(table, t->space_md, 0);
    lv_obj_set_style_pad_ver(table, t->space_xs, 0);
    lv_obj_set_style_pad_row(table, 0, 0);
    lv_obj_t *labels = row(table);
    lv_obj_set_style_pad_column(labels, 0, 0);
    for (unsigned i = 0; i < 7; i++) {
        lv_obj_t *label = nn_words(labels, weekday_short(a, i), st + CAPTION);
        lv_obj_set_flex_grow(label, 1);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    }
    unsigned end = a->dates.first_weekday + a->dates.count;
    for (unsigned week = 0; week < end; week += 7) {
        lv_obj_t *r = row(table);
        lv_obj_set_flex_grow(r, 1);
        lv_obj_add_style(r, st + HORIZONTAL, 0);
        lv_obj_set_style_pad_column(r, 0, 0);
        for (unsigned i = week; i < week + 7; i++) {
            lv_obj_t *cell = row(r);
            lv_obj_set_flex_grow(cell, 1);
            lv_obj_set_flex_align(cell, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            lv_obj_set_style_pad_column(cell, t->space_xs, 0);
            if (i < a->dates.first_weekday || i >= end) continue;
            const nn_chat_lunar_t *l = &a->dates.days[i - a->dates.first_weekday];
            if (l->date == a->day) lv_obj_add_style(cell, st + TODAY, 0);
            char solar[8], lunar[20];
            nn_format_number(solar, sizeof solar, (int)(l->date % 100), 0);
            if (l->day == 1) snprintf(lunar, sizeof lunar, "1/%u%s", l->month, l->leap ? "*" : "");
            else nn_format_number(lunar, sizeof lunar, (int)l->day, 0);
            short_text(cell, solar, TITLE);
            lv_obj_t *small = short_text(cell, lunar, CAPTION);
            if (l->day == 1) lv_obj_add_style(small, st + FIRST, 0);
        }
    }
}

static void home(app_t *a, const struct tm *date)
{
    const nn_chatbot_t *s = &a->model;
    const nn_chat_lunar_t *l = &s->lunar;
    const nn_chat_weather_t *w = &s->weather;
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_set_style_pad_hor(a->page, t->space_xl, 0);
    lv_obj_set_style_pad_top(a->page, t->space_xs, 0);
    lv_obj_t *main = row(a->page);
    lv_obj_set_flex_grow(main, 1);
    lv_obj_t *left = column(main);
    lv_obj_set_flex_grow(left, 1);
    lv_obj_set_style_pad_row(left, t->space_none, 0);
    char buf[180];
    if (a->day) {
        a->time = nn_words(left, a->hm, st + CLOCK);
        const char *weekday = tr(a, (bot_key_t)(BOT_SUN + date->tm_wday));
        if (s->vi)
            snprintf(buf, sizeof buf, "%s, %d %s %d, %d", weekday, date->tm_mday, tr(a, BOT_MONTH),
                     date->tm_mon + 1, date->tm_year + 1900);
        else {
            snprintf(buf, sizeof buf, "%s, %s %d, %d", weekday, month_names[date->tm_mon], date->tm_mday,
                     date->tm_year + 1900);
        }
        nn_words(left, buf, st + BODY);
    } else
        nn_words(left, tr(a, l->state == NN_CHAT_LOADING ? BOT_SYNCING : BOT_NOTIME), st + TITLE);
    if (a->day && a->today.date == a->day)
        lunar_date(a, buf, sizeof buf);
    else
        snprintf(buf, sizeof buf, "%s", tr(a, BOT_NOLUNAR));
    lv_obj_t *lunar = nn_words(left, buf, st + CAPTION);
    if (s->vi) lv_obj_add_style(lunar, st + LUNAR_VI, 0);
    lv_obj_t *right = column(main);
    lv_obj_set_width(right, lv_pct(45));
    lv_obj_add_style(right, st + DIVIDER, 0);
    lv_obj_set_style_pad_row(right, t->space_2xs, 0);
    lv_obj_set_flex_align(right, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    if (w->state < NN_CHAT_FRESH)
        short_text(right, tr(a, w->state == NN_CHAT_LOADING ? BOT_LOADINGWEATHER : BOT_NOWEATHER), BODY);
    else {
        unsigned sky = (unsigned)w->sky <= NN_CHAT_HEAVY_RAIN ? (unsigned)w->sky : NN_CHAT_UNKNOWN;
        lv_obj_t *current = row(right);
        lv_obj_set_flex_align(current, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        if (conditions[sky].icon) short_text(current, conditions[sky].icon, WEATHER_ICON);
        temperature(buf, sizeof buf, w->current);
        short_text(current, buf, TEMP);
        short_text(right, tr(a, conditions[sky].label), BODY);
        char low[28], high[28];
        bool matches = a->day && a->day == w->date;
        degrees(low, sizeof low, matches ? w->low : INT_MIN);
        degrees(high, sizeof high, matches ? w->high : INT_MIN);
        snprintf(buf, sizeof buf, "%s %s  /  %s %s", tr(a, BOT_LOW), low, tr(a, BOT_HIGH), high);
        short_text(right, buf, CAPTION);
    }
    if (w->state == NN_CHAT_STALE || s->forecast.state == NN_CHAT_STALE) {
        char updated[8];
        local_time(updated, sizeof updated, w->state == NN_CHAT_STALE ? w->updated_ms : s->forecast.updated_ms, a->offset);
        snprintf(buf, sizeof buf, "%s  %s", tr(a, BOT_STALE), updated);
        dot(right, NN_STATUS_DOT_STATUS_WARNING, buf);
    }
    forecast(a, date);
}
static void activity(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_ACTIVITY}, a->now);
}
static void transcript(app_t *a, bool tail, int32_t y)
{
    const nn_chatbot_t *s = &a->model;
    lv_obj_t *log = a->log;
    if (!s->count) {
        lv_obj_t *empty = nn_empty_state_create(log, NN_EMPTY_STATE_EMPTY, LV_SYMBOL_ENVELOPE, tr(a, BOT_EMPTY),
                                                NULL, NULL, NULL, NULL);
        lv_obj_set_flex_align(log, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_center(empty);
        return;
    }
    if (!a->ids[0] || a->ids[0] != s->lines[0].id) {
        lv_obj_clean(log);
        memset(a->ids, 0, sizeof a->ids);
        lv_obj_set_flex_align(log, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    }
    for (uint32_t i = 0; i < s->count; i++) {
        const nn_chat_line_t *l = &s->lines[i];
        if (a->ids[i] == l->id && a->revs[i] == l->rev) continue;
        char role[100];
        snprintf(role, sizeof role, "%s%s%s", l->assistant ? a->assistant_name : tr(a, BOT_YOU), l->final ? "" : "  ",
                 l->final        ? ""
                 : l->incomplete ? tr(a, BOT_INCOMPLETE)
                                 : "...");
        if (a->ids[i])
            nn_bubble_set_message(lv_obj_get_child(log, (int32_t)i), role, l->text);
        else
            nn_bubble_create(log, role, l->text);
        a->ids[i] = l->id;
        a->revs[i] = l->rev;
    }
    lv_obj_update_layout(log);
    lv_obj_scroll_to_y(log, tail ? lv_obj_get_scroll_y(log) + lv_obj_get_scroll_bottom(log) : y, LV_ANIM_OFF);
}
static void chat(app_t *a, bool tail, int32_t y)
{
    const nn_chatbot_t *s = &a->model;
    const nn_tokens_t *t = nn_ui_tokens();
    bool can_stop = nn_chat_active(s) && s->voice != NN_CHAT_CONNECTING && !s->operation;
    lv_obj_set_style_pad_bottom(a->page, t->space_none, 0);
    lv_obj_t *status = row(a->page);
    a->voice_dot = nn_chat_voice_dot(a, status);
    if (can_stop) {
        lv_obj_set_style_pad_ver(status, t->space_2xs, 0);
        bool stopping = s->pending[NN_CHAT_STOP].id != 0;
        lv_obj_t *b = button(a, status, stopping ? BOT_STOPPING : BOT_INTERRUPT,
                             u8"\ue047", NN_CHAT_INTERRUPT);
        lv_obj_set_style_text_font(lv_obj_get_child(b, 0), &nn_font_chat_stop_24, 0);
        if (stopping) {
            lv_obj_t *label = lv_obj_get_child(b, -1);
            nn_button_set_loading(b, true);
            /* Keep Stopping visible and move the standard spinner into the icon slot. */
            lv_obj_set_style_opa(label, LV_OPA_COVER, 0);
            lv_obj_align(lv_obj_get_child(b, -1), LV_ALIGN_LEFT_MID, 0, 0);
        }
    }
    a->log = scroll(a->page);
    lv_obj_add_event_cb(a->log, activity, LV_EVENT_SCROLL, a);
    lv_obj_add_event_cb(a->log, activity, LV_EVENT_PRESSED, a);
    transcript(a, tail, y);
}

static void volume_change(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    int value = nn_slider_get_value(lv_event_get_target_obj(e));
    if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED)
        lv_label_set_text_fmt(a->preview, "%d%%", value);
    else
        nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_SAVE, .data.preference = {NN_CHAT_VOLUME, value}},
                          a->now);
}

void nn_chat_apply_appearance(bool dark)
{
    const nn_tokens_t *active = nn_ui_tokens();
    bool compact = active == &nn_tokens_dark_4in3 || active == &nn_tokens_light_4in3;
    const nn_tokens_t *next = compact ? (dark ? &nn_tokens_dark_4in3 : &nn_tokens_light_4in3)
                                     : (dark ? &nn_tokens_dark_7in : &nn_tokens_light_7in);
    if (active != next) nn_ui_set_tokens(next);
}

const char *nn_chat_theme_label(app_t *a, nn_chat_theme_t mode)
{
    static const bot_key_t names[] = {DESK_DARK, DESK_LIGHT, DESK_AUTO};
    return tr(a, names[mode]);
}

void nn_chat_refresh_theme(app_t *a)
{
    const nn_chatbot_t *s = &a->model;
    const bool pending = s->theme_pending.id != 0;
    const bool disabled = !s->theme_ready || pending || s->operation || s->confirm;
    const char *appearance = tr(a, s->theme_dark ? DESK_DARK_NOW : DESK_LIGHT_NOW);
    if (a->theme_group) {
        nn_segmented_select(a->theme_group, s->theme, false);
        for (int i = NN_CHAT_THEME_DARK; i <= NN_CHAT_THEME_AUTO; ++i)
            lv_obj_set_state(lv_obj_get_child(a->theme_group, i), LV_STATE_DISABLED, disabled);
        const char *detail = pending ? tr(a, BOT_SAVING) : !s->theme_ready ? tr(a, DESK_UNAVAILABLE) :
                             s->theme_error ? tr(a, BOT_SAVEERROR) : s->theme == NN_CHAT_THEME_AUTO ? appearance : "";
        lv_label_set_text(a->theme_detail, detail);
        lv_obj_set_hidden(a->theme_detail, !*detail);
    }
    if (a->theme_tile) {
        nn_list_item_set_title(a->theme_tile, nn_chat_theme_label(a, s->theme));
        nn_list_item_set_subtitle(a->theme_tile, pending ? tr(a, BOT_SAVING) :
                                  !s->theme_ready ? tr(a, DESK_UNAVAILABLE) :
                                  s->theme_error ? tr(a, BOT_SAVEERROR) :
                                  s->theme == NN_CHAT_THEME_AUTO ? appearance : tr(a, DESK_THEME));
        lv_obj_set_state(a->theme_tile, LV_STATE_DISABLED, disabled);
    }
}

static void theme_change(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    int mode = (int)lv_obj_get_index(lv_event_get_target_obj(e));
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_SAVE,
                      .data.preference = {NN_CHAT_SET_THEME, mode}}, a->now);
}
#ifndef ESP_PLATFORM
static void language_change(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    int value = (int)lv_obj_get_index(lv_event_get_target_obj(e));
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_SAVE, .data.preference = {NN_CHAT_LANGUAGE, value}},
                      a->now);
}
#endif
static void settings_wifi(app_t *a)
{
    const nn_chatbot_t *s = &a->model;
    lv_obj_t *item = a->wifi_row;
    const char *id = s->wifi == NN_CHAT_CONNECTED ? s->ssid : s->saved;
    bool have_id = id && *id;
    bool inline_name = have_id && s->wifi == NN_CHAT_CONNECTED && strlen(id) <= 16;
    nn_list_item_set_title(item, inline_name ? id : tr(a, BOT_SETUP));
    nn_list_item_set_value(item, inline_name ? tr(a, BOT_SETUP) : NULL);
    nn_list_item_set_subtitle(item, tr(a, link_key(a)));
    lv_obj_set_hidden(a->wifi_saved, !have_id || s->wifi == NN_CHAT_CONNECTED);
    lv_obj_set_hidden(a->wifi_note, inline_name);
    lv_label_set_text(a->wifi_note, have_id ? id : tr(a, BOT_NONETWORK));
}

static void settings(app_t *a, int32_t y)
{
    const nn_chatbot_t *s = &a->model;
    const nn_chat_pending_t *v = &s->pending[NN_CHAT_VOLUME];
    lv_obj_set_style_pad_ver(a->page, nn_ui_tokens()->space_xs, 0);
    lv_obj_t *heading = row(a->page);
    short_text(heading, tr(a, BOT_SETTINGS), TITLE);
    if (s->save_error) dot(heading, NN_STATUS_DOT_STATUS_CRITICAL, tr(a, BOT_SAVEERROR));
    lv_obj_t *p = a->preferences = scroll(a->page);
    lv_obj_set_style_pad_row(p, nn_ui_tokens()->space_xs, 0);
    lv_obj_t *list = nn_list_create(p);
    lv_obj_t *item = a->wifi_row = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE);
    nn_list_item_set_icon(item, LV_SYMBOL_WIFI);
    lv_obj_set_state(item, LV_STATE_DISABLED, s->operation != NN_CHAT_NORMAL);
    bind_action(a, item, NN_CHAT_ASK);
    a->wifi_saved = nn_words(p, tr(a, BOT_SAVED), st + CAPTION);
    a->wifi_note = nn_words(p, "", st + CAPTION);
    settings_wifi(a);
    lv_obj_t *r = row(p);
    short_text(r, tr(a, BOT_VOLUME), BODY);
    if (v->id) short_text(r, tr(a, BOT_SAVING), CAPTION);
    a->preview = short_text(r, tr(a, BOT_LOADING), BODY);
    if (s->volume_ready) lv_label_set_text_fmt(a->preview, "%d%%", v->id ? v->desired : s->volume);
    lv_obj_t *slider = nn_slider_create(p);
    nn_slider_set_range(slider, s->min, s->max);
    nn_slider_set_step(slider, s->step);
    nn_slider_set_value(slider, v->id ? v->desired : s->volume);
    lv_obj_set_state(slider, LV_STATE_DISABLED, !s->volume_ready || s->operation || v->id);
    lv_obj_add_event_cb(slider, volume_change, LV_EVENT_VALUE_CHANGED, a);
    lv_obj_add_event_cb(slider, volume_change, LV_EVENT_READY, a);
#ifndef ESP_PLATFORM
    /* Only a design host that reports a locale offers language changes. */
    if (s->language_ready) {
        const nn_chat_pending_t *lang = &s->pending[NN_CHAT_LANGUAGE];
        r = row(p);
        short_text(r, tr(a, BOT_LANGUAGE), BODY);
        if (lang->id) short_text(r, tr(a, BOT_SAVING), CAPTION);
        lv_obj_t *group = nn_segmented_create(p, NN_SEGMENTED_WIDTH_FILL);
        for (int i = 0; i < 2; i++) {
            lv_obj_t *b = nn_segmented_add(group, tr(a, i ? BOT_VIETNAMESE : BOT_ENGLISH), NULL);
            lv_obj_set_state(b, LV_STATE_DISABLED, s->operation || lang->id);
            lv_obj_add_event_cb(b, language_change, LV_EVENT_CLICKED, a);
        }
        nn_segmented_select(group, lang->id ? lang->desired : s->vi, lang->id != 0);
    }
#endif
    nn_words(p, tr(a, DESK_DISPLAY), st + TITLE);
    short_text(p, tr(a, DESK_THEME), BODY);
    a->theme_group = nn_segmented_create(p, NN_SEGMENTED_WIDTH_FILL);
    for (int i = NN_CHAT_THEME_DARK; i <= NN_CHAT_THEME_AUTO; ++i) {
        lv_obj_t *option = nn_segmented_add(a->theme_group, nn_chat_theme_label(a, (nn_chat_theme_t)i), NULL);
        lv_obj_add_event_cb(option, theme_change, LV_EVENT_CLICKED, a);
    }
    a->theme_detail = nn_words(p, "", st + CAPTION);
    nn_chat_refresh_theme(a);
    nn_words(p, tr(a, BOT_ABOUT), st + TITLE);
    nn_words(p, !s->metadata ? tr(a, BOT_LOADING) : s->model ? s->model : "-", st + BODY);
    nn_words(p, tr(a, BOT_VERSION), st + CAPTION);
    nn_words(p, !s->metadata ? tr(a, BOT_LOADING) : s->version ? s->version : tr(a, BOT_NOVERSION), st + BODY);
    lv_obj_update_layout(p);
    lv_obj_scroll_to_y(p, y, LV_ANIM_OFF);
}
static void pick(lv_event_t *event)
{
    app_t *a = lv_event_get_user_data(event);
    unsigned index = (unsigned)lv_obj_get_index(lv_event_get_target_obj(event));
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_PICK, .data.index = index}, a->now);
}

static void reveal(lv_event_t *event)
{
    app_t *a = lv_event_get_user_data(event);
    bool masked = lv_textarea_get_password_mode(a->field);
    lv_textarea_set_password_mode(a->field, !masked);
    nn_button_set_text(lv_event_get_target_obj(event), tr(a, masked ? BOT_HIDE : BOT_SHOW));
}

static void validate(app_t *a)
{
    const nn_chat_provisioning_t *q = &a->model.setup;
    bool required = q->editor != NN_CHAT_SECRET || q->secured;
    lv_obj_set_state(a->controls[NN_CHAT_SUBMIT], LV_STATE_DISABLED,
                     required && !*lv_textarea_get_text(a->field));
}
static void changed(lv_event_t *event) { validate(lv_event_get_user_data(event)); }

/* A modal replaces the locked shell so that each key retains its minimum target. */
static void editor(app_t *a)
{
    const nn_chat_provisioning_t *q = &a->model.setup;
    const nn_tokens_t *t = nn_ui_tokens();
    bool secret = q->editor == NN_CHAT_SECRET, server = q->editor == NN_CHAT_SERVER;
    lv_obj_t *p = column(a->screen);
    lv_obj_set_height(p, lv_pct(100));
    lv_obj_set_style_pad_all(p, t->space_md, 0);
    lv_obj_set_flex_align(p, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_t *header = row(p);
    button(a, header, BOT_CANCEL, NULL, NN_CHAT_DISCARD);
    lv_obj_t *title = column(header);
    lv_obj_set_flex_grow(title, 1);
    lv_obj_set_style_pad_row(title, 0, 0);
    bot_key_t label = server ? BOT_SERVER : !secret ? BOT_NAME : q->secured ? BOT_SECRET : BOT_OPTIONAL;
    nn_words(title, tr(a, label), st + BODY);
    if (secret) nn_words(title, q->selected, st + CAPTION);
    button(a, header, server ? BOT_APPLY : secret ? BOT_CONNECT : BOT_NEXT, NULL, NN_CHAT_SUBMIT);
    lv_obj_t *line = row(p);
    unsigned limit = server ? NN_CHAT_URL_BYTES : secret ? NN_CHAT_PASSWORD_BYTES : NN_CHAT_SSID_BYTES;
    a->field = nn_chat_keyboard_field(line, server ? a->model.server_url : "", limit, secret);
    lv_obj_add_event_cb(a->field, changed, LV_EVENT_VALUE_CHANGED, a);
    if (secret) {
        lv_obj_t *b = nn_button_create(line);
        nn_button_set_size(b, NN_BUTTON_SIZE_SM);
        nn_button_set_variant(b, NN_BUTTON_VARIANT_SECONDARY);
        nn_button_set_text(b, tr(a, BOT_SHOW));
        lv_obj_add_event_cb(b, reveal, LV_EVENT_CLICKED, a);
    }
    validate(a);
    nn_chat_keyboard_create(p, a->field, tr(a, BOT_SPACE));
}

static void networks(app_t *a)
{
    const nn_chat_provisioning_t *q = &a->model.setup;
    static const char *const bars[] = {u8"\uebe4", u8"\uebd6", u8"\uebe1", u8"\ue1ba"};
    lv_obj_set_style_pad_ver(a->page, nn_ui_tokens()->space_xs, 0);
    lv_obj_set_style_pad_row(a->page, nn_ui_tokens()->space_xs, 0);
    lv_obj_t *header = row(a->page);
    short_text(header, tr(a, BOT_NETWORKS), TITLE);
    button(a, header, BOT_REFRESH, LV_SYMBOL_REFRESH, NN_CHAT_REFRESH);
    lv_obj_t *area = a->network_list = scroll(a->page);
    if (!q->count) nn_words(area, tr(a, BOT_NONE), st + BODY);
    else {
        lv_obj_t *list = nn_list_create(area);
        for (unsigned i = 0; i < q->count; i++) {
            const nn_chat_network_t *n = q->networks + i;
            lv_obj_t *item = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE);
            nn_list_item_set_title(item, n->ssid);
            nn_list_item_set_value(item, tr(a, n->secured ? BOT_SECURED : BOT_OPEN));
            nn_list_item_set_chevron(item, false);
            lv_obj_t *icons = nn_list_item_get_trailing(item);
            if (n->secured) short_text(icons, u8"\ue899", NETWORK_ICON);
            short_text(icons, bars[n->bars - 1], NETWORK_ICON);
            lv_obj_add_event_cb(item, pick, LV_EVENT_CLICKED, a);
        }
    }
    lv_obj_t *actions = row(a->page);
    if (nn_chat_can_cancel(&a->model)) button(a, actions, BOT_CANCEL, NULL, NN_CHAT_BACK);
    button(a, actions, BOT_OTHER, LV_SYMBOL_PLUS, NN_CHAT_OTHER);
    button(a, actions, BOT_ADVANCED, NULL, NN_CHAT_ADVANCED);
}

static void setup(app_t *a)
{
    const nn_chatbot_t *s = &a->model;
    const nn_chat_provisioning_t *q = &s->setup;
    lv_obj_t *p = a->page;
    if (s->operation) {
        nn_progress_create(p, tr(a, op_key(a)), -1, NULL, false);
    } else if (q->phase == NN_CHAT_NETWORKS) {
        networks(a);
    } else if (q->phase == NN_CHAT_SUCCESS || q->phase == NN_CHAT_FAILURE) {
        bool ok = q->phase == NN_CHAT_SUCCESS;
        const bot_key_t reasons[] = {BOT_FAILURE, BOT_PASSWORD, BOT_TIMEOUT, BOT_SAVEFAULT};
        lv_obj_set_flex_align(p, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        nn_empty_state_create(p, ok ? NN_EMPTY_STATE_EMPTY : NN_EMPTY_STATE_ERROR,
                              ok ? LV_SYMBOL_OK : LV_SYMBOL_WARNING, tr(a, ok ? BOT_SUCCESS : reasons[q->reason]),
                              q->pending == NN_CHAT_CONNECT ? q->selected : NULL, NULL, NULL, NULL);
        lv_obj_t *r = row(p);
        lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        if (nn_chat_can_cancel(s)) button(a, r, BOT_CANCEL, NULL, NN_CHAT_BACK);
        if (!ok) button(a, r, BOT_BACK, NULL, NN_CHAT_DISCARD);
        button(a, r, ok ? BOT_CONTINUE : BOT_RETRY, NULL, ok ? NN_CHAT_CONTINUE : NN_CHAT_AGAIN);
    } else {
        bot_key_t label = q->phase == NN_CHAT_JOIN ? BOT_JOINING
                        : q->phase == NN_CHAT_WRITE ? BOT_WRITING
                        : q->phase == NN_CHAT_TEARDOWN ? BOT_TEARDOWN
                        : q->phase == NN_CHAT_URL_PENDING ? BOT_SAVING : BOT_SCANNING;
        nn_progress_create(p, tr(a, label), q->percent, NULL, false);
        if (q->pending == NN_CHAT_CONNECT) nn_words(p, q->selected, st + BODY);
    }
}

static void confirmation(app_t *a)
{
    if (a->model.confirm && !a->dialog) {
        const nn_dialog_config_t cfg = {.status = NN_DIALOG_STATUS_WARNING,
                                        .icon = LV_SYMBOL_WARNING,
                                        .title = tr(a, BOT_CONFIRM),
                                        .body = tr(a, BOT_WARNING),
                                        .dismiss = tr(a, BOT_CANCEL),
                                        .confirm = tr(a, BOT_SETUP),
                                        .on_done = done,
                                        .context = a};
        a->dialog = nn_dialog_create(a->screen, a->controls[NN_CHAT_ASK], &cfg);
        if (a->dialog) lv_obj_null_on_delete(&a->dialog);
    }
}

static void status_bar_items(app_t *a)
{
    const nn_chatbot_t *s = &a->model;
    nn_status_bar_item_t items[3];
    size_t n = 0;
    if (s->route == NN_CHAT_SETUP || s->operation)
        items[n++] = (nn_status_bar_item_t){.id = 1,
                                            .label = tr(a, s->route == NN_CHAT_SETUP ? BOT_SETUP : op_key(a)),
                                            .icon = s->operation ? LV_SYMBOL_REFRESH : LV_SYMBOL_SETTINGS};
    items[n++] = (nn_status_bar_item_t){.id = 2,
                                        .label = tr(a, link_key(a)),
                                        .icon = s->wifi == NN_CHAT_CONNECTED      ? LV_SYMBOL_WIFI
                                                : s->wifi == NN_CHAT_RECONNECTING ? LV_SYMBOL_REFRESH
                                                                                  : LV_SYMBOL_WARNING,
                                        .status = s->wifi == NN_CHAT_CONNECTED ? NN_STATUS_BAR_STATUS_NEUTRAL
                                                                               : NN_STATUS_BAR_STATUS_WARNING};
    items[n++] = (nn_status_bar_item_t){.id = 3, .icon = LV_SYMBOL_DOWN, .on_tap = nn_chat_controls_tap,
                                        .context = a};
    nn_status_bar_set_items(a->bar, items, n);
}

static void refresh_network(app_t *a)
{
    if (a->bar) status_bar_items(a);
    if (a->voice_dot) nn_chat_update_voice_dot(a, a->voice_dot);
    if (a->wifi_row) settings_wifi(a);
    nn_chat_desk_refresh_network(a);
}

static void compose(app_t *a, const struct tm *date)
{
    const nn_chatbot_t *s = &a->model;
    bool tail = !a->log || s->session != a->session || lv_obj_get_scroll_bottom(a->log) <= 1;
    int32_t y = a->log ? lv_obj_get_scroll_y(a->log) : 0;
    int32_t prefs = a->preferences ? lv_obj_get_scroll_y(a->preferences) : 0;
    int32_t nets = a->network_list ? lv_obj_get_scroll_y(a->network_list) : 0;
    if (a->showing_apps) {
        tail = a->saved_tail;
        y = a->saved_log;
        prefs = a->saved_prefs;
    }
    a->showing_apps = s->launcher;
    a->saved_tail = tail;
    a->saved_log = y;
    a->saved_prefs = prefs;
    /* Overlays live on the top layer. Keep input focus, widgets and the
     * completed enter animation when the model still wants them open. */
    if (!s->panel) nn_chat_panel_close(a);
    if (!a->shade) nn_chat_gesture_cancel(&a->gesture);
    a->action_count = 0;
    a->network_list = a->month_grid = NULL;
    if (!s->confirm && a->dialog) {
        nn_dialog_close(a->dialog);
        a->dialog = NULL;
    }
    lv_obj_clean(a->screen);
    a->footer = NULL;
    a->time = a->log = a->preferences = a->preview = NULL;
    a->theme_group = a->theme_detail = NULL;
    a->wifi_row = a->wifi_note = a->wifi_saved = a->voice_dot = a->header_network = NULL;
    a->session = s->session;
    memset(a->controls, 0, sizeof a->controls);
    memset(a->ids, 0, sizeof a->ids);
    nn_ui_set_decimal_mark(s->vi ? ',' : '.');
    a->bar = a->field = NULL;
    if (s->route == NN_CHAT_SETUP && !s->operation && s->setup.editor != NN_CHAT_LIST) {
        editor(a);
        return;
    }
    if (s->launcher) {
        nn_chat_launcher(a);
        if (s->panel) nn_chat_panel(a);
        return;
    }
    if (s->calendar && s->route == NN_CHAT_HOME) {
        calendar(a);
        nn_chat_footer(a);
        confirmation(a);
        if (s->panel) nn_chat_panel(a);
        return;
    }
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *head = row(a->screen);
    lv_obj_add_style(head, st + HEADER_RULE, 0);
    if (s->route == NN_CHAT_HOME) {
        lv_obj_set_style_pad_left(head, t->space_md, 0);
        a->voice_dot = nn_chat_voice_dot(a, head);
    }
    a->bar = nn_status_bar_create(head);
    lv_obj_set_flex_grow(a->bar, 1);
    nn_status_bar_set_time(a->bar, s->route == NN_CHAT_HOME ? "" : a->hm);
    status_bar_items(a);
    lv_obj_t *p = a->page = column(a->screen);
    lv_obj_set_flex_grow(p, 1);
    lv_obj_set_style_pad_all(p, t->space_md, 0);
    if (s->route != NN_CHAT_SETUP) nn_chat_footer(a);
    switch (s->route) {
    case NN_CHAT_HOME:
        home(a, date);
        break;
    case NN_CHAT_CHAT:
        chat(a, tail, y);
        break;
    case NN_CHAT_SETTINGS:
        settings(a, prefs);
        break;
    case NN_CHAT_SETUP:
        setup(a);
        if (a->network_list && nets) {
            lv_obj_update_layout(a->network_list);
            lv_obj_scroll_to_y(a->network_list, nets, LV_ANIM_OFF);
        }
        break;
    }
    if (s->panel) nn_chat_panel(a);
    confirmation(a);
}
static bool media_visible(const app_t *a)
{
    return a->media && !lv_obj_has_flag(nn_media_app_root(a->media), LV_OBJ_FLAG_HIDDEN);
}

/* The media app and the game cover the assistant until something needs the display. */
void nn_chat_uncover(app_t *a)
{
    nn_media_app_hide(a->media);
    nn_caro_app_hide(a->caro);
}

/* A covered screen is not visible, so only the quick controls need an update. This saves the video a full rebuild. */
static void compose_above(app_t *a)
{
    if (a->model.panel) nn_chat_panel(a);
    else nn_chat_panel_close(a);
    a->behind = true;
}

void nn_chat_app_set_plane(app_t *a, lv_obj_t *plane)
{
    if (!a->media) return;
    const bool open = a->shade != NULL;
    nn_chat_panel_close(a);
    nn_chat_gesture_cancel(&a->gesture);
    a->dragging = false;
    nn_chat_detach_plane(a);
    a->plane = plane;
    nn_player_lvgl_set_plane(nn_media_app_player(a->media), plane);
    if (open && a->model.panel) nn_chat_panel(a);
}

static void release(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    nn_chat_detach_pointer(a);
    if (a->dialog) nn_dialog_close(a->dialog);
    nn_chat_game_release(a);
    if (lv_event_get_code(e) == LV_EVENT_DELETE) {
        if (a->toast) lv_obj_delete(a->toast);
        nn_media_app_destroy(a->media);
        nn_caro_app_destroy(a->caro);
        lv_free(a);
    } else {
        nn_chat_uncover(a);
        a->dirty = true;
    }
}
/* Volume, mute, brightness and the quick controls belong to this app, whoever asks. */
static bool media_control(void *context, const nn_player_intent_t *intent)
{
    app_t *a = context;
    nn_chat_event_t event = {.kind = NN_CHAT_SAVE};
    event.data.preference.value = intent->value;
    switch (intent->kind) {
    case NN_MEDIA_VOLUME: event.data.preference.key = NN_CHAT_VOLUME; break;
    case NN_MEDIA_MUTE: event.data.preference.key = NN_CHAT_SET_MUTE; break;
    case NN_MEDIA_BRIGHTNESS: event.data.preference.key = NN_CHAT_SET_BRIGHTNESS; break;
    case NN_MEDIA_QUICK_CONTROLS: event = (nn_chat_event_t){.kind = NN_CHAT_CONTROLS}; break;
    default: return false;
    }
    nn_chat_app_event(a, &event, a->now);
    return true;
}

static void caro_controls(void *context)
{
    app_t *a = context;
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_CONTROLS}, a->now);
}

/* Tells the media app and the game what the header, the volume and the brightness show. The clock moves once a minute. */
static void media_device(app_t *a, nn_hal_wall_time_t wall, bool clock)
{
    enum { MS_PER_MINUTE = 60000, SECONDS_PER_MINUTE = 60 };
    const nn_chatbot_t *s = &a->model;
    const nn_chat_pending_t *volume = &s->pending[NN_CHAT_VOLUME], *brightness = &s->brightness_pending;
    nn_model_media_device_t next;
    memset(&next, 0, sizeof next); /* Compared as bytes. */
    next.has_now_s = clock;
    next.now_s = clock ? wall.at / MS_PER_MINUTE * SECONDS_PER_MINUTE : 0;
    next.utc_offset_minutes = wall.utc_offset_minutes;
    next.online = s->wifi == NN_CHAT_CONNECTED;
    next.volume.ready = s->volume_ready;
    next.volume.value = (uint64_t)(volume->id ? volume->desired : s->volume);
    next.volume.min = (uint64_t)s->min;
    next.volume.max = (uint64_t)s->max;
    next.volume.step = (uint64_t)s->step;
    next.volume.pending = volume->id != 0;
    next.muted = s->mute_pending.id ? s->mute_pending.desired != 0 : s->muted;
    next.brightness.ready = s->brightness_ready;
    next.brightness.value = (uint64_t)(brightness->id ? brightness->desired : s->brightness);
    next.brightness.max = 100;
    next.brightness.step = 1;
    next.brightness.pending = brightness->id != 0;
    if (!memcmp(&next, &a->media_device, sizeof next)) return;
    memcpy(&a->media_device, &next, sizeof next);
    if (a->media) nn_media_app_set_device(a->media, &next);
    if (a->caro) nn_caro_app_set_device(a->caro, &next);
}

nn_chat_app_t *nn_chat_app_create(lv_obj_t *screen, const nn_hal_t *hal, const nn_chat_config_t *config)
{
    if (!screen || !hal || !hal->wall_clock || !config) return NULL;
    if (config->server_url && strlen(config->server_url) > NN_CHAT_URL_BYTES) return NULL;
    if (config->assistant_name && strlen(config->assistant_name) > NN_CHAT_ASSISTANT_NAME_BYTES) return NULL;
    static const nn_chat_app_id_t defaults[] = {
        NN_CHAT_APP_CHAT, NN_CHAT_APP_SETTINGS, NN_CHAT_APP_WIFI, NN_CHAT_APP_CALENDAR,
        NN_CHAT_APP_YOUTUBE, NN_CHAT_APP_TV
    };
    enum { BASIC = 4, DEFAULTS = sizeof defaults / sizeof *defaults };
    nn_chat_app_id_t standard[DEFAULTS + 2];
    unsigned count = config->media ? DEFAULTS : BASIC;
    memcpy(standard, defaults, count * sizeof *defaults);
    if (config->caro) standard[count++] = NN_CHAT_APP_GAMES;
    if (config->game) standard[count++] = NN_CHAT_APP_GAME;
    if (config->apps) count = config->app_count;
    const nn_chat_app_id_t *registry = config->apps ? config->apps : standard;
    if (count > NN_CHAT_APP_COUNT || (config->game && !config->game->open)) return NULL;
    for (unsigned i = 0; i < count; i++) {
        if ((unsigned)registry[i] >= NN_CHAT_APP_COUNT) return NULL;
        if ((registry[i] == NN_CHAT_APP_YOUTUBE || registry[i] == NN_CHAT_APP_TV) && !config->media) return NULL;
        if (registry[i] == NN_CHAT_APP_GAMES && !config->caro) return NULL;
        if (registry[i] == NN_CHAT_APP_GAME && !config->game) return NULL;
        for (unsigned j = 0; j < i; j++) if (registry[i] == registry[j]) return NULL;
    }
    app_t *a = lv_malloc_zeroed(sizeof *a);
    if (!a) return NULL;
    a->screen = screen;
    if (config->media) {
        nn_media_config_t media = *config->media;
        if (!media.control) {
            media.control_ctx = a;
            media.control = media_control;
        }
        a->video_brightness = media.video_brightness;
        a->media = nn_media_app_create(lv_display_get_layer_top(lv_obj_get_display(screen)), &media);
        if (!a->media) { lv_free(a); return NULL; }
    }
    if (config->caro) {
        nn_caro_config_t caro = *config->caro;
        if (!caro.controls) {
            caro.control_ctx = a;
            caro.controls = caro_controls;
        }
        a->caro = nn_caro_app_create(lv_display_get_layer_top(lv_obj_get_display(screen)), &caro);
        if (!a->caro) { nn_media_app_destroy(a->media); lv_free(a); return NULL; }
    }
    if (config->game) a->game.config = *config->game;
    a->hal = hal;
    a->config = *config;
    memcpy(a->apps, registry, count * sizeof *registry);
    a->config.apps = a->apps;
    a->config.app_count = count;
    snprintf(a->assistant_name, sizeof a->assistant_name, "%s", config->assistant_name && config->assistant_name[0] ? config->assistant_name : "Assistant");
    a->dirty = true;
    nn_chat_init(&a->model, config->vi, config->idle_ms, config->request_ms);
#ifdef ESP_PLATFORM
    a->model.vi = false;
#endif
    if (config->server_url)
        memcpy(a->model.server_url, config->server_url, strlen(config->server_url) + 1);
    nn_ui_register_styles(styles);
    lv_obj_remove_style_all(screen);
    lv_obj_add_style(screen, st + CANVAS, 0);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_clickable(screen, true);
    lv_obj_set_press_lock(screen, true);
    lv_obj_add_event_cb(screen, release, LV_EVENT_SCREEN_UNLOAD_START, a);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_event_cb(screen, release, LV_EVENT_DELETE, a);
    if (config->no_saved_wifi) nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_FIRST}, 0);
    return a;
}
const nn_chatbot_t *nn_chat_app_state(const app_t *a) { return &a->model; }
nn_media_app_t *nn_chat_app_media(app_t *a) { return a->media; }
nn_caro_app_t *nn_chat_app_caro(app_t *a) { return a->caro; }
/* What the user would see below the media app and the quick controls. */
static unsigned view(const nn_chatbot_t *s)
{
    return (unsigned)s->route << 8 | (unsigned)s->operation << 4 | (unsigned)s->launcher << 2 |
           (unsigned)s->calendar << 1 | (unsigned)s->confirm;
}
void nn_chat_app_event(app_t *a, const nn_chat_event_t *event, uint32_t now)
{
    a->now = now;
#ifdef ESP_PLATFORM
    if ((event->kind == NN_CHAT_REPORT || event->kind == NN_CHAT_SAVE) &&
        event->data.preference.key == NN_CHAT_LANGUAGE) return;
#endif
    if (event->kind == NN_CHAT_APP_PAGE &&
        event->data.index > (LV_MAX(nn_chat_app_count(a), 1u) - 1) / NN_CHAT_APPS_PER_PAGE) return;
    nn_chat_editor_t editing = a->model.setup.editor;
    nn_chat_source_t previous = a->model.lunar.state;
    bool theme_event = event->kind == NN_CHAT_THEME_REPORT ||
        (event->kind == NN_CHAT_SAVE && event->data.preference.key == NN_CHAT_SET_THEME) ||
        (event->kind == NN_CHAT_RESULT && event->data.result.id &&
         event->data.result.id == a->model.theme_pending.id);
    nn_chat_voice_t voice = a->model.voice;
    const unsigned below = view(&a->model);
    const bool talking = nn_chat_active(&a->model);
    nn_chat_request_t r = nn_chat_reduce(&a->model, event, now);
    if (below != view(&a->model) || (!talking && nn_chat_active(&a->model))) nn_chat_uncover(a);
    if (event->kind == NN_CHAT_NETWORK && voice == a->model.voice) {
        a->network_dirty = true;
        return;
    }
    if (event->kind == NN_CHAT_ACTIVITY) return;
    /* Keep the active LVGL field and cursor across unrelated reports. */
    if (a->field && !a->model.operation && editing == a->model.setup.editor && !r.id) return;
    /* The HAL clock advances in poll. Sync timestamps alone must not interrupt a drag or modal. */
    if (event->kind == NN_CHAT_CLOCK && (a->model.route != NN_CHAT_HOME || previous == a->model.lunar.state))
        return;
    if ((event->kind == NN_CHAT_WEATHER || event->kind == NN_CHAT_FORECAST) && a->model.route != NN_CHAT_HOME) return;
    if (event->kind == NN_CHAT_ABOUT && a->model.route != NN_CHAT_SETTINGS) return;
    if (theme_event)
        a->theme_dirty = true;
    else if (event->kind == NN_CHAT_MESSAGE)
        a->messages = true;
    else
        a->dirty = true;
    if (!r.id) return;
    if (r.kind == NN_CHAT_STOP) a->stop_toast_shown = false;
    bool sent = a->config.send && a->config.send(a->config.context, &r);
    if (r.kind == NN_CHAT_CONNECT) {
        volatile char *password = r.data.connect.password;
        for (size_t i = 0; i < sizeof r.data.connect.password; i++) password[i] = 0;
    }
    if (sent) return;
    if (r.kind >= NN_CHAT_SCAN && r.kind <= NN_CHAT_CANCEL) {
        nn_chat_event_t failure = {.kind = NN_CHAT_PROVISION,
                                   .data.setup = {.id = r.id, .phase = NN_CHAT_FAILURE, .reason = NN_CHAT_FAILED}};
        nn_chat_reduce(&a->model, &failure, now);
    } else
        nn_chat_reduce(&a->model, &(nn_chat_event_t){.kind = NN_CHAT_RESULT, .data.result = {r.id, false, 0}},
                       now);
}
void nn_chat_app_poll(app_t *a, uint32_t now)
{
    a->now = now;
    nn_chatbot_t *s = &a->model;
    if (a->game.pad) return; /* The game has the display, and LVGL may be stopped. */
    if (lv_display_get_screen_active(lv_obj_get_display(a->screen)) != a->screen) return;
    nn_chat_attach_pointer(a);
    uint32_t pending[] = {s->pending[0].id, s->pending[1].id, s->pending[2].id};
    uint32_t brightness = s->brightness_pending.id, mute = s->mute_pending.id;
    uint32_t theme = s->theme_pending.id;
    nn_chat_route_t route = s->route;
    nn_chat_reduce(s, &(nn_chat_event_t){.kind = NN_CHAT_TICK}, now);
    if (theme != s->theme_pending.id) a->theme_dirty = true;
    if (route != s->route || (!a->field && (brightness != s->brightness_pending.id || mute != s->mute_pending.id)))
        a->dirty = true;
    for (unsigned i = 0; i < 3; i++)
        if (!a->field && pending[i] != s->pending[i].id) a->dirty = true;
    nn_hal_wall_time_t wall = a->hal->wall_clock(a->hal->context);
    struct tm date = {0};
    uint32_t day = s->lunar.state == NN_CHAT_FRESH ? local_date(wall, &date) : 0;
    char hm[8] = "";
    if (day) local_time(hm, sizeof hm, wall.at, wall.utc_offset_minutes);
    if (s->route == NN_CHAT_HOME && (a->day != day || a->offset != wall.utc_offset_minutes)) a->dirty = true;
    if (day != a->day) {
        if (!nn_chat_lunar(day, &a->today)) a->today = (nn_chat_lunar_t){0};
    }
    a->day = day;
    a->offset = wall.utc_offset_minutes;
    if (a->media || a->caro) media_device(a, wall, day != 0);
    if (strcmp(hm, a->hm)) {
        memcpy(a->hm, hm, sizeof hm);
        if (!a->dirty && !a->field) {
            if (a->panel_time) lv_label_set_text(a->panel_time, *hm ? hm : "--:--");
            if (a->time)
                lv_label_set_text(a->time, hm);
            else if (a->bar)
                nn_status_bar_set_time(a->bar, hm);
        }
    }
    /* A rebuild deletes the control under the finger, and its click with it. */
    const bool held = nn_press_hold(&a->hold);
    if (a->dragging && !s->operation) return;
    const bool media = media_visible(a), covered = media || nn_caro_app_visible(a->caro);
    if (a->behind && !covered) {
        a->behind = false;
        a->dirty = true;
    }
    if (a->dirty && covered)
        compose_above(a);
    else if (a->dirty && !held)
        compose(a, &date);
    else {
        if (a->network_dirty) refresh_network(a);
        if (a->messages && a->log && s->count)
            transcript(a, lv_obj_get_scroll_bottom(a->log) <= 1, lv_obj_get_scroll_y(a->log));
    }
    if (a->theme_dirty) nn_chat_refresh_theme(a);
    /* A session that starts elsewhere raises the media app, and the host may show the game. */
    const lv_obj_t *covers[] = {nn_caro_app_visible(a->caro) ? nn_caro_app_root(a->caro) : NULL,
                                media && !a->plane ? nn_media_app_root(a->media) : NULL};
    for (unsigned i = 0; a->shade && i < 2; i++)
        if (covers[i] && lv_obj_get_parent(a->shade) == lv_obj_get_parent(covers[i]) &&
            lv_obj_get_index(a->shade) < lv_obj_get_index(covers[i])) lv_obj_move_foreground(a->shade);
    nn_chat_game_poll(a);
    const bool later = a->dirty && held && !covered;
    bool place_toast = a->dirty || a->theme_dirty || a->place_toast;
    if (s->route == NN_CHAT_CHAT && s->stop_error && !a->stop_toast_shown) {
        a->stop_toast_shown = true;
        a->toast = nn_toast_show(a->screen, &(nn_toast_config_t){NN_TOAST_STATUS_ERROR, LV_SYMBOL_WARNING,
                                                               tr(a, BOT_STOPERROR), NN_TOAST_DEFAULT_DURATION});
        if (a->toast) lv_obj_null_on_delete(&a->toast);
        place_toast = true;
    }
    if (place_toast && a->toast) {
        lv_obj_update_layout(a->screen);
        int32_t nav_height = a->footer ? lv_obj_get_height(a->footer) : 0;
        lv_obj_set_y(a->toast, -(nav_height + nn_ui_tokens()->toast_margin));
    }
    a->messages = a->theme_dirty = a->network_dirty = a->place_toast = false;
    a->dirty = later;
}
