/**
 * DeviceCard specimens for LVGL: the embedded twins of design/specimen/device-card.html, on two screens (the web
 * page scrolls; the 7" panel shows one screen at a time).
 *   "device-card"       every status: ok on and off, warning, info and critical without a control, offline, pending
 *                       and a failed command; the second row in compact density
 *   "device-card-live"  the interactive card: default, pressed, focused and compact; then desired vs reported: pick
 *                       the outcome of a simulated command and tap a toggle, or take the air conditioner offline
 * Values come from tokens only (AGENTS.md rule 1). Copy is English and ASCII until the product font exists
 * (PLAYBOOK §18 Q5): the built-in placeholder font has no Vietnamese and no typographic symbols.
 */
#include "nn_specimen_kit.h"
#include "nn_button.h"
#include "nn_device_card.h"

#define COLUMNS 4
#define VALUE_MAX 16

typedef struct {
    const char * caption;
    nn_device_card_behavior_t behavior;
    nn_device_card_density_t density;
    const char * icon; /* LV_SYMBOL_* stand in until the icon font exists */
    const char * title;
    const char * value; /* NULL: no reading */
    const char * unit;
    bool active;
    nn_device_card_status_t status;
    const char * status_text;
    const char * pending; /* pending message, or NULL */
    const char * error;   /* why the last command failed, or NULL */
    bool formatted;       /* the value is `tenths`, written with the locale's decimal mark (nn_format_number) */
    int32_t tenths;
} sample_t;

/* The web gallery, in two rows of four. Fields left out are zero: a toggle card, default density, status ok. */
static const sample_t gallery[2][COLUMNS] = {
    {
        { .caption = "ok, on", .icon = LV_SYMBOL_TINT, .title = "Air conditioner", .value = "24", .unit = "°C",
          .active = true, .status_text = "Cooling, room 26°C" },
        { .caption = "ok, off", .icon = LV_SYMBOL_EYE_OPEN, .title = "Ceiling light", .value = "Off",
          .status_text = "Off" },
        { .caption = "warning", .icon = LV_SYMBOL_REFRESH, .title = "Exhaust fan", .value = "Level 3", .active = true,
          .status = NN_DEVICE_CARD_STATUS_WARNING, .status_text = "Filter needs cleaning" },
        { .caption = "info, no control", .behavior = NN_DEVICE_CARD_BEHAVIOR_READ_ONLY, .icon = LV_SYMBOL_DOWNLOAD,
          .title = "Controller", .value = "1.4.2", .active = true, .status = NN_DEVICE_CARD_STATUS_INFO,
          .status_text = "Update available" },
    },
    {
        { .caption = "compact, critical, no control", .behavior = NN_DEVICE_CARD_BEHAVIOR_READ_ONLY,
          .density = NN_DEVICE_CARD_DENSITY_COMPACT, .icon = LV_SYMBOL_HOME, .title = "Temperature sensor",
          .unit = "°C", .status = NN_DEVICE_CARD_STATUS_CRITICAL, .status_text = "Fault, check wiring" },
        { .caption = "compact, offline", .density = NN_DEVICE_CARD_DENSITY_COMPACT, .icon = LV_SYMBOL_POWER,
          .title = "Smart plug", .formatted = true, .tenths = 8, .unit = "kW", .active = true,
          .status = NN_DEVICE_CARD_STATUS_OFFLINE, .status_text = "Offline, 5 min ago" },
        { .caption = "compact, pending", .density = NN_DEVICE_CARD_DENSITY_COMPACT, .icon = LV_SYMBOL_TINT,
          .title = "Air conditioner, room B", .value = "22", .unit = "°C", .active = true, .status_text = "Running",
          .pending = "Turning on..." },
        { .caption = "compact, failed command", .density = NN_DEVICE_CARD_DENSITY_COMPACT, .icon = LV_SYMBOL_LIST,
          .title = "Blinds", .value = "Open", .status_text = "Stopped", .error = "Command rejected" },
    },
};

static lv_obj_t * card_from(lv_obj_t * parent, const sample_t * s)
{
    char number[VALUE_MAX];
    const char * value = s->value;
    if(s->formatted) {
        nn_format_number(number, sizeof(number), s->tenths, 1);
        value = number;
    }
    lv_obj_t * card = nn_device_card_create(parent, s->behavior);
    nn_device_card_set_density(card, s->density);
    nn_device_card_set_icon(card, s->icon);
    nn_device_card_set_title(card, s->title);
    nn_device_card_set_value(card, value, s->unit);
    nn_device_card_set_status(card, s->status, s->status_text);
    nn_device_card_set_active(card, s->active);
    if(s->pending != NULL) nn_device_card_set_pending(card, s->pending);
    if(s->error != NULL) nn_device_card_set_error(card, s->error);
    return card;
}

