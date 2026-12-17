/* Native chatbot shell. Dispatch on the UI task and apply coalesced updates between LVGL callbacks. */
#include "nn_chat_app.h"
#include "nn_bubble.h"
#include "nn_button.h"
#include "nn_chat_copy.h"
#include "nn_dialog.h"
#include "nn_empty_state.h"
#include "nn_list.h"
#include "nn_nav_rail.h"
#include "nn_parts.h"
#include "nn_progress.h"
#include "nn_chat_keyboard.h"
#include "nn_segmented.h"
#include "nn_slider.h"
#include "nn_status_bar.h"
#include "nn_status_dot.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

struct nn_chat_app {
    nn_chatbot_t model;
    const nn_hal_t *hal;
    nn_chat_config_t config;
    char assistant_name[NN_CHAT_ASSISTANT_NAME_BYTES + 1];
    lv_obj_t *screen, *bar, *page, *dialog, *log, *preferences, *preview, *time, *field;
    lv_obj_t *controls[NN_CHAT_TICK + 1];
    uint32_t now, day, session;
    int16_t offset;
    char hm[8];
    bool dirty, messages;
    uint32_t ids[NN_CHAT_LINES], revs[NN_CHAT_LINES];
};
typedef nn_chat_app_t app_t;
enum { CANVAS, BODY, CAPTION, LUNAR_VI, TITLE, CLOCK, TEMP, WEATHER_ICON, NETWORK_ICON, DIVIDER, STYLES };
static lv_style_t st[STYLES];
static bool styled;

LV_FONT_DECLARE(nn_font_network_28);
LV_FONT_DECLARE(nn_font_lunar_vi_16);
LV_FONT_DECLARE(nn_font_weather_24);
LV_FONT_DECLARE(nn_font_weather_28);

static void styles(const nn_tokens_t *t)
{
    nn_styles(st, STYLES, &styled);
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
}
static const char *tr(const app_t *a, bot_key_t k) { return bot_copy[k][a->model.vi]; }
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
    lv_obj_set_scrollable(o, true);
    lv_obj_set_clickable(o, true);
    lv_obj_set_scroll_dir(o, LV_DIR_VER);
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
static void assistant(app_t *a)
{
    const nn_chatbot_t *s = &a->model;
    static const bot_key_t keys[] = {BOT_IDLE,     BOT_CONNECTING, BOT_LISTENING, BOT_THINKING,
                                     BOT_SPEAKING, BOT_RETRYVOICE, BOT_FATAL};
    bot_key_t key = s->operation                ? op_key(a)
                    : s->voice == NN_CHAT_FATAL ? BOT_FATAL
                    : !nn_chat_available(s)     ? BOT_UNREACHABLE
                                                : keys[s->voice];
    dot(a->page,
        key == BOT_FATAL         ? NN_STATUS_DOT_STATUS_CRITICAL
        : key == BOT_UNREACHABLE ? NN_STATUS_DOT_STATUS_OFFLINE
        : key == BOT_RETRYVOICE  ? NN_STATUS_DOT_STATUS_WARNING
                                 : NN_STATUS_DOT_STATUS_OK,
        tr(a, key));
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
static void navigate(lv_obj_t *rail, uint32_t id, bool reselected, void *ctx)
{
    (void)rail;
    (void)reselected;
    app_t *a = ctx;
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_NAV, .data.route = (nn_chat_route_t)id}, a->now);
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
    const nn_chat_lunar_t *date = &a->model.lunar;
    char day[4], month[4], year[8], leap[40] = "";
    nn_format_number(day, sizeof day, date->day, 0);
    nn_format_number(month, sizeof month, date->month, 0);
    nn_format_number(year, sizeof year, date->year, 0);
    if (date->leap) snprintf(leap, sizeof leap, " (%s)", tr(a, BOT_LEAP));
    if (a->model.vi)
        snprintf(dst, size, u8"%s: Ng\u00e0y %s th\u00e1ng %s%s, n\u0103m %s", tr(a, BOT_LUNAR), day, month, leap, year);
    else
        snprintf(dst, size, "%s: Month %s%s, day %s, %s", tr(a, BOT_LUNAR), month, leap, day, year);
}

static void weather_condition(app_t *a, lv_obj_t *parent, nn_chat_sky_t sky)
{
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
    unsigned index = (unsigned)sky;
    if (index >= sizeof conditions / sizeof conditions[0]) index = NN_CHAT_UNKNOWN;
    lv_obj_t *condition = row(parent);
    if (conditions[index].icon) short_text(condition, conditions[index].icon, WEATHER_ICON);
    lv_obj_set_flex_grow(nn_words(condition, tr(a, conditions[index].label), st + BODY), 1);
}

