/* The small panels above the bottom bar: volume, more and the schedule of the channel. */
#include "nn_player_internal.h"

#include "nn_button.h"
#include "nn_content_font.h"
#include "nn_empty_state.h"
#include "nn_list.h"
#include "nn_parts.h"
#include "nn_segmented.h"
#include "nn_slider.h"

#include <inttypes.h>
#include <string.h>

LV_FONT_DECLARE(nn_font_media_28);
LV_FONT_DECLARE(nn_font_media_fill_20);
enum { SCHEDULE_ROWS = 6 }; /* In view at once. The others scroll. */

#define ICON_VOLUME u8"\ue050"
#define ICON_MUTED u8"\ue04f"
#define ICON_SLEEP u8"\uef44"
#define ICON_SCHEDULE u8"\uebcc"
#define ICON_BRIGHTNESS u8"\ue3ab"
#define ICON_RESTART u8"\ue042"
#define ICON_ON_AIR u8"\ue01d"

enum { VOLUME, BRIGHTNESS };
static const uint16_t sleep_choices[] = { 0, 15, 30, 60 };
enum { SLEEP_CHOICES = sizeof(sleep_choices) / sizeof(*sleep_choices), SECONDS_PER_MINUTE = 60 };

static lv_obj_t *label(lv_obj_t *parent, const char *text, int32_t size, uint16_t weight, uint32_t color)
{
    lv_obj_t *words = nn_player_words(parent, text, size, weight);
    lv_obj_set_style_text_color(words, nn_color(color), 0);
    return words;
}

static lv_obj_t *body(lv_obj_t *parent, const char *text)
{
    const nn_tokens_t *t = nn_ui_tokens();
    return label(parent, text, t->type_body_size, t->font_weight_regular, t->text_primary);
}

static lv_obj_t *caption(lv_obj_t *parent, const char *text)
{
    const nn_tokens_t *t = nn_ui_tokens();
    return label(parent, text, t->type_caption_size, t->font_weight_regular, t->text_secondary);
}

static lv_obj_t *icon(lv_obj_t *parent, const char *glyph)
{
    lv_obj_t *mark = lv_label_create(parent);
    lv_obj_set_style_text_font(mark, &nn_font_media_28, 0);
    lv_obj_set_style_text_color(mark, nn_color(nn_ui_tokens()->text_primary), 0);
    lv_label_set_text_static(mark, glyph);
    return mark;
}

static lv_obj_t *line(lv_obj_t *parent)
{
    lv_obj_t *row = nn_stack(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, nn_ui_tokens()->space_sm, 0);
    return row;
}

/* ---- A level: slider and percent. The slider shows what the host reports, or the finger while it drags. ---- */

static const nn_model_media_level_t *level_of(const nn_player_lvgl_t *ui, int which)
{
    return which == BRIGHTNESS ? &ui->device.brightness : &ui->device.volume;
}

static void drag(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    lv_obj_t *slider = lv_event_get_current_target(event);
    const int which = slider == ui->level[BRIGHTNESS] ? BRIGHTNESS : VOLUME;
    const int value = nn_slider_get_value(slider);
    lv_label_set_text_fmt(ui->readout[which], "%d%%", value);
    if (lv_event_get_code(event) == LV_EVENT_READY)
        nn_player_lvgl_request(ui, which == BRIGHTNESS ? NN_MEDIA_BRIGHTNESS : NN_MEDIA_VOLUME, NULL, value);
}

static void refresh_level(nn_player_lvgl_t *ui, int which)
{
    lv_obj_t *slider = ui->level[which];
    const nn_model_media_level_t *level = level_of(ui, which);
    if (!slider || lv_obj_has_state(slider, LV_STATE_PRESSED)) return;
    const bool usable = level->ready && !level->pending;
    const int value = (int)level->value;
    const int32_t min = (int32_t)level->min, max = (int32_t)level->max;
    if (max > min && (min != ui->range[which][0] || max != ui->range[which][1])) {
        ui->range[which][0] = min;
        ui->range[which][1] = max;
        nn_slider_set_range(slider, min, max);
    }
    nn_slider_set_step(slider, level->step ? (int32_t)level->step : 1);
    if (nn_slider_get_value(slider) != value) nn_slider_set_value(slider, value);
    if (lv_obj_has_state(slider, LV_STATE_DISABLED) == usable) lv_obj_set_state(slider, LV_STATE_DISABLED, !usable);
    char text[8] = "--";
    if (level->ready) lv_snprintf(text, sizeof(text), "%d%%", value);
    if (strcmp(lv_label_get_text(ui->readout[which]), text)) lv_label_set_text(ui->readout[which], text);
}