/** A row of equal columns, `columns` apart. */
static lv_obj_t * row_create(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * row = nn_specimen_box(parent);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(row, t->space_md, LV_PART_MAIN);
    return row;
}

/** One column: a card with its caption under it. `ring_room` leaves the focus ring's reach around a focusable card. */
static lv_obj_t * cell_create(lv_obj_t * row, bool ring_room)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * cell = ring_room ? nn_specimen_section(row) : nn_specimen_box(row);
    lv_obj_set_width(cell, 1); /* the columns share the row equally (flex grow) */
    lv_obj_set_flex_grow(cell, 1);
    lv_obj_set_flex_flow(cell, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(cell, t->space_2xs, LV_PART_MAIN);
    return cell;
}

static void caption_create(lv_obj_t * cell, const char * text)
{
    lv_obj_t * caption = nn_specimen_text(cell, NN_SPECIMEN_TEXT_CAPTION, text);
    lv_obj_set_width(caption, lv_pct(100));
    lv_label_set_long_mode(caption, LV_LABEL_LONG_MODE_DOTS);
}

static lv_obj_t * body_create(lv_obj_t * screen)
{
    lv_obj_t * body = nn_specimen_section(screen);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    return body;
}

void nn_specimen_device_card(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "DeviceCard");
    lv_obj_t * body = body_create(screen);

    for(int r = 0; r < 2; r++) {
        lv_obj_t * row = row_create(body);
        for(int c = 0; c < COLUMNS; c++) {
            const sample_t * s = &gallery[r][c];
            lv_obj_t * cell = cell_create(row, false); /* toggle and read-only cards take no focus themselves */
            card_from(cell, s);
            caption_create(cell, s->caption);
        }
    }
}

/* ---------------------------------------------------------------- interactive and live */

#define LIVE_COUNT 3
#define OUTCOME_COUNT 3

typedef struct live live_t;

typedef struct {
    live_t * live;
    lv_obj_t * card;
    const char * on_text;
    const char * off_text;
} live_card_t;

struct live {
    nn_specimen_outcome_t outcome;
    bool offline;
    lv_obj_t * choices[OUTCOME_COUNT];
    lv_obj_t * offline_button;
    live_card_t cards[LIVE_COUNT];
};

static const char * const outcome_names[OUTCOME_COUNT] = { "Success", "Error", "Timeout" };

/* Same devices as the web specimen's live section. */
static const sample_t live_samples[LIVE_COUNT] = {
    { .icon = LV_SYMBOL_TINT, .title = "Air conditioner", .value = "24", .unit = "°C", .active = true,
      .status_text = "Running" },
    { .icon = LV_SYMBOL_EYE_OPEN, .title = "Ceiling light", .value = "70", .unit = "%", .status_text = "Off" },
    { .icon = LV_SYMBOL_REFRESH, .title = "Exhaust fan", .value = "Level 2", .active = true, .status_text = "Running" },
};

static void show_outcome(const live_t * live)
{
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        nn_button_set_variant(live->choices[i], (int)live->outcome == i ? NN_BUTTON_VARIANT_PRIMARY
                                                                         : NN_BUTTON_VARIANT_SECONDARY);
    }
    nn_button_set_text(live->offline_button, live->offline ? "Go online" : "Go offline");
}

static void choice_cb(lv_event_t * e)
{
    live_t * live = lv_event_get_user_data(e);
    lv_obj_t * pressed = lv_event_get_current_target_obj(e);
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        if(live->choices[i] == pressed) live->outcome = (nn_specimen_outcome_t)i;
    }
    show_outcome(live);
}

/** The first card's device drops off the network or comes back (the module's connection state). */
static void offline_cb(lv_event_t * e)
{
    live_t * live = lv_event_get_user_data(e);
    live->offline = !live->offline;
    lv_obj_t * card = live->cards[0].card;
    if(live->offline) nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OFFLINE, "Offline, just now");
    else nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OK, "Running");
    show_outcome(live);
}