static void home(app_t *a, const struct tm *date)
{
    const nn_chatbot_t *s = &a->model;
    const nn_chat_lunar_t *l = &s->lunar;
    const nn_chat_weather_t *w = &s->weather;
    lv_obj_t *main = row(a->page);
    lv_obj_set_flex_grow(main, 1);
    lv_obj_t *left = column(main);
    lv_obj_set_flex_grow(left, 1);
    char buf[180];
    if (a->day) {
        a->time = nn_words(left, a->hm, st + CLOCK);
        const char *weekday = tr(a, (bot_key_t)(BOT_SUN + date->tm_wday));
        if (s->vi)
            snprintf(buf, sizeof buf, "%s, %d %s %d, %d", weekday, date->tm_mday, tr(a, BOT_MONTH),
                     date->tm_mon + 1, date->tm_year + 1900);
        else {
            static const char *months[] = {"January", "February", "March",     "April",   "May",      "June",
                                           "July",    "August",   "September", "October", "November", "December"};
            snprintf(buf, sizeof buf, "%s, %s %d, %d", weekday, months[date->tm_mon], date->tm_mday,
                     date->tm_year + 1900);
        }
        nn_words(left, buf, st + BODY);
    } else
        nn_words(left, tr(a, l->state == NN_CHAT_LOADING ? BOT_SYNCING : BOT_NOTIME), st + TITLE);
    if (a->day && l->date == a->day)
        lunar_date(a, buf, sizeof buf);
    else
        snprintf(buf, sizeof buf, "%s", tr(a, BOT_NOLUNAR));
    lv_obj_t *lunar = nn_words(left, buf, st + CAPTION);
    if (s->vi) lv_obj_add_style(lunar, st + LUNAR_VI, 0);
    lv_obj_t *right = column(main);
    lv_obj_set_width(right, lv_pct(45));
    lv_obj_add_style(right, st + DIVIDER, 0);
    if (w->state < NN_CHAT_FRESH)
        nn_words(right, tr(a, w->state == NN_CHAT_LOADING ? BOT_LOADINGWEATHER : BOT_NOWEATHER), st + BODY);
    else {
        weather_condition(a, right, w->sky);
        temperature(buf, sizeof buf, w->current);
        nn_words(right, buf, st + TEMP);
        for (int i = 0; i < 2; i++) {
            lv_obj_t *r = row(right);
            short_text(r, tr(a, i ? BOT_HIGH : BOT_LOW), CAPTION);
            temperature(buf, sizeof buf, a->day && w->date == a->day ? (i ? w->high : w->low) : INT_MIN);
            short_text(r, buf, BODY);
        }
        if (w->state == NN_CHAT_STALE) {
            dot(right, NN_STATUS_DOT_STATUS_WARNING, tr(a, BOT_STALE));
            char updated[8];
            local_time(updated, sizeof updated, w->updated_ms, a->offset);
            snprintf(buf, sizeof buf, "%s %s", tr(a, BOT_UPDATED), updated);
            nn_words(right, buf, st + CAPTION);
        }
    }
    assistant(a);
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
    assistant(a);
    a->log = scroll(a->page);
    lv_obj_add_event_cb(a->log, activity, LV_EVENT_SCROLL, a);
    lv_obj_add_event_cb(a->log, activity, LV_EVENT_PRESSED, a);
    if (nn_chat_active(s) && s->voice != NN_CHAT_CONNECTING && !s->operation) {
        lv_obj_t *r = row(a->page);
        if (s->stop_error)
            dot(r, NN_STATUS_DOT_STATUS_CRITICAL, tr(a, BOT_STOPERROR));
        else
            short_text(r, "", CAPTION);
        bool stopping = s->pending[NN_CHAT_STOP].id != 0;
        lv_obj_t *b = button(a, r, stopping ? BOT_STOPPING : BOT_INTERRUPT, LV_SYMBOL_STOP, NN_CHAT_INTERRUPT);
        lv_obj_set_state(b, LV_STATE_DISABLED, stopping);
    }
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
#ifndef ESP_PLATFORM
static void language_change(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    int value = (int)lv_obj_get_index(lv_event_get_target_obj(e));
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_SAVE, .data.preference = {NN_CHAT_LANGUAGE, value}},
                      a->now);
}
#endif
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
    lv_obj_t *item = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE);
    const char *id = s->wifi == NN_CHAT_CONNECTED ? s->ssid : s->saved;
    bool inline_name = id && *id && s->wifi == NN_CHAT_CONNECTED && strlen(id) <= 16;
    nn_list_item_set_title(item, inline_name ? id : tr(a, BOT_SETUP));
    if (inline_name) nn_list_item_set_value(item, tr(a, BOT_SETUP));
    nn_list_item_set_icon(item, LV_SYMBOL_WIFI);
    nn_list_item_set_subtitle(item, tr(a, link_key(a)));
    lv_obj_set_state(item, LV_STATE_DISABLED, s->operation != NN_CHAT_NORMAL);
    bind_action(a, item, NN_CHAT_ASK);
    if (!inline_name && id && *id) {
        if (s->wifi != NN_CHAT_CONNECTED) nn_words(p, tr(a, BOT_SAVED), st + CAPTION);
        nn_words(p, id, st + CAPTION);
    } else if (!inline_name)
        nn_words(p, tr(a, BOT_NONETWORK), st + CAPTION);
    lv_obj_t *r = row(p);
    short_text(r, tr(a, BOT_VOLUME), BODY);
    if (v->id) short_text(r, tr(a, BOT_SAVING), CAPTION);
    a->preview = short_text(r, tr(a, BOT_LOADING), BODY);
    if (s->volume_ready) lv_label_set_text_fmt(a->preview, "%d%%", s->volume);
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
    lv_obj_t *area = scroll(a->page);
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