static void add_level(nn_player_lvgl_t *ui, lv_obj_t *row, int which)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *slider = ui->level[which] = nn_slider_create(row);
    lv_obj_set_flex_grow(slider, 1);
    ui->range[which][0] = ui->range[which][1] = 0;
    lv_obj_add_event_cb(slider, drag, LV_EVENT_VALUE_CHANGED, ui);
    lv_obj_add_event_cb(slider, drag, LV_EVENT_READY, ui);
    ui->readout[which] = caption(row, "");
    /* The widest value keeps its room, so the track does not move. */
    lv_obj_set_style_min_width(ui->readout[which], t->space_2xl, 0);
    lv_obj_set_style_text_align(ui->readout[which], LV_TEXT_ALIGN_RIGHT, 0);
    refresh_level(ui, which);
}

/* ---- Volume ---- */

static void toggle_mute(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    nn_player_lvgl_request(ui, NN_MEDIA_MUTE, NULL, !ui->device.muted);
}

static lv_obj_t *icon_button(nn_player_lvgl_t *ui, lv_obj_t *parent, const char *glyph, lv_event_cb_t click)
{
    lv_obj_t *button = nn_button_create(parent);
    nn_button_set_variant(button, NN_BUTTON_VARIANT_GHOST);
    nn_button_set_size(button, NN_BUTTON_SIZE_SM);
    nn_button_set_icon(button, glyph);
    lv_obj_set_style_text_font(lv_obj_get_child(button, 0), &nn_font_media_28, 0);
    lv_obj_add_event_cb(button, click, LV_EVENT_CLICKED, ui);
    return button;
}

static void paint_volume(nn_player_lvgl_t *ui)
{
    lv_obj_t *row = line(ui->popover);
    ui->mute = icon_button(ui, row, ui->device.muted ? ICON_MUTED : ICON_VOLUME, toggle_mute);
    add_level(ui, row, VOLUME);
}

/* ---- More ---- */

static size_t sleep_index(const nn_player_lvgl_t *ui)
{
    for (size_t i = 0; i < SLEEP_CHOICES; i++) if (sleep_choices[i] == ui->tv.sleep_minutes) return i;
    return SLEEP_CHOICES; /* Set elsewhere. No choice is marked and the words say when it ends. */
}

static void choose_sleep(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    const int32_t index = lv_obj_get_index(lv_event_get_current_target(event));
    nn_player_lvgl_request(ui, NN_MEDIA_SLEEP, NULL, sleep_choices[index]);
}

static void restart(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    nn_player_lvgl_show(ui, NN_PLAYER_OVERLAY_NONE);
    nn_player_lvgl_seek(ui, 0);
}

static void open_schedule(lv_event_t *event)
{
    nn_player_lvgl_show(lv_event_get_user_data(event), NN_PLAYER_OVERLAY_SCHEDULE);
}

static void refresh_sleep(nn_player_lvgl_t *ui)
{
    if (!ui->sleep) return;
    const intptr_t index = (intptr_t)sleep_index(ui);
    if ((intptr_t)lv_obj_get_user_data(ui->sleep) != index + 1) {
        lv_obj_set_user_data(ui->sleep, (void *)(index + 1));
        nn_segmented_select(ui->sleep, (int32_t)index, false);
    }
    char text[48];
    lv_strlcpy(text, nn_player_copy(ui, "minutes", u8"ph\u00fat"), sizeof(text)); /* The unit of the choices. */
    if (ui->tv.has_sleep_end_s && ui->device.has_now_s && ui->tv.sleep_end_s > ui->device.now_s) {
        const uint64_t left = (ui->tv.sleep_end_s - ui->device.now_s + SECONDS_PER_MINUTE - 1) / SECONDS_PER_MINUTE;
        lv_snprintf(text, sizeof(text), nn_player_copy(ui, "%d min left", u8"c\u00f2n %d ph\u00fat"), (int)left);
    }
    if (strcmp(lv_label_get_text(ui->sleep_left), text)) lv_label_set_text(ui->sleep_left, text);
}

static lv_obj_t *add_row(nn_player_lvgl_t *ui, const char *glyph, const char *title, lv_event_cb_t click)
{
    lv_obj_t *list = nn_list_create(ui->popover);
    lv_obj_t *item = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE);
    /* The popover is the card already. */
    lv_obj_set_style_border_width(list, 0, 0);
    lv_obj_set_style_pad_hor(item, 0, 0);
    nn_list_item_set_icon(item, glyph);
    lv_obj_set_style_text_font(lv_obj_get_child(item, 0), &nn_font_media_28, 0);
    nn_list_item_set_title(item, title);
    /* The names may be Vietnamese. The title is the first label of the box after the icon. */
    lv_obj_t *label = lv_obj_get_child(lv_obj_get_child(item, 1), 0);
    const lv_font_t *font = nn_content_font(nn_ui_tokens()->list_item_title_size, nn_ui_tokens()->font_weight_regular);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_pad_ver(label, 0, 0);
    lv_obj_set_height(label, lv_font_get_line_height(font)); /* The accents need a higher line than the list has. */
    lv_obj_add_event_cb(item, click, LV_EVENT_CLICKED, ui);
    return item;
}