/** The device answered: ack keeps the desired state; error or timeout reverts it and says why. */
static void command_done(nn_specimen_outcome_t outcome, void * user_data)
{
    live_card_t * item = user_data;
    bool desired = nn_device_card_get_active(item->card);
    nn_device_card_set_pending(item->card, NULL);
    if(outcome == NN_SPECIMEN_OUTCOME_ACK) {
        nn_device_card_set_status(item->card, NN_DEVICE_CARD_STATUS_OK, desired ? item->on_text : item->off_text);
    }
    else {
        nn_device_card_set_active(item->card, !desired);
        nn_device_card_set_error(item->card, outcome == NN_SPECIMEN_OUTCOME_TIMEOUT ? "No response, state kept"
                                                                                     : "Rejected, state kept");
    }
}

static void card_changed_cb(lv_event_t * e)
{
    live_card_t * item = lv_event_get_user_data(e);
    bool desired = nn_device_card_get_active(item->card);
    nn_device_card_set_pending(item->card, desired ? "Turning on..." : "Turning off...");
    nn_specimen_command(item->card, item->live->outcome, command_done, item);
}

static void live_deleted_cb(lv_event_t * e)
{
    lv_free(lv_event_get_user_data(e));
}

static void build_interactive(lv_obj_t * body)
{
    static const nn_specimen_force_t forces[] = { NN_SPECIMEN_FORCE_PRESSED, NN_SPECIMEN_FORCE_FOCUSED };
    static const char * const captions[COLUMNS] = { "interactive", "interactive, pressed", "interactive, focused",
                                                    "interactive, compact" };
    lv_obj_t * row = row_create(body);
    for(int c = 0; c < COLUMNS; c++) {
        lv_obj_t * cell = cell_create(row, true); /* room for the focus ring */
        lv_obj_t * card = nn_device_card_create(cell, NN_DEVICE_CARD_BEHAVIOR_INTERACTIVE);
        if(c == COLUMNS - 1) nn_device_card_set_density(card, NN_DEVICE_CARD_DENSITY_COMPACT);
        nn_device_card_set_icon(card, LV_SYMBOL_HOME);
        nn_device_card_set_title(card, "Meeting room A");
        nn_device_card_set_value(card, "3", "devices running");
        nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OK, "Normal");
        nn_device_card_set_active(card, true);
        if(c == 1 || c == 2) nn_specimen_force(card, forces[c - 1]);
        caption_create(cell, captions[c]);
    }
}

static void build_live(lv_obj_t * body)
{
    live_t * live = lv_malloc_zeroed(sizeof(*live));
    LV_ASSERT_MALLOC(live);
    if(live == NULL) return;
    live->outcome = NN_SPECIMEN_OUTCOME_ACK;

    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * row = row_create(body);
    lv_obj_add_event_cb(row, live_deleted_cb, LV_EVENT_DELETE, live);
    for(int i = 0; i < LIVE_COUNT; i++) {
        lv_obj_t * cell = cell_create(row, false);
        live_card_t * item = &live->cards[i];
        item->live = live;
        item->card = card_from(cell, &live_samples[i]);
        item->on_text = "Running";
        item->off_text = "Off";
        lv_obj_add_event_cb(item->card, card_changed_cb, LV_EVENT_VALUE_CHANGED, item);
    }

    lv_obj_t * controls = cell_create(row, true);
    caption_create(controls, "Outcome of a tap:"); /* desired vs reported: then tap a toggle */
    lv_obj_t * buttons = nn_specimen_box(controls);
    lv_obj_set_width(buttons, lv_pct(100));
    lv_obj_set_flex_flow(buttons, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(buttons, t->space_xs, LV_PART_MAIN);
    lv_obj_set_style_pad_row(buttons, t->space_xs, LV_PART_MAIN);
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        live->choices[i] = nn_button_create(buttons);
        nn_button_set_size(live->choices[i], NN_BUTTON_SIZE_SM);
        nn_button_set_text(live->choices[i], outcome_names[i]);
        lv_obj_add_event_cb(live->choices[i], choice_cb, LV_EVENT_CLICKED, live);
    }
    live->offline_button = nn_button_create(buttons);
    nn_button_set_size(live->offline_button, NN_BUTTON_SIZE_SM);
    nn_button_set_variant(live->offline_button, NN_BUTTON_VARIANT_SECONDARY);
    lv_obj_add_event_cb(live->offline_button, offline_cb, LV_EVENT_CLICKED, live);
    show_outcome(live);
}

void nn_specimen_device_card_live(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_specimen_page(screen, config, "DeviceCard: interactive and live");
    lv_obj_t * body = body_create(screen);
    build_interactive(body);
    build_live(body);
}
