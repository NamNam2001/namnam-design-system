#include "nn_home.h"
#include "nn_button.h"
#include "nn_device_card.h"
#include "nn_module_format.h"

#include <limits.h>
#include <string.h>

/* Screen composition follows panel.html: three columns on both embedded platforms. */
enum { HOME_COLUMNS = 3, LOADING_CARDS = 6 };
typedef enum { CRITICAL, WARNING, OFFLINE, NORMAL } health_t;
typedef struct { health_t health; size_t count; } area_status_t;
static const char *const icons[] = { LV_SYMBOL_HOME, LV_SYMBOL_LIST, LV_SYMBOL_REFRESH, LV_SYMBOL_DIRECTORY,
                                     LV_SYMBOL_EDIT, LV_SYMBOL_DRIVE };
static const char *const model_icons[] = { "dns", "groups", "air", "door_front", "desk", "warehouse" };

void nn_home_hm(char *text, size_t capacity, nn_model_timestamp_t at, int16_t offset_minutes)
{
    const int32_t utc = (int32_t)((at / 60000) % (24 * 60));
    const int32_t local = ((utc + offset_minutes) % (24 * 60) + 24 * 60) % (24 * 60);
    snprintf(text, capacity, "%02d:%02d", (int)(local / 60), (int)(local % 60));
}

void nn_home_init(nn_home_t *home, lv_obj_t *root, nn_home_area_intent_t open_area, lv_event_cb_t retry, void *context, bool vi)
{
    *home = (nn_home_t){ .root = root, .open_area = open_area, .retry_action = retry, .context = context, .vi = vi };
}

void nn_home_dispose(nn_home_t *home)
{
    lv_free(home->areas);
}

bool nn_home_snapshot(nn_home_t *home, const nn_model_snapshot_t *snapshot)
{
    if(snapshot->version != NN_MODEL_SNAPSHOT_VERSION || snapshot->areas_count > SIZE_MAX / sizeof(nn_home_area_t))
        return false;
    nn_home_area_t *areas = snapshot->areas_count ? lv_malloc_zeroed(snapshot->areas_count * sizeof(*areas)) : NULL;
    if(snapshot->areas_count && !areas) return false;
    for(size_t i = 0; i < snapshot->areas_count; i++) {
        const nn_model_area_t *area = &snapshot->areas[i];
        size_t d = 0;
        while(d < area->devices_count && strcmp(area->devices[d].id, area->primary_device_id) != 0) d++;
        if(d == area->devices_count) {
            lv_free(areas);
            return false;
        }
        areas[i] = (nn_home_area_t){ .id = area->id, .name = area->name, .icon = area->icon, .primary = area->devices[d] };
    }
    lv_obj_clean(home->root);
    lv_free(home->areas);
    home->areas = areas;
    home->count = snapshot->areas_count;
    home->phase = home->count ? NN_HOME_READY : NN_HOME_EMPTY;
    return true;
}

static nn_home_area_t *lookup(nn_home_t *home, nn_model_id_t id)
{
    if(!id) return NULL;
    for(size_t i = 0; i < home->count; i++) {
        if(strcmp(home->areas[i].primary.id, id) == 0) return &home->areas[i];
    }
    return NULL;
}

void nn_home_report(nn_home_t *home, const nn_model_device_report_t *event)
{
    nn_home_area_t *area = lookup(home, event->device_id);
    if(area && event->reported.at >= area->primary.reported.at) area->primary.reported = event->reported;
}

void nn_home_availability(nn_home_t *home, const nn_model_availability_event_t *event)
{
    nn_home_area_t *area = event->has_device_id ? lookup(home, event->device_id) : NULL;
    if(area && event->at >= area->availability_at) {
        area->primary.available = event->available;
        area->availability_at = event->at;
    }
}