static void paint_more(nn_player_lvgl_t *ui)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *row = line(ui->popover);
    icon(row, ICON_SLEEP);
    lv_obj_set_flex_grow(body(row, nn_player_copy(ui, "Sleep timer", u8"H\u1eb9n gi\u1edd t\u1eaft")), 1);
    ui->sleep_left = caption(row, "");
    ui->sleep = nn_segmented_create(ui->popover, NN_SEGMENTED_WIDTH_FILL);
    for (size_t i = 0; i < SLEEP_CHOICES; i++) {
        char minutes[8];
        lv_snprintf(minutes, sizeof(minutes), "%d", sleep_choices[i]);
        lv_obj_t *choice = nn_segmented_add(ui->sleep, i ? minutes : nn_player_copy(ui, "Off", u8"T\u1eaft"), NULL);
        lv_obj_set_style_text_font(choice, nn_content_font(t->segmented_font_size, t->segmented_font_weight), 0);
        lv_obj_add_event_cb(choice, choose_sleep, LV_EVENT_CLICKED, ui);
    }
    refresh_sleep(ui);

    if (ui->model.report.kind == NN_MODEL_MEDIA_KIND_TV) {
        add_row(ui, ICON_SCHEDULE, nn_player_copy(ui, "Schedule", u8"L\u1ecbch ph\u00e1t s\u00f3ng"), open_schedule);
    } else if (ui->model.report.has_duration_ms) {
        nn_list_item_set_chevron(add_row(ui, ICON_RESTART, nn_player_copy(ui, "Play from the start", u8"Ph\u00e1t l\u1ea1i t\u1eeb \u0111\u1ea7u"), restart), false);
    }

    if (!ui->config.video_brightness) return;
    row = line(ui->popover);
    lv_obj_set_style_min_height(row, t->control_height_sm, 0);
    icon(row, ICON_BRIGHTNESS);
    add_level(ui, row, BRIGHTNESS);
}

/* ---- Schedule ---- */

static void ask_again(lv_event_t *event)
{
    nn_player_lvgl_t *ui = lv_event_get_user_data(event);
    nn_player_lvgl_set_schedule(ui, ui->model.report.id, NN_PLAYER_SCHEDULE_LOADING, NULL);
    nn_player_lvgl_request(ui, NN_MEDIA_SCHEDULE, ui->model.report.id, 0);
}

static void close_schedule(lv_event_t *event)
{
    nn_player_lvgl_show(lv_event_get_user_data(event), NN_PLAYER_OVERLAY_MORE);
}

static void add_programme(nn_player_lvgl_t *ui, lv_obj_t *list, const nn_model_tv_programme_t *item)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const uint64_t now = ui->device.now_s;
    const bool on_air = ui->device.has_now_s && item->start_s <= now && (!item->has_end_s || now < item->end_s);
    lv_obj_t *row = line(list);
    int hour, minute;
    nn_tv_clock(item->start_s, &ui->device, &hour, &minute);
    lv_obj_t *time = body(row, "");
    lv_label_set_text_fmt(time, "%02d:%02d", hour, minute);
    lv_obj_set_width(time, t->space_3xl);
    lv_obj_t *title = nn_player_line(row, item->title, t->type_body_size, t->font_weight_regular);
    lv_obj_set_flex_grow(title, 1);
    lv_obj_set_style_text_color(title, nn_color(on_air ? t->accent_text : t->text_primary), 0);
    if (!on_air) return;
    lv_obj_set_style_text_color(time, nn_color(t->accent_text), 0);
    lv_obj_t *mark = lv_label_create(row);
    lv_obj_set_style_text_font(mark, &nn_font_media_fill_20, 0);
    lv_obj_set_style_text_color(mark, nn_color(t->accent_text), 0);
    lv_label_set_text_static(mark, ICON_ON_AIR);
}

/* The name of the channel may arrive after the schedule opened. */
static void refresh_schedule_title(nn_player_lvgl_t *ui)
{
    if (!ui->schedule_title) return;
    const nn_model_channel_t *channel = nn_player_tv_channel(ui);
    const char *name = channel ? channel->name : ui->model.report.id;
    if (nn_text_changed(ui->schedule_title, nn_text_key(NN_TEXT_KEY, name)))
        lv_label_set_text_fmt(ui->schedule_title, nn_player_copy(ui, "%s schedule", u8"L\u1ecbch %s"), name);
}