static void compose(app_t *a, const struct tm *date)
{
    const nn_chatbot_t *s = &a->model;
    bool tail = !a->log || s->session != a->session || lv_obj_get_scroll_bottom(a->log) <= 1;
    int32_t y = a->log ? lv_obj_get_scroll_y(a->log) : 0;
    int32_t prefs = a->preferences ? lv_obj_get_scroll_y(a->preferences) : 0;
    if (a->dialog) {
        nn_dialog_close(a->dialog);
        a->dialog = NULL;
    }
    lv_obj_clean(a->screen);
    a->time = a->log = a->preferences = a->preview = NULL;
    a->session = s->session;
    memset(a->controls, 0, sizeof a->controls);
    memset(a->ids, 0, sizeof a->ids);
    nn_ui_set_decimal_mark(s->vi ? ',' : '.');
    a->bar = a->field = NULL;
    if (s->route == NN_CHAT_SETUP && !s->operation && s->setup.editor != NN_CHAT_LIST) {
        editor(a);
        return;
    }
    a->bar = nn_status_bar_create(a->screen);
    nn_status_bar_set_time(a->bar, s->route == NN_CHAT_HOME ? "" : a->hm);
    nn_status_bar_item_t items[2];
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
    nn_status_bar_set_items(a->bar, items, n);
    lv_obj_t *body = nn_stack(a->screen, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_grow(body, 1);
    lv_obj_t *rail = nn_nav_rail_create(body, navigate, a);
    lv_obj_set_height(rail, lv_pct(100));
    static const char *icons[] = {LV_SYMBOL_HOME, LV_SYMBOL_ENVELOPE, LV_SYMBOL_SETTINGS};
    for (unsigned i = 0; i < 3; i++) {
        nn_nav_rail_add(rail, i, icons[i], tr(a, (bot_key_t)(BOT_HOME + i)));
        nn_nav_rail_set_disabled(rail, i, nn_chat_locked(s) && !(i == NN_CHAT_SETTINGS && nn_chat_can_cancel(s)));
    }
    nn_nav_rail_set_current(rail, s->route == NN_CHAT_SETUP ? NN_CHAT_SETTINGS : s->route);
    lv_obj_t *p = a->page = column(body);
    lv_obj_set_height(p, lv_pct(100));
    lv_obj_set_flex_grow(p, 1);
    lv_obj_set_style_pad_all(p, nn_ui_tokens()->space_md, 0);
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
        break;
    }
    if (s->confirm) {
        const nn_dialog_config_t cfg = {.status = NN_DIALOG_STATUS_WARNING,
                                        .icon = LV_SYMBOL_WARNING,
                                        .title = tr(a, BOT_CONFIRM),
                                        .body = tr(a, BOT_WARNING),
                                        .dismiss = tr(a, BOT_CANCEL),
                                        .confirm = tr(a, BOT_SETUP),
                                        .on_done = done,
                                        .context = a};
        a->dialog = nn_dialog_create(a->screen, a->controls[NN_CHAT_ASK], &cfg);
    }
}
static void release(lv_event_t *e) { lv_free(lv_event_get_user_data(e)); }
nn_chat_app_t *nn_chat_app_create(lv_obj_t *screen, const nn_hal_t *hal, const nn_chat_config_t *config)
{
    if (!screen || !hal || !hal->wall_clock || !config) return NULL;
    if (config->server_url && strlen(config->server_url) > NN_CHAT_URL_BYTES) return NULL;
    if (config->assistant_name && strlen(config->assistant_name) > NN_CHAT_ASSISTANT_NAME_BYTES) return NULL;
    app_t *a = lv_malloc_zeroed(sizeof *a);
    if (!a) return NULL;
    a->screen = screen;
    a->hal = hal;
    a->config = *config;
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
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_event_cb(screen, release, LV_EVENT_DELETE, a);
    if (config->no_saved_wifi) nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_FIRST}, 0);
    return a;
}
const nn_chatbot_t *nn_chat_app_state(const app_t *a) { return &a->model; }
void nn_chat_app_event(app_t *a, const nn_chat_event_t *event, uint32_t now)
{
    a->now = now;
#ifdef ESP_PLATFORM
    if ((event->kind == NN_CHAT_REPORT || event->kind == NN_CHAT_SAVE) &&
        event->data.preference.key == NN_CHAT_LANGUAGE) return;
#endif
    nn_chat_editor_t editing = a->model.setup.editor;
    nn_chat_lunar_t previous = a->model.lunar;
    nn_chat_request_t r = nn_chat_reduce(&a->model, event, now);
    if (event->kind == NN_CHAT_ACTIVITY) return;
    /* Keep the active LVGL field and cursor across unrelated reports. */
    if (a->field && !a->model.operation && editing == a->model.setup.editor && !r.id) return;
    /* The HAL clock advances in poll. Sync timestamps alone must not interrupt a drag or modal. */
    if (event->kind == NN_CHAT_CLOCK) {
        const nn_chat_lunar_t *l = &a->model.lunar;
        if (a->model.route != NN_CHAT_HOME ||
            (previous.state == l->state && previous.date == l->date && previous.day == l->day &&
             previous.month == l->month && previous.year == l->year && previous.leap == l->leap))
            return;
    }
    if (event->kind == NN_CHAT_WEATHER && a->model.route != NN_CHAT_HOME) return;
    if (event->kind == NN_CHAT_ABOUT && a->model.route != NN_CHAT_SETTINGS) return;
    if (event->kind == NN_CHAT_MESSAGE)
        a->messages = true;
    else
        a->dirty = true;
    if (!r.id) return;
    bool sent = a->config.send && a->config.send(a->config.context, &r);
    if (r.kind == NN_CHAT_CONNECT) {
        volatile char *password = r.data.connect.password;
        for (size_t i = 0; i < sizeof r.data.connect.password; i++) password[i] = 0;
    }
    if (sent) return;
    if (r.kind >= NN_CHAT_SCAN) {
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
    uint32_t pending[] = {s->pending[0].id, s->pending[1].id, s->pending[2].id};
    nn_chat_route_t route = s->route;
    nn_chat_reduce(s, &(nn_chat_event_t){.kind = NN_CHAT_TICK}, now);
    if (route != s->route) a->dirty = true;
    for (unsigned i = 0; i < 3; i++)
        if (!a->field && pending[i] != s->pending[i].id) a->dirty = true;
    nn_hal_wall_time_t wall = a->hal->wall_clock(a->hal->context);
    struct tm date = {0};
    uint32_t day = s->lunar.state == NN_CHAT_FRESH ? local_date(wall, &date) : 0;
    char hm[8] = "";
    if (day) local_time(hm, sizeof hm, wall.at, wall.utc_offset_minutes);
    if (s->route == NN_CHAT_HOME && (a->day != day || a->offset != wall.utc_offset_minutes)) a->dirty = true;
    a->day = day;
    a->offset = wall.utc_offset_minutes;
    if (strcmp(hm, a->hm)) {
        memcpy(a->hm, hm, sizeof hm);
        if (!a->dirty) {
            if (a->time)
                lv_label_set_text(a->time, hm);
            else if (a->bar)
                nn_status_bar_set_time(a->bar, hm);
        }
    }
    if (a->dirty)
        compose(a, &date);
    else if (a->messages && a->log && s->count)
        transcript(a, lv_obj_get_scroll_bottom(a->log) <= 1, lv_obj_get_scroll_y(a->log));
    a->messages = a->dirty = false;
}