static area_status_t area_status(const nn_home_area_t *area, const nn_app_shell_t *shell)
{
    const bool locked = nn_connection_view(shell->connection).locked;
    if(locked) return (area_status_t){ OFFLINE, 0 };
    area_status_t status = { area->primary.available ? NORMAL : OFFLINE, 0 };
    for(size_t i = 0; i < shell->center.count; i++) {
        const nn_alarm_condition_t *alarm = &shell->center.alarms[i];
        if(!alarm->active || !alarm->record.has_area_id || strcmp(alarm->record.area_id, area->id) != 0) continue;
        const health_t health = alarm->record.level == NN_MODEL_ALARM_LEVEL_CRITICAL ? CRITICAL : WARNING;
        if(health < status.health) status.health = health;
        status.count++;
    }
    return status;
}

static void paint_card(const nn_home_t *home, const nn_home_area_t *area, const nn_app_shell_t *shell, int16_t offset)
{
    const nn_model_reported_t *report = &area->primary.reported;
    const nn_model_reading_t *reading = &report->reading;
    const char *value = NULL, *unit = NULL;
    char number[24], words[96], time[8];
    if(report->has_reading) {
        if(reading->has_text) value = nn_module_text(reading->text, home->vi);
        else {
            float raw = 0;
            if(reading->has_temperature) { raw = reading->temperature; unit = "\xC2\xB0" "C"; }
            else if(reading->has_humidity) { raw = reading->humidity; unit = "%"; }
            else if(reading->has_co2) { raw = reading->co2; unit = "ppm"; }
            if(unit && raw >= (float)INT32_MIN && raw < -(float)INT32_MIN) {
                /* Match Intl.NumberFormat's integer rounding, including negative halves. */
                const int32_t integral = (int32_t)raw;
                const float fraction = raw - (float)integral;
                const int32_t rounded = integral + (fraction >= 0.5f) - (fraction <= -0.5f);
                nn_format_number(number, sizeof(number), rounded, 0);
                value = number;
            }
        }
    }
    nn_device_card_set_value(area->card, value, unit);

    const area_status_t status = area_status(area, shell);
    const nn_device_card_status_t tones[] = { NN_DEVICE_CARD_STATUS_CRITICAL, NN_DEVICE_CARD_STATUS_WARNING,
                                              NN_DEVICE_CARD_STATUS_OFFLINE, NN_DEVICE_CARD_STATUS_OK };
    const char *text = words;
    if(status.health == NORMAL) text = home->vi ? u8"B\u00ECnh th\u01B0\u1EDDng" : "Normal";
    else if(status.health == OFFLINE) {
        if(shell->connection.phase == NN_CONNECTION_RECONNECTING)
            text = home->vi ? u8"\u0110ang k\u1EBFt n\u1ED1i l\u1EA1i..." : "Reconnecting...";
        else {
            const nn_model_timestamp_t down = shell->connection.phase == NN_CONNECTION_OFFLINE ?
                                              shell->connection.down_at : area->availability_at;
            nn_home_hm(time, sizeof(time), down, offset);
            snprintf(words, sizeof(words), "%s %s", home->vi ? u8"M\u1EA5t k\u1EBFt n\u1ED1i t\u1EEB" : "Offline since", time);
        }
    } else {
        const char *label;
        if(status.health == CRITICAL) label = home->vi ? u8"c\u1EA3nh b\u00E1o nghi\u00EAm tr\u1ECDng" :
                                                               (status.count == 1 ? "critical alarm" : "critical alarms");
        else label = home->vi ? u8"c\u1EA3nh b\u00E1o" : (status.count == 1 ? "warning" : "warnings");
        snprintf(words, sizeof(words), "%zu %s", status.count, label);
    }
    nn_device_card_set_status(area->card, tones[status.health], text);
}

static lv_obj_t *box(lv_obj_t *parent)
{
    lv_obj_t *object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_set_clickable(object, false);
    lv_obj_set_scrollable(object, false);
    lv_obj_set_size(object, lv_pct(100), LV_SIZE_CONTENT);
    return object;
}

static const char *glyph(const char *icon)
{
    for(size_t i = 0; i < sizeof(icons) / sizeof(icons[0]); i++) {
        if(icon && strcmp(model_icons[i], icon) == 0) return icons[i];
    }
    return LV_SYMBOL_HOME;
}

typedef struct { nn_home_t *home; nn_model_id_t id; } card_intent_t;

