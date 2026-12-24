/* Shared assistant navigation, launcher and quick controls. State lives in nn_chatbot. */
#include "nn_chat_internal.h"
#include "nn_app_header.h"
#include "nn_button.h"
#include "nn_list.h"
#include "nn_empty_state.h"
#include "nn_parts.h"
#include "nn_slider.h"
#include "nn_status_dot.h"
#include "nn_toggle.h"
#include <stdio.h>

LV_FONT_DECLARE(nn_font_desk_24);
LV_FONT_DECLARE(nn_font_network_28);
enum { TEXT, DIM, HEADING, SURFACE, SCRIM, RULE, ICON, MARK, CURRENT, N_STYLES };
static lv_style_t *st;

static void styles(const nn_tokens_t *t)
{
    if (!nn_style_array(&st, N_STYLES)) return;
    nn_type(st + TEXT, t->type_body_size, t->font_weight_regular, t->type_body_line_height, t->text_primary);
    nn_type(st + DIM, t->type_caption_size, t->font_weight_regular, t->type_caption_line_height, t->text_secondary);
    nn_type(st + HEADING, t->type_title_size, t->font_weight_semibold, t->type_title_line_height, t->text_primary);
    nn_surface(st + SURFACE, t->bg_surface_1, 0);
    nn_surface(st + SCRIM, t->bg_scrim, 0);
    lv_style_set_bg_opa(st + SCRIM, t->opacity_scrim);
    lv_style_set_border_width(st + RULE, t->stroke_border);
    lv_style_set_border_color(st + RULE, nn_color(t->border_default));
    lv_style_set_border_side(st + RULE, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_text_font(st + ICON, &nn_font_desk_24);
    lv_style_set_text_color(st + ICON, nn_color(t->text_primary));
    nn_surface(st + MARK, t->border_strong, t->radius_pill);
    nn_surface(st + CURRENT, t->text_primary, t->radius_pill);
}

static lv_obj_t *line(lv_obj_t *parent)
{
    lv_obj_t *l = nn_stack(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(l, nn_ui_tokens()->space_xs, 0);
    return l;
}

static lv_obj_t *words(lv_obj_t *p, const char *text, int role)
{
    lv_obj_t *l = nn_words(p, text, st + role);
    lv_obj_set_width(l, LV_SIZE_CONTENT);
    return l;
}

static void post(app_t *a, nn_chat_event_kind_t kind, unsigned index)
{
    nn_chat_event_t e = {.kind = kind};
    if (kind == NN_CHAT_NAV) e.data.route = (nn_chat_route_t)index;
    else e.data.index = index;
    nn_chat_app_event(a, &e, a->now);
}

static void activate(lv_event_t *e)
{
    const nn_chat_action_t *action = lv_event_get_user_data(e);
    post(action->app, action->event, action->index);
}

static void bind(app_t *a, lv_obj_t *button, nn_chat_event_kind_t event, unsigned index)
{
    LV_ASSERT(a->action_count < sizeof a->actions / sizeof *a->actions);
    nn_chat_action_t *action = &a->actions[a->action_count++];
    *action = (nn_chat_action_t){a, event, index};
    lv_obj_add_event_cb(button, activate, LV_EVENT_CLICKED, action);
    lv_obj_set_press_lock(button, true);
}

/* Use the same leading icon slot as other Buttons, with the assistant glyph subset. */
static lv_obj_t *nav_button(lv_obj_t *p, const char *icon, const char *label, bool filled)
{
    lv_obj_t *b = nn_button_create(p);
    nn_button_set_variant(b, filled ? NN_BUTTON_VARIANT_SECONDARY : NN_BUTTON_VARIANT_GHOST);
    nn_button_set_size(b, NN_BUTTON_SIZE_SM);
    if (label) nn_button_set_text(b, label);
    if (icon) {
        nn_button_set_icon(b, icon);
        lv_obj_set_style_text_font(lv_obj_get_child(b, 0), &nn_font_desk_24, 0);
    }
    return b;
}

static lv_obj_t *action(app_t *a, lv_obj_t *p, const char *icon, const char *label,
                        nn_chat_event_kind_t event, unsigned index, bool filled)
{
    lv_obj_t *b = nav_button(p, icon, label, filled);
    bind(a, b, event, index);
    return b;
}

void nn_chat_controls_tap(uint32_t id, void *context)
{
    (void)id;
    post(context, NN_CHAT_CONTROLS, 0);
}

void nn_chat_desk_refresh_network(app_t *a)
{
    const nn_chatbot_t *s = &a->model;
    bool online = s->wifi == NN_CHAT_CONNECTED;
    if (a->header_network) {
        nn_app_header_set_network(a->header_network,
            online ? NULL : tr(a, s->wifi == NN_CHAT_OFFLINE ? BOT_OFFLINE : BOT_RECONNECTING),
            s->launcher ? tr(a, BOT_CONNECTED) : NULL);
    }
    if (a->panel_wifi) {
        lv_obj_t *wifi = a->panel_wifi;
        static const char *const bars[] = {u8"\uebe4", u8"\uebd6", u8"\uebe1", u8"\ue1ba"};
        nn_list_item_set_title(wifi, tr(a, online ? BOT_CONNECTED :
                                        s->wifi == NN_CHAT_RECONNECTING ? BOT_RECONNECTING : BOT_OFFLINE));
        nn_list_item_set_subtitle(wifi, online && s->ssid ? s->ssid : tr(a, BOT_SETUP));
        nn_list_item_set_icon(wifi, online && s->bars ? bars[s->bars - 1] :
                                   online ? LV_SYMBOL_WIFI : LV_SYMBOL_WARNING);
        lv_obj_t *icon = lv_obj_get_child(wifi, 0);
        if (online && s->bars) lv_obj_set_style_text_font(icon, &nn_font_network_28, 0);
        else lv_obj_remove_local_style_prop(icon, LV_STYLE_TEXT_FONT, 0);
    }
    if (a->panel_voice && !s->save_error) nn_chat_update_voice_dot(a, a->panel_voice);
}

static void header_clock(app_t *a, lv_obj_t *p)
{
    nn_app_header_space(p);
    a->time = nn_app_header_time(p, *a->hm ? a->hm : "--:--");
    a->header_network = nn_app_header_network(p);
    nn_chat_desk_refresh_network(a);
    bind(a, nn_app_header_button(p, NN_APP_ICON_CONTROLS), NN_CHAT_CONTROLS, 0);
}

static uint32_t shift_month(uint32_t ym, int step)
{
    if (step < 0) return ym % 100 == 1 ? ym - 89 : ym - 1;
    return ym % 100 == 12 ? ym + 89 : ym + 1;
}

void nn_chat_month_header(app_t *a, uint32_t ym, const char *title)
{
    lv_obj_t *h = nn_app_header_create(a->screen);
    lv_obj_t *prev = action(a, h, u8"\ue5cb", NULL, NN_CHAT_MONTH, shift_month(ym, -1), false);
    lv_obj_set_state(prev, LV_STATE_DISABLED, ym <= NN_CHAT_FIRST_MONTH || a->model.operation);
    nn_app_header_title(h, title);
    lv_obj_t *next = action(a, h, u8"\ue5cc", NULL, NN_CHAT_MONTH, shift_month(ym, 1), false);
    lv_obj_set_state(next, LV_STATE_DISABLED, !ym || ym >= NN_CHAT_LAST_MONTH || a->model.operation);
    lv_obj_t *today = action(a, h, NULL, tr(a, DESK_TODAY), NN_CHAT_MONTH, 0, true);
    lv_obj_set_state(today, LV_STATE_DISABLED, !ym || a->model.operation);
    header_clock(a, h);
}

void nn_chat_footer(app_t *a)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const nn_chatbot_t *s = &a->model;
    lv_obj_t *f = a->footer = nn_app_header_create(a->screen);
    lv_obj_set_style_border_side(f, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_pad_ver(f, t->space_xs, 0);
    bool chat = s->route == NN_CHAT_CHAT, settings = s->route == NN_CHAT_SETTINGS;
    bool calendar = s->route == NN_CHAT_HOME && s->calendar;
    lv_obj_t *b[4];
    b[0] = action(a, f, chat ? u8"\ue9b2" : u8"\ue0c9", tr(a, chat ? BOT_HOME : BOT_CHAT),
                  NN_CHAT_NAV, chat ? NN_CHAT_HOME : NN_CHAT_CHAT, false);
    b[1] = action(a, f, settings ? u8"\ue9b2" : u8"\ue8b8", NULL, NN_CHAT_NAV,
                  settings ? NN_CHAT_HOME : NN_CHAT_SETTINGS, false);
    lv_obj_set_flex_grow(words(f, "", DIM), 1);
    b[2] = action(a, f, calendar ? u8"\uefd6" : u8"\uebcc", tr(a, calendar ? DESK_CLOCK : DESK_CALENDAR),
                  calendar ? NN_CHAT_NAV : NN_CHAT_CALENDAR, NN_CHAT_HOME, false);
    b[3] = action(a, f, u8"\ue5c3", tr(a, DESK_APPS), NN_CHAT_APPS, 0, true);
    for (unsigned i = 0; i < 4; i++) lv_obj_set_state(b[i], LV_STATE_DISABLED, nn_chat_locked(s));
    if (s->route == NN_CHAT_HOME) {
        lv_obj_t *marks = line(f);
        lv_obj_set_ignore_layout(marks, true);
        lv_obj_set_width(marks, LV_SIZE_CONTENT);
        lv_obj_center(marks);
        for (unsigned i = 0; i < 2; i++) {
            bool current = i == (unsigned)calendar;
            lv_obj_t *m = nn_stack(marks, LV_FLEX_FLOW_ROW);
            lv_obj_set_size(m, current ? t->space_lg : t->space_xs, t->space_xs);
            lv_obj_add_style(m, st + (current ? CURRENT : MARK), 0);
        }
    }
}

enum { PAGE_SIZE = NN_CHAT_APPS_PER_PAGE, COLUMNS = 4 };
static void launch_media(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    nn_model_media_kind_t kind = lv_obj_get_user_data(lv_event_get_current_target(event)) ?
        NN_MODEL_MEDIA_KIND_TV : NN_MODEL_MEDIA_KIND_YT;
    nn_media_app_show(app->media, kind);
}
static void launch_caro(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    nn_caro_app_show(app->caro);
}
static void launch_game(lv_event_t *event) { nn_chat_game_launch(lv_event_get_user_data(event)); }
static lv_event_cb_t launch(unsigned id)
{
    return id == NN_CHAT_APP_GAME ? launch_game : id == NN_CHAT_APP_GAMES ? launch_caro : launch_media;
}

static bool hidden(const app_t *a, nn_chat_app_id_t id) { return id == NN_CHAT_APP_GAME && !a->game.available; }

unsigned nn_chat_app_count(const app_t *a)
{
    unsigned count = 0;
    for (unsigned i = 0; i < a->config.app_count; i++) count += !hidden(a, a->apps[i]);
    return count;
}

/* The apps that cover the assistant. They are not destinations of nn_chatbot, so their buttons open them directly. */
static const char *cover_name(const app_t *a, unsigned id)
{
    if (id == NN_CHAT_APP_YOUTUBE) return "YouTube";
    if (id == NN_CHAT_APP_TV) return a->model.vi ? u8"Truy\u1ec1n h\u00ecnh" : "TV";
    return tr(a, id == NN_CHAT_APP_GAME ? DESK_GAME : DESK_GAMES);
}

void nn_chat_launcher(app_t *a)
{
    static const struct {
        bot_key_t key;
        const char *icon;
        nn_chat_event_kind_t event;
        unsigned index;
    } items[] = {
        {BOT_CHAT, u8"\ue0c9", NN_CHAT_NAV, NN_CHAT_CHAT},
        {BOT_SETTINGS, u8"\ue8b8", NN_CHAT_NAV, NN_CHAT_SETTINGS},
        {DESK_WIFI, u8"\ue63e", NN_CHAT_ASK, 0},
        {DESK_CALENDAR, u8"\uebcc", NN_CHAT_CALENDAR, 0},
        {DESK_CLOCK, u8"\uefd6", NN_CHAT_NAV, NN_CHAT_HOME},
        {DESK_CONTROLS, u8"\ue429", NN_CHAT_CONTROLS, 0},
        {BOT_VOLUME, u8"\ue050", NN_CHAT_CONTROLS, 0},
        {DESK_BRIGHTNESS, u8"\ue3ab", NN_CHAT_CONTROLS, 0},
        {DESK_MUTE, u8"\ue04f", NN_CHAT_CONTROLS, 0},
        {BOT_CHAT, LV_SYMBOL_PLAY, NN_CHAT_BACK, 0},
        {BOT_CHAT, LV_SYMBOL_VIDEO, NN_CHAT_BACK, 0},
        {BOT_CHAT, u8"\uea28", NN_CHAT_BACK, 0},
        {BOT_CHAT, u8"\ue338", NN_CHAT_BACK, 0},
    };
    const nn_tokens_t *t = nn_ui_tokens();
    unsigned page = a->model.app_page, count = 0;
    nn_chat_app_id_t apps[NN_CHAT_APP_COUNT];
    for (unsigned i = 0; i < a->config.app_count; i++) if (!hidden(a, a->apps[i])) apps[count++] = a->apps[i];
    lv_obj_t *h = nn_app_header_create(a->screen);
    bind(a, nn_app_header_button(h, NN_APP_ICON_BACK), NN_CHAT_BACK, 0);
    nn_app_header_title(h, tr(a, DESK_APPS));
    header_clock(a, h);
    lv_obj_t *grid = nn_stack(a->screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(grid, 1);
    lv_obj_set_style_pad_all(grid, t->space_lg, 0);
    lv_obj_set_style_pad_row(grid, t->space_md, 0);
    lv_obj_set_flex_align(grid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    if (!count) nn_empty_state_create(grid, NN_EMPTY_STATE_EMPTY, LV_SYMBOL_LIST, tr(a, DESK_EMPTY), NULL, NULL, NULL, NULL);
    lv_obj_t *r = NULL;
    unsigned end = (page + 1) * PAGE_SIZE;
    if (end > count) end = count;
    for (unsigned i = page * PAGE_SIZE; i < end; i++) {
        if (!(i % COLUMNS)) {
            r = line(grid);
            lv_obj_set_style_pad_column(r, t->space_md, 0);
        }
        unsigned id = apps[i];
        lv_obj_t *b;
        if (id >= NN_CHAT_APP_YOUTUBE) {
            b = nn_button_create(r);
            nn_button_set_variant(b, NN_BUTTON_VARIANT_SECONDARY);
            nn_button_set_text(b, cover_name(a, id));
            lv_obj_set_user_data(b, (void *)(uintptr_t)(id == NN_CHAT_APP_TV));
            lv_obj_add_event_cb(b, launch(id), LV_EVENT_CLICKED, a);
        } else b = action(a, r, NULL, tr(a, items[id].key), items[id].event, items[id].index, true);
        /* A stacked icon leaves the full button width available for its label. */
        lv_obj_move_to_index(words(b, items[id].icon, id == NN_CHAT_APP_YOUTUBE || id == NN_CHAT_APP_TV ? TEXT : ICON), 0);
        lv_obj_t *label = lv_obj_get_child(b, -1);
        lv_label_set_max_lines(label, 2);
        lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_flex_flow(b, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(b, t->space_sm, 0);
        lv_obj_set_style_pad_hor(b, t->space_xs, 0);
        lv_obj_set_height(b, t->control_height_sm + t->control_height_sm);
        lv_obj_set_flex_grow(b, 1);
    }
    for (unsigned i = end; r && i % COLUMNS; i++) lv_obj_set_flex_grow(line(r), 1);
    if (count > PAGE_SIZE) {
        lv_obj_t *pager = line(a->screen);
        lv_obj_set_flex_align(pager, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_state(action(a, pager, u8"\ue5cb", NULL, NN_CHAT_APP_PAGE, page ? page - 1 : 0, false),
                         LV_STATE_DISABLED, !page);
        lv_label_set_text_fmt(words(pager, "", DIM), "%u / %u", page + 1, (count + PAGE_SIZE - 1) / PAGE_SIZE);
        lv_obj_set_state(action(a, pager, u8"\ue5cc", NULL, NN_CHAT_APP_PAGE, page + 1, false),
                         LV_STATE_DISABLED, (page + 1) * PAGE_SIZE >= count);
    }
}

static void panel_change(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    lv_obj_t *obj = lv_event_get_target_obj(e);
    nn_chat_event_t event = {.kind = NN_CHAT_SAVE};
    if (nn_toggle_is(obj)) {
        event.data.preference.key = NN_CHAT_SET_MUTE;
        event.data.preference.value = nn_toggle_get_checked(obj);
    } else {
        unsigned index = obj == a->panel_slider[1];
        int value = nn_slider_get_value(obj);
        if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
            lv_label_set_text_fmt(a->panel_readout[index], "%d%%", value);
            return;
        }
        event.data.preference.key = index ? NN_CHAT_SET_BRIGHTNESS : NN_CHAT_VOLUME;
        event.data.preference.value = value;
    }
    nn_chat_app_event(a, &event, a->now);
}

static void panel_range_refresh(app_t *a, unsigned i)
{
    const nn_chatbot_t *s = &a->model;
    const nn_chat_pending_t *pending = i ? &s->brightness_pending : &s->pending[NN_CHAT_VOLUME];
    /* The software dimmer lies below the video plane. */
    bool ready = i ? s->brightness_ready && (!a->plane || a->video_brightness) : s->volume_ready;
    int v = pending->id ? pending->desired : i ? s->brightness : s->volume;
    lv_obj_set_hidden(a->panel_saving[i], !pending->id);
    lv_obj_remove_style(a->panel_readout[i], st + (ready ? DIM : TEXT), 0);
    lv_obj_add_style(a->panel_readout[i], st + (ready ? TEXT : DIM), 0);
    if (ready) lv_label_set_text_fmt(a->panel_readout[i], "%d%%", v);
    else lv_label_set_text(a->panel_readout[i], tr(a, DESK_UNAVAILABLE));
    lv_obj_t *slider = a->panel_slider[i];
    nn_slider_set_range(slider, i ? 0 : s->min, i ? 100 : s->max);
    nn_slider_set_step(slider, i ? 1 : s->step);
    nn_slider_set_value(slider, v);
    lv_obj_set_state(slider, LV_STATE_DISABLED, !ready || pending->id || s->operation);
}

static void panel_range(app_t *a, lv_obj_t *p, unsigned i)
{
    lv_obj_t *group = nn_stack(p, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(group, 1);
    lv_obj_t *r = line(group);
    lv_obj_t *icon = words(r, i ? u8"\ue3ab" : u8"\ue050", ICON);
    if (!i) a->panel_volume_icon = icon;
    lv_obj_set_flex_grow(words(r, tr(a, i ? DESK_BRIGHTNESS : BOT_VOLUME), TEXT), 1);
    a->panel_saving[i] = words(r, tr(a, BOT_SAVING), DIM);
    a->panel_readout[i] = words(r, "", DIM);
    lv_obj_t *slider = a->panel_slider[i] = nn_slider_create(group);
    lv_obj_add_event_cb(slider, panel_change, LV_EVENT_VALUE_CHANGED, a);
    lv_obj_add_event_cb(slider, panel_change, LV_EVENT_READY, a);
}

static lv_obj_t *tile(lv_obj_t *p, const char *title, const char *subtitle, bool interactive, uint8_t weight)
{
    lv_obj_t *list = nn_list_create(p);
    lv_obj_set_flex_grow(list, weight);
    lv_obj_t *item = nn_list_item_create(list, interactive ? NN_LIST_ITEM_BEHAVIOR_INTERACTIVE
                                                         : NN_LIST_ITEM_BEHAVIOR_STATIC);
    nn_list_item_set_title(item, title);
    nn_list_item_set_subtitle(item, subtitle);
    return item;
}

static void next_theme(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    int next = a->model.theme == NN_CHAT_THEME_AUTO ? NN_CHAT_THEME_DARK : a->model.theme + 1;
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_SAVE,
                      .data.preference = {NN_CHAT_SET_THEME, next}}, a->now);
}

void nn_chat_panel_close(app_t *a)
{
    if (!a->shade) return;
    if (a->media) nn_player_lvgl_set_cover(nn_media_app_player(a->media), NULL);
    lv_obj_delete(a->shade);
    a->shade = a->panel_time = NULL;
    a->theme_tile = NULL;
    a->panel_wifi = a->panel_voice = NULL;
}

static void panel_back(lv_event_t *e) { post(lv_event_get_user_data(e), NN_CHAT_BACK, 0); }
static void panel_wifi(lv_event_t *e) { post(lv_event_get_user_data(e), NN_CHAT_ASK, 0); }

void nn_chat_panel_refresh(app_t *a)
{
    const nn_chatbot_t *s = &a->model;
    lv_label_set_text(a->panel_time, *a->hm ? a->hm : "--:--");
    lv_label_set_text(a->panel_volume_icon, s->muted ? u8"\ue04f" : u8"\ue050");
    panel_range_refresh(a, 0);
    panel_range_refresh(a, 1);
    nn_list_item_set_subtitle(a->panel_mute, tr(a, s->mute_pending.id ? BOT_SAVING :
        !s->mute_ready ? DESK_UNAVAILABLE : s->muted ? DESK_ON : DESK_OFF));
    nn_toggle_set_checked(a->panel_toggle, s->mute_pending.id ? !!s->mute_pending.desired : s->muted);
    nn_toggle_set_pending(a->panel_toggle, s->mute_pending.id != 0);
    lv_obj_set_state(a->panel_toggle, LV_STATE_DISABLED, !s->mute_ready || s->operation);
    lv_obj_set_state(a->panel_wifi, LV_STATE_DISABLED, s->operation != NN_CHAT_NORMAL);
    if (s->save_error)
        nn_status_dot_set_status(a->panel_voice, NN_STATUS_DOT_STATUS_CRITICAL, tr(a, BOT_SAVEERROR));
    nn_chat_desk_refresh_network(a);
    nn_chat_refresh_theme(a);
}

void nn_chat_panel(app_t *a)
{
    const nn_tokens_t *t = nn_ui_tokens();
    if (a->shade) {
        nn_chat_panel_refresh(a);
        return;
    }
    lv_obj_t *shade = a->shade = nn_stack(a->plane ? a->plane :
        lv_display_get_layer_top(lv_obj_get_display(a->screen)), LV_FLEX_FLOW_COLUMN);
    lv_obj_set_height(shade, lv_pct(100));
    /* The host blends what is painted into every frame. Over video a scrim would add the rest of the panel. */
    if (!a->plane) lv_obj_add_style(shade, st + SCRIM, 0);
    lv_obj_set_clickable(shade, true);
    lv_obj_set_press_lock(shade, true);
    lv_obj_t *panel = nn_stack(shade, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_clickable(panel, true);
    lv_obj_set_press_lock(panel, true);
    lv_obj_add_style(panel, st + SURFACE, 0);
    lv_obj_add_style(panel, st + RULE, 0);
    lv_obj_set_style_pad_bottom(panel, t->space_md, 0);
    lv_obj_t *h = nn_app_header_create(panel);
    a->panel_time = words(h, *a->hm ? a->hm : "--:--", HEADING);
    lv_obj_set_flex_grow(words(h, tr(a, DESK_CONTROLS), TEXT), 1);
    a->panel_voice = nn_chat_voice_dot(a, h);
    lv_obj_t *close = nav_button(h, u8"\ue5cd", NULL, false);
    lv_obj_set_press_lock(close, true);
    lv_obj_add_event_cb(close, panel_back, LV_EVENT_CLICKED, a);
    lv_obj_t *r = line(panel);
    lv_obj_set_style_pad_hor(r, t->space_lg, 0);
    lv_obj_set_style_pad_top(r, t->space_lg, 0);
    lv_obj_set_style_pad_column(r, t->space_lg, 0);
    panel_range(a, r, 0);
    panel_range(a, r, 1);

    r = line(panel);
    lv_obj_set_style_pad_hor(r, t->space_sm, 0);
    a->panel_mute = tile(r, tr(a, DESK_MUTE), "", false, 11);
    a->panel_toggle = nn_toggle_create(nn_list_item_get_trailing(a->panel_mute));
    lv_obj_add_event_cb(a->panel_toggle, panel_change, LV_EVENT_VALUE_CHANGED, a);
    a->panel_wifi = tile(r, "", "", true, 15);
    lv_obj_set_press_lock(a->panel_wifi, true);
    lv_obj_add_event_cb(a->panel_wifi, panel_wifi, LV_EVENT_CLICKED, a);
    a->theme_tile = tile(r, "", "", true, 10);
    nn_list_item_set_chevron(a->theme_tile, false);
    lv_obj_set_style_pad_hor(a->theme_tile, t->space_sm, 0);
    nn_list_item_set_icon(a->theme_tile, u8"\uf159");
    lv_obj_set_style_text_font(lv_obj_get_child(a->theme_tile, 0), &nn_font_desk_24, 0);
    lv_obj_set_press_lock(a->theme_tile, true);
    lv_obj_add_event_cb(a->theme_tile, next_theme, LV_EVENT_CLICKED, a);
    nn_chat_panel_refresh(a);
    lv_obj_t *handle = line(panel);
    lv_obj_set_style_margin_top(handle, t->space_md, 0);
    lv_obj_set_size(handle, t->control_height_lg, t->space_2xs);
    lv_obj_add_style(handle, st + MARK, 0);
    if (a->plane) nn_player_lvgl_set_cover(nn_media_app_player(a->media), panel);
}

/* Run before LVGL's object click. Preserve ordinary taps and let local drags finish. */
static nn_swipe_owner_t owner(app_t *a, lv_obj_t *target, int32_t y)
{
    const nn_chatbot_t *s = &a->model;
    const lv_obj_t *media = a->media ? nn_media_app_root(a->media) : NULL;
    const lv_obj_t *player = a->media ? nn_player_lvgl_root(nn_media_app_player(a->media)) : NULL;
    const lv_obj_t *caro = a->caro ? nn_caro_app_root(a->caro) : NULL;
    if (a->media && nn_media_app_editing(a->media) && !s->panel) return NN_SWIPE_IGNORE;
    if (a->field || s->confirm || !target) return NN_SWIPE_IGNORE;
    for (lv_obj_t *o = target; o; o = lv_obj_get_parent(o)) {
        if (nn_slider_is(o) || nn_toggle_is(o) || o == a->preferences || o == a->log || o == a->network_list)
            return NN_SWIPE_IGNORE;
        if (o == a->shade) return target == o ? NN_SWIPE_SHADE : NN_SWIPE_PANEL;
        /* The media app and the game keep every contact except those from the top edge. */
        if (o == media || o == player || o == caro)
            return y < nn_ui_tokens()->gesture_edge ? NN_SWIPE_TOP : NN_SWIPE_IGNORE;
        if (o == a->month_grid) return NN_SWIPE_MONTH;
        if (o == a->screen)
            return s->launcher ? NN_SWIPE_LAUNCHER : s->route == NN_CHAT_HOME ? NN_SWIPE_HOME : NN_SWIPE_ROUTE;
    }
    return NN_SWIPE_IGNORE;
}

static void swipe(app_t *a, nn_swipe_action_t intent)
{
    const nn_chatbot_t *s = &a->model;
    switch (intent) {
    case NN_SWIPE_CONTROLS: post(a, NN_CHAT_CONTROLS, 0); break;
    case NN_SWIPE_APPS: post(a, NN_CHAT_APPS, 0); break;
    case NN_SWIPE_BACK: post(a, NN_CHAT_BACK, 0); break;
    case NN_SWIPE_CLOCK: if (s->calendar) post(a, NN_CHAT_NAV, NN_CHAT_HOME); break;
    case NN_SWIPE_CALENDAR: if (!s->calendar) post(a, NN_CHAT_CALENDAR, 0); break;
    case NN_SWIPE_MONTH_NEXT:
    case NN_SWIPE_MONTH_PREV:
        post(a, NN_CHAT_MONTH, shift_month(a->dates_key, intent == NN_SWIPE_MONTH_NEXT ? 1 : -1));
        break;
    case NN_SWIPE_APPS_NEXT:
        if ((s->app_page + 1) * PAGE_SIZE < nn_chat_app_count(a)) post(a, NN_CHAT_APP_PAGE, s->app_page + 1);
        break;
    case NN_SWIPE_APPS_PREV: if (s->app_page) post(a, NN_CHAT_APP_PAGE, s->app_page - 1); break;
    default: break;
    }
}

static void pointer(lv_event_t *e)
{
    app_t *a = lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);
    lv_indev_t *input = lv_event_get_target(e);
    if (code == LV_EVENT_DELETE) {
        if (input == a->plane_pointer) a->plane_pointer = NULL;
        else a->pointer = NULL;
        a->dragging = false;
        return;
    }
    if (lv_display_get_screen_active(lv_obj_get_display(a->screen)) != a->screen) return;
    if (code == LV_EVENT_INDEV_RESET) {
        nn_chat_gesture_cancel(&a->gesture);
        a->dragging = false;
        return;
    }
    if (code == LV_EVENT_CLICKED || code == LV_EVENT_SHORT_CLICKED) {
        if (a->suppress_click) lv_indev_stop_processing(input);
        return;
    }
    if (code != LV_EVENT_PRESSED && code != LV_EVENT_RELEASED) return;
    lv_point_t p;
    lv_indev_get_point(input, &p);
    if (code == LV_EVENT_PRESSED) {
        lv_obj_t *target = lv_event_get_param(e);
        const nn_tokens_t *t = nn_ui_tokens();
        nn_swipe_limits_t limits = {t->gesture_edge, t->gesture_travel, t->gesture_cross};
        a->suppress_click = false;
        a->dragging = target && nn_slider_is(target);
        nn_chat_gesture_start(&a->gesture, owner(a, target, p.y), limits, p.x, p.y, lv_obj_get_height(a->screen));
    } else {
        a->dragging = false;
        nn_swipe_action_t intent = nn_chat_gesture_end(&a->gesture, p.x, p.y);
        a->suppress_click = intent != NN_SWIPE_NONE;
        swipe(a, intent);
    }
}

static lv_indev_t *attach(app_t *a, const lv_display_t *display)
{
    for (lv_indev_t *d = lv_indev_get_next(NULL); d; d = lv_indev_get_next(d)) {
        if (lv_indev_get_type(d) != LV_INDEV_TYPE_POINTER || lv_indev_get_display(d) != display) continue;
        lv_indev_add_event_cb(d, pointer, LV_EVENT_ALL, a);
        return d;
    }
    return NULL;
}

void nn_chat_attach_pointer(app_t *a)
{
    nn_ui_register_styles(styles);
    if (!a->pointer) a->pointer = attach(a, lv_obj_get_display(a->screen));
    if (a->plane && !a->plane_pointer) a->plane_pointer = attach(a, lv_obj_get_display(a->plane));
}

void nn_chat_detach_plane(app_t *a)
{
    if (a->plane_pointer) lv_indev_remove_event_cb_with_user_data(a->plane_pointer, pointer, a);
    a->plane_pointer = NULL;
}

void nn_chat_detach_pointer(app_t *a)
{
    if (a->pointer) lv_indev_remove_event_cb_with_user_data(a->pointer, pointer, a);
    a->pointer = NULL;
    nn_chat_detach_plane(a);
    nn_chat_panel_close(a);
}