static void paint_schedule(nn_player_lvgl_t *ui)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *head = line(ui->popover);
    icon_button(ui, head, NN_PLAYER_ICON_BACK, close_schedule);
    lv_obj_t *title = nn_player_line(head, "", t->type_body_size, t->font_weight_semibold);
    lv_obj_set_flex_grow(title, 1);
    lv_obj_set_style_text_color(title, nn_color(t->text_primary), 0);
    ui->schedule_title = title;
    refresh_schedule_title(ui);
    if (ui->schedule_state == NN_PLAYER_SCHEDULE_READY && ui->schedule.items_count) {
        lv_obj_t *list = nn_stack(ui->popover, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(list, t->space_xs, 0);
        const int32_t room = (t->type_body_line_height + t->space_xs) * SCHEDULE_ROWS;
        lv_obj_set_style_max_height(list, room, 0);
        lv_obj_set_scrollable(list, true);
        lv_obj_remove_flag(list, LV_OBJ_FLAG_SCROLL_ELASTIC);
        lv_obj_set_scroll_dir(list, LV_DIR_VER);
        lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
        for (size_t i = 0; i < ui->schedule.items_count; i++) add_programme(ui, list, ui->schedule.items + i);
        return;
    }
    const bool error = ui->schedule_state == NN_PLAYER_SCHEDULE_ERROR;
    const bool loading = ui->schedule_state == NN_PLAYER_SCHEDULE_LOADING;
    lv_obj_t *state = nn_empty_state_create(ui->popover, error ? NN_EMPTY_STATE_ERROR : loading ? NN_EMPTY_STATE_LOADING :
        NN_EMPTY_STATE_EMPTY, NULL, error ? nn_player_copy(ui, "Could not load", u8"Kh\u00f4ng t\u1ea3i \u0111\u01b0\u1ee3c") :
        loading ? nn_player_copy(ui, "Loading", u8"\u0110ang t\u1ea3i") :
        nn_player_copy(ui, "No schedule for this channel", u8"K\u00eanh n\u00e0y ch\u01b0a c\u00f3 l\u1ecbch"), NULL,
        error ? nn_player_copy(ui, "Retry", u8"Th\u1eed l\u1ea1i") : NULL, ask_again, ui);
    lv_obj_set_style_pad_ver(state, t->space_xs, 0); /* Between the bars. */
}

/* ---- Frame ---- */

void nn_player_popover_paint(nn_player_lvgl_t *ui)
{
    const nn_tokens_t *t = nn_ui_tokens();
    ui->popover = nn_stack(ui->controls, LV_FLEX_FLOW_COLUMN);
    ui->painted_popover = ui->model.overlay;
    lv_obj_t *box = ui->popover;
    lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE); /* A tap beside a control must not reach the picture. */
    lv_obj_set_width(box, t->layout_drawer_width);
    lv_obj_set_style_bg_color(box, nn_color(t->bg_surface_1), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(box, nn_color(t->border_default), 0);
    lv_obj_set_style_border_width(box, t->stroke_border, 0);
    lv_obj_set_style_radius(box, t->radius_md, 0);
    lv_obj_set_style_pad_hor(box, t->space_md, 0);
    lv_obj_set_style_pad_ver(box, t->space_xs, 0);
    lv_obj_set_style_pad_row(box, t->space_xs, 0);
    int32_t lift = t->space_xs;
    if (ui->bottom) {
        lv_obj_update_layout(ui->bottom);
        lift += lv_obj_get_height(ui->bottom);
    }
    lv_obj_align(box, LV_ALIGN_BOTTOM_RIGHT, -t->space_md, -lift);
    if (ui->model.overlay == NN_PLAYER_OVERLAY_VOLUME) paint_volume(ui);
    else if (ui->model.overlay == NN_PLAYER_OVERLAY_MORE) paint_more(ui);
    else paint_schedule(ui);
}

void nn_player_schedule_paint(nn_player_lvgl_t *ui)
{
    if (ui->popover) lv_obj_delete(ui->popover);
    nn_player_popover_forget(ui);
    nn_player_popover_paint(ui);
}

void nn_player_popover_forget(nn_player_lvgl_t *ui)
{
    ui->schedule_late = false;
    ui->popover = ui->mute = ui->sleep = ui->sleep_left = ui->schedule_title = NULL;
    ui->level[0] = ui->level[1] = ui->readout[0] = ui->readout[1] = NULL;
}

void nn_player_popover_refresh(nn_player_lvgl_t *ui)
{
    refresh_schedule_title(ui);
    refresh_level(ui, VOLUME);
    refresh_level(ui, BRIGHTNESS);
    refresh_sleep(ui);
    if (ui->mute) {
        const char *glyph = ui->device.muted ? ICON_MUTED : ICON_VOLUME;
        if (strcmp(lv_label_get_text(lv_obj_get_child(ui->mute, 0)), glyph)) nn_button_set_icon(ui->mute, glyph);
    }
}