static void card_event(lv_event_t *event)
{
    card_intent_t *intent = lv_event_get_user_data(event);
    if(lv_event_get_code(event) == LV_EVENT_DELETE) lv_free(intent);
    else if(lv_event_get_code(event) == LV_EVENT_CLICKED && intent->home->open_area)
        intent->home->open_area(intent->id, intent->home->context);
}

static lv_obj_t *cell(lv_obj_t *home, lv_obj_t **row, size_t index)
{
    const nn_tokens_t *t = nn_ui_tokens();
    if(index % HOME_COLUMNS == 0) {
        *row = box(home);
        lv_obj_set_flex_flow(*row, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_column(*row, t->space_md, LV_PART_MAIN);
    }
    lv_obj_t *column = box(*row);
    lv_obj_set_width(column, 0);
    lv_obj_set_flex_grow(column, 1);
    return column;
}

static void card(nn_home_t *home, nn_home_area_t *area, lv_obj_t *column)
{
    area->card = nn_device_card_create(column, NN_DEVICE_CARD_BEHAVIOR_INTERACTIVE);
    nn_device_card_set_title(area->card, nn_module_text(area->name, home->vi));
    nn_device_card_set_icon(area->card, glyph(area->icon));
    card_intent_t *intent = lv_malloc(sizeof(*intent));
    if(intent) {
        *intent = (card_intent_t){ home, area->id };
        lv_obj_add_event_cb(area->card, card_event, LV_EVENT_ALL, intent);
    }
}

/* Home-only placeholders mirror the web layout until Skeleton and EmptyState get public ports. */
static void skeleton_line(lv_obj_t *parent, int32_t width, int32_t height, bool circle)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *line = box(parent);
    lv_obj_set_size(line, width, height);
    lv_obj_set_style_bg_color(line, nn_color(t->skeleton_bg), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(line, circle ? LV_RADIUS_CIRCLE : t->skeleton_radius, LV_PART_MAIN);
}

static lv_obj_t *placeholder(lv_obj_t *column)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *root = box(column);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(root, t->device_card_padding, LV_PART_MAIN);
    lv_obj_set_style_pad_row(root, t->device_card_gap, LV_PART_MAIN);
    lv_obj_set_style_bg_color(root, nn_color(t->device_card_bg), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(root, nn_color(t->device_card_border), LV_PART_MAIN);
    lv_obj_set_style_border_width(root, t->stroke_border, LV_PART_MAIN);
    lv_obj_set_style_radius(root, t->device_card_radius, LV_PART_MAIN);
    lv_obj_t *header = box(root);
    lv_obj_set_height(header, LV_MAX(t->device_card_icon_size, t->device_card_control_height));
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    skeleton_line(header, t->skeleton_circle_size, t->skeleton_circle_size, true);
    skeleton_line(root, lv_pct(100), t->skeleton_line_body, false);
    skeleton_line(root, lv_pct(100), t->skeleton_line_headline, false);
    skeleton_line(root, lv_pct(100), t->skeleton_line_caption, false);
    return root;
}

static lv_obj_t *message_label(lv_obj_t *parent, const char *text, nn_font_role_t role, int32_t size,
                              int32_t height, uint16_t weight, uint32_t color)
{
    const lv_font_t *font = nn_ui_font(role, size, weight);
    int32_t top, bottom;
    nn_line_box(font, height, &top, &bottom);
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    lv_obj_set_width(label, lv_pct(100));
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, nn_color(color), LV_PART_MAIN);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_pad_top(label, top, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(label, bottom, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(label, top + bottom, LV_PART_MAIN);
    lv_label_set_text(label, text);
    return label;
}

static void message(nn_home_t *home, int16_t offset_minutes)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const bool error = home->phase == NN_HOME_ERROR;
    const nn_model_localized_text_t empty_title = { "No areas yet", u8"Ch\u01B0a c\u00F3 khu v\u1EF1c n\u00E0o" };
    const nn_model_localized_text_t empty_body = { "Add them in the controller setup.",
        u8"Th\u00EAm khu v\u1EF1c trong ph\u1EA7n c\u00E0i \u0111\u1EB7t b\u1ED9 \u0111i\u1EC1u khi\u1EC3n." };
    const nn_model_localized_text_t error_title = { "Could not read the configuration", u8"Kh\u00F4ng \u0111\u1ECDc \u0111\u01B0\u1EE3c c\u1EA5u h\u00ECnh" };
    char error_body[144], clock[8];
    nn_home_hm(clock, sizeof(clock), home->last_try, offset_minutes);
    snprintf(error_body, sizeof(error_body), home->vi ?
             u8"L\u1EA7n th\u1EED g\u1EA7n nh\u1EA5t %s. M\u00E0n h\u00ECnh v\u1EABn \u0111ang th\u1EED l\u1EA1i." :
             "Last try %s. The panel keeps trying.", clock);
    home->message = box(home->root);
    lv_obj_set_style_max_width(home->message, t->empty_state_max_width, LV_PART_MAIN);
    lv_obj_set_style_pad_all(home->message, t->empty_state_padding, LV_PART_MAIN);
    lv_obj_set_style_pad_row(home->message, t->empty_state_gap, LV_PART_MAIN);
    lv_obj_set_flex_flow(home->message, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(home->message, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    message_label(home->message, error ? LV_SYMBOL_WARNING : LV_SYMBOL_DIRECTORY, NN_FONT_ICON,
                  t->empty_state_icon_size, t->empty_state_icon_size, t->font_weight_regular,
                  error ? t->empty_state_error_fg : t->empty_state_icon_fg);
    home->title = message_label(home->message, nn_module_text(error ? error_title : empty_title, home->vi), NN_FONT_TEXT,
        t->empty_state_title_size, t->empty_state_title_line, t->font_weight_semibold, t->empty_state_title_fg);
    home->body = message_label(home->message, error ? error_body : nn_module_text(empty_body, home->vi), NN_FONT_TEXT,
        t->empty_state_body_size, t->empty_state_body_line, t->font_weight_regular, t->empty_state_body_fg);
    if(error) {
        home->retry = nn_button_create(home->message);
        nn_button_set_variant(home->retry, NN_BUTTON_VARIANT_SECONDARY);
        nn_button_set_text(home->retry, home->vi ? u8"Th\u1EED l\u1EA1i" : "Try again");
        lv_obj_add_event_cb(home->retry, home->retry_action, LV_EVENT_CLICKED, home->context);
    }
}

void nn_home_layout(nn_home_t *home, const nn_app_shell_t *shell, int16_t offset)
{
    lv_obj_clean(home->root);
    home->message = home->title = home->body = home->retry = home->first_placeholder = NULL;
    for(size_t i = 0; i < home->count; i++) home->areas[i].card = NULL;
    const bool centered = home->phase == NN_HOME_EMPTY || home->phase == NN_HOME_ERROR;
    lv_obj_set_flex_grow(home->root, centered ? 1 : 0);
    lv_obj_set_flex_align(home->root, centered ? LV_FLEX_ALIGN_CENTER : LV_FLEX_ALIGN_START,
                         centered ? LV_FLEX_ALIGN_CENTER : LV_FLEX_ALIGN_START,
                         centered ? LV_FLEX_ALIGN_CENTER : LV_FLEX_ALIGN_START);
    if(centered) {
        message(home, offset);
        return;
    }
    lv_obj_t *row = NULL;
    if(home->phase == NN_HOME_LOADING) {
        for(size_t i = 0; i < LOADING_CARDS; i++) {
            lv_obj_t *sample = placeholder(cell(home->root, &row, i));
            if(i == 0) home->first_placeholder = sample;
        }
        return;
    }
    size_t shown = 0;
    for(health_t health = CRITICAL; health <= NORMAL; health++) {
        for(size_t i = 0; i < home->count; i++) {
            if(area_status(&home->areas[i], shell).health == health)
                card(home, &home->areas[i], cell(home->root, &row, shown++));
        }
    }
    while(shown % HOME_COLUMNS) cell(home->root, &row, shown++);
    nn_home_update(home, shell, offset);
}

void nn_home_update(nn_home_t *home, const nn_app_shell_t *shell, int16_t offset)
{
    if(home->phase != NN_HOME_READY) return;
    for(size_t i = 0; i < home->count; i++) {
        if(home->areas[i].card) paint_card(home, &home->areas[i], shell, offset);
    }
}
