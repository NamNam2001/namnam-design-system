#include "nn_panel_app.h"
#include "nn_ui.h"

#include <stdio.h>
#include <time.h>

/* The read deadline and background retry use the host's monotonic clock independent of wall adjustments. */
enum { SNAPSHOT_TIMEOUT_MS = 3000, SNAPSHOT_RETRY_MS = 5000, EVENTS_PER_POLL = 32 };

struct nn_panel_app {
    const nn_hal_t *hal;
    nn_panel_config_t config;
    nn_home_t home;
    nn_app_shell_t shell;
    nn_shell_renderer_t shell_ui;
    lv_obj_t *layout;
    lv_obj_t *content;
    uint32_t monotonic_ms;
    uint32_t attempted_at;
    uint32_t snapshot_id;
    bool waiting;
    bool started;
    nn_hal_wall_time_t time;
    nn_connection_view_t connection_drawn;
};

static lv_obj_t *column(lv_obj_t *parent)
{
    lv_obj_t *object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_set_clickable(object, false);
    lv_obj_set_scrollable(object, false);
    lv_obj_set_size(object, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(object, LV_FLEX_FLOW_COLUMN);
    return object;
}

static nn_model_timestamp_t now(void *context)
{
    nn_panel_app_t *app = context;
    return app->hal->wall_clock(app->hal->context).at;
}

static void clock_text(char *text, size_t capacity, nn_model_timestamp_t at, bool vi, void *context)
{
    const nn_panel_app_t *app = context;
    char clock[8];
    nn_home_hm(clock, sizeof(clock), at, app->time.utc_offset_minutes);
    const int64_t local = (int64_t)(at / 1000) + app->time.utc_offset_minutes * 60;
    const time_t seconds = (time_t)local;
    const struct tm *day = gmtime(&seconds);
    static const char *const weekdays[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static const char *const months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    if(!day || (int64_t)seconds != local) snprintf(text, capacity, "%s", clock);
    else if(vi) snprintf(text, capacity, "%s | %d/%d", clock, day->tm_mday, day->tm_mon + 1);
    else snprintf(text, capacity, "%s | %s, %s %d", clock, weekdays[day->tm_wday], months[day->tm_mon], day->tm_mday);
}

static void alarm_time_text(char *text, size_t capacity, nn_model_timestamp_t at, void *context)
{
    const nn_panel_app_t *app = context;
    nn_home_hm(text, capacity, at, app->time.utc_offset_minutes);
}

static void render_home(nn_panel_app_t *app)
{
    lv_obj_scroll_to_y(app->content, 0, LV_ANIM_OFF);
    nn_home_layout(&app->home, &app->shell, app->time.utc_offset_minutes);
}

static void failed(nn_panel_app_t *app, nn_model_timestamp_t at)
{
    app->waiting = false;
    app->attempted_at = app->monotonic_ms;
    app->home.phase = NN_HOME_ERROR;
    app->home.last_try = at;
    render_home(app);
}

static void request(nn_panel_app_t *app, bool loading)
{
    app->attempted_at = app->monotonic_ms;
    if(++app->snapshot_id == 0) app->snapshot_id++;
    app->home.last_try = now(app);
    if(loading) {
        app->home.phase = NN_HOME_LOADING;
        render_home(app);
    }
    const nn_hal_request_t tx = { .kind = NN_HAL_REQUEST_SNAPSHOT, .data.snapshot_id = app->snapshot_id };
    app->waiting = app->hal->send(app->hal->context, &tx);
    if(!app->waiting) failed(app, app->home.last_try);
}

void nn_panel_app_retry(nn_panel_app_t *app)
{
    app->started = true;
    request(app, true);
}

static void retry_clicked(lv_event_t *event)
{
    nn_panel_app_retry(lv_event_get_user_data(event));
}

static void open_area(nn_model_id_t id, void *context)
{
    nn_panel_app_t *app = context;
    if(app->config.open_area) app->config.open_area(id, app->config.context);
}

void nn_panel_app_enter_home(nn_panel_app_t *app)
{
    app->shell.screen = NN_SHELL_HOME;
    nn_app_shell_render(&app->shell_ui, NULL);
    render_home(app);
}

static void select_destination(nn_shell_destination_t destination, bool reselected, void *context)
{
    (void)reselected;
    nn_panel_app_t *app = context;
    if(destination == NN_SHELL_HOME) {
        nn_panel_app_enter_home(app);
        return;
    }
    app->shell.screen = NN_SHELL_HOME;
    nn_app_shell_render(&app->shell_ui, NULL);
    if(app->config.open_destination) app->config.open_destination(destination, app->config.context);
}

static bool send_ack(const nn_model_alarm_event_t *event, void *context)
{
    nn_panel_app_t *app = context;
    const nn_hal_request_t tx = { .kind = NN_HAL_SEND_ACKNOWLEDGMENT, .data.acknowledgment = *event };
    return app->hal->send(app->hal->context, &tx);
}

static void shell_changed(nn_shell_view_t view, void *context)
{
    nn_panel_app_t *app = context;
    if(app->shell_ui.rail) lv_obj_set_height(app->shell_ui.rail, lv_pct(100));
    if(app->connection_drawn.phase != view.connection.phase || app->connection_drawn.down_at != view.connection.down_at) {
        app->connection_drawn = view.connection;
        nn_home_update(&app->home, &app->shell, app->time.utc_offset_minutes);
    }
}

static void delete_app(lv_event_t *event)
{
    nn_panel_app_t *app = lv_event_get_user_data(event);
    if(app->shell_ui.alarm.dialog) lv_obj_delete(app->shell_ui.alarm.dialog);
    if(app->shell_ui.alarm.toast) lv_obj_delete(app->shell_ui.alarm.toast);
    lv_obj_delete(app->layout);
    nn_home_dispose(&app->home);
    lv_free(app);
}

nn_panel_app_t *nn_panel_app_create(lv_obj_t *screen, const nn_hal_t *hal, const nn_panel_config_t *config)
{
    if(!screen || !hal || !hal->wall_clock || !hal->send || !hal->receive || !config ||
       !config->alarms || config->alarm_capacity == 0) return NULL;
    nn_panel_app_t *app = lv_malloc_zeroed(sizeof(*app));
    if(!app) return NULL;
    app->hal = hal;
    app->config = *config;
    app->time = hal->wall_clock(hal->context);
    nn_app_shell_init(&app->shell, config->alarms, config->alarm_capacity);
    app->shell.clock = app->time.at;

    const nn_tokens_t *t = nn_ui_tokens();
    app->layout = column(screen);
    lv_obj_set_height(app->layout, lv_pct(100));
    lv_obj_set_style_bg_color(app->layout, nn_color(t->bg_canvas), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(app->layout, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_t *bar = column(app->layout);
    lv_obj_t *frame = column(app->layout);
    lv_obj_set_flex_flow(frame, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_grow(frame, 1);
    lv_obj_t *rail = column(frame);
    lv_obj_set_size(rail, LV_SIZE_CONTENT, lv_pct(100));
    app->content = column(frame);
    lv_obj_set_size(app->content, 0, lv_pct(100));
    lv_obj_set_flex_grow(app->content, 1);
    lv_obj_set_scrollable(app->content, true);
    lv_obj_set_scroll_dir(app->content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(app->content, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_pad_left(app->content, t->space_lg, LV_PART_MAIN);
    lv_obj_set_style_pad_right(app->content, t->space_lg, LV_PART_MAIN);
    lv_obj_set_style_pad_top(app->content, t->space_sm, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(app->content, t->space_lg, LV_PART_MAIN);
    lv_obj_set_style_pad_row(app->content, t->space_md, LV_PART_MAIN);
    lv_obj_t *banner = column(app->content);
    lv_obj_t *home = column(app->content);
    lv_obj_set_style_pad_row(home, t->space_md, LV_PART_MAIN);
    nn_home_init(&app->home, home, open_area, retry_clicked, app, config->vi);

    const nn_shell_slots_t slots = { .owner = screen, .bar_slot = bar, .rail_slot = rail, .banner_slot = banner,
        .now = now, .clock_text = clock_text, .select = select_destination, .changed = shell_changed,
        .alarm_time_text = alarm_time_text, .send_ack = send_ack, .context = app };
    nn_app_shell_bind(&app->shell_ui, &app->shell, &slots);
    if(config->vi) {
        app->shell_ui.vi = true;
        nn_app_shell_render(&app->shell_ui, NULL);
    }
    render_home(app);
    lv_obj_add_event_cb(screen, delete_app, LV_EVENT_DELETE, app);
    return app;
}

static bool receive(nn_panel_app_t *app, const nn_hal_event_t *event)
{
    switch(event->kind) {
        case NN_HAL_SNAPSHOT:
            if(!app->waiting || event->data.snapshot.request_id != app->snapshot_id) break;
            app->waiting = false;
            if(nn_home_snapshot(&app->home, &event->data.snapshot.record)) render_home(app);
            else failed(app, app->time.at);
            break;
        case NN_HAL_SNAPSHOT_ERROR:
            if(app->waiting && event->data.snapshot_error.request_id == app->snapshot_id)
                failed(app, event->data.snapshot_error.at);
            break;
        case NN_HAL_DEVICE_REPORT:
            nn_home_report(&app->home, &event->data.report);
            nn_home_update(&app->home, &app->shell, app->time.utc_offset_minutes);
            break;
        case NN_HAL_AVAILABILITY:
            if(event->data.availability.has_device_id) {
                nn_home_availability(&app->home, &event->data.availability);
                nn_home_update(&app->home, &app->shell, app->time.utc_offset_minutes);
            } else nn_app_shell_dispatch(&app->shell_ui,
                         &(nn_shell_event_t){ .kind = NN_SHELL_LINK, .data.link = event->data.availability });
            break;
        case NN_HAL_ALARM: {
            const nn_shell_event_t alarm = { .kind = NN_SHELL_ALARM, .data.alarm = event->data.alarm };
            const nn_alarm_change_t change = nn_app_shell_dispatch(&app->shell_ui, &alarm);
            if(change == NN_ALARM_APPLIED) nn_home_update(&app->home, &app->shell, app->time.utc_offset_minutes);
            return change != NN_ALARM_FULL;
        }
        case NN_HAL_COMMAND_RESULT:
            /* Home has no device commands. Its values come from snapshots and reported measurements. */
            break;
    }
    return true;
}

bool nn_panel_app_poll(nn_panel_app_t *app, uint32_t monotonic_ms)
{
    const nn_hal_wall_time_t old_time = app->time;
    app->monotonic_ms = monotonic_ms;
    app->time = app->hal->wall_clock(app->hal->context);
    if(!app->started) nn_panel_app_retry(app);
    nn_hal_event_t event;
    bool accepted = true;
    for(unsigned i = 0; i < EVENTS_PER_POLL && app->hal->receive(app->hal->context, &event); i++) {
        if(!receive(app, &event)) accepted = false;
    }
    if(app->time.utc_offset_minutes != old_time.utc_offset_minutes) {
        app->shell_ui.alarm.rendered = false;
        if(app->home.phase == NN_HOME_ERROR) render_home(app);
        else nn_home_update(&app->home, &app->shell, app->time.utc_offset_minutes);
    }
    if(app->time.at / 1000 != old_time.at / 1000 || app->time.utc_offset_minutes != old_time.utc_offset_minutes)
        nn_app_shell_dispatch(&app->shell_ui, &(nn_shell_event_t){ .kind = NN_SHELL_TICK, .data.tick = app->time.at });
    if(app->waiting && monotonic_ms - app->attempted_at >= SNAPSHOT_TIMEOUT_MS) failed(app, app->home.last_try);
    if(!app->waiting && app->home.phase == NN_HOME_ERROR && monotonic_ms - app->attempted_at >= SNAPSHOT_RETRY_MS)
        request(app, false);
    return accepted;
}

const nn_home_t *nn_panel_app_home(const nn_panel_app_t *app)
{
    return &app->home;
}

const nn_shell_renderer_t *nn_panel_app_shell(const nn_panel_app_t *app)
{
    return &app->shell_ui;
}
