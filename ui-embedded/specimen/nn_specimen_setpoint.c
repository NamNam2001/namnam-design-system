/**
 * Setpoint specimen for LVGL: the embedded twin of the Setpoint part of design/specimen/slider.html.
 *   Top row:     default, pending, error
 *   Second row:  offline (disabled), then the statechart: pick the outcome of a simulated command, tap - or +;
 *                600 ms after the last tap the command goes out; the room's reading then drifts to the setpoint
 * Values come from tokens only (AGENTS.md rule 1). Copy is English and ASCII until the product font exists
 * (PLAYBOOK §18 Q5); numbers go through nn_format_number().
 */
#include "nn_specimen_kit.h"
#include "nn_button.h"
#include "nn_setpoint.h"

#define OUTCOME_COUNT 3
#define TEXT_MAX 64
#define NUMBER_MAX 16

/* Same values as the web specimen, in tenths of a degree. */
#define SP_DECIMALS 1
#define SP_UNIT "°C"
#define SP_START 240
#define SP_MIN 160
#define SP_MAX 300
#define SP_STEP 5
#define SP_REPORTED 260
#define SP_NORMAL_LOW 220
#define SP_NORMAL_HIGH 260
#define DRIFT_PERIOD_MS 1200 /* the simulated room moves half a degree this often, as on the web */

static const char * const outcome_names[OUTCOME_COUNT] = { "Success", "Error", "Timeout" };

/** "Now 26.0°C, normal 22.0-26.0°C": the web's context() with ASCII separators. */
static void context_text(char * buf, size_t size, int32_t reported)
{
    char now[NUMBER_MAX];
    char low[NUMBER_MAX];
    char high[NUMBER_MAX];
    nn_format_number(now, sizeof(now), reported, SP_DECIMALS);
    nn_format_number(low, sizeof(low), SP_NORMAL_LOW, SP_DECIMALS);
    nn_format_number(high, sizeof(high), SP_NORMAL_HIGH, SP_DECIMALS);
    lv_snprintf(buf, size, "Now %s%s, normal %s-%s%s", now, SP_UNIT, low, high, SP_UNIT);
}

static lv_obj_t * setpoint_create(lv_obj_t * parent)
{
    char context[TEXT_MAX];
    context_text(context, sizeof(context), SP_REPORTED);
    lv_obj_t * sp = nn_setpoint_create(parent);
    nn_setpoint_set_label(sp, "Setpoint");
    nn_setpoint_set_format(sp, SP_DECIMALS, SP_UNIT);
    nn_setpoint_set_range(sp, SP_MIN, SP_MAX);
    nn_setpoint_set_step(sp, SP_STEP);
    nn_setpoint_set_value(sp, SP_START);
    nn_setpoint_set_context(sp, context);
    return sp;
}

/** A grid cell: a caption over its content. */
static lv_obj_t * cell(lv_obj_t * grid, const char * caption, int32_t column, int32_t row)
{
    lv_obj_t * box = nn_specimen_section(grid);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_grid_cell(box, LV_GRID_ALIGN_STRETCH, column, 1, LV_GRID_ALIGN_START, row, 1);
    lv_obj_t * text = nn_specimen_text(box, NN_SPECIMEN_TEXT_CAPTION, caption);
    lv_obj_set_width(text, lv_pct(100));
    lv_label_set_long_mode(text, LV_LABEL_LONG_MODE_WRAP);
    return box;
}

/* ---------------------------------------------------------------- statechart demo */

typedef struct {
    lv_obj_t * setpoint;
    lv_obj_t * choices[OUTCOME_COUNT];
    lv_timer_t * drift;
    nn_specimen_outcome_t outcome;
    int32_t applied;  /* the last value the device accepted */
    int32_t reported; /* the room's reading */
} demo_t;

static void show_outcome(const demo_t * demo)
{
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        nn_button_set_variant(demo->choices[i], (int)demo->outcome == i ? NN_BUTTON_VARIANT_PRIMARY
                                                                         : NN_BUTTON_VARIANT_SECONDARY);
    }
}

static void choice_cb(lv_event_t * e)
{
    demo_t * demo = lv_event_get_user_data(e);
    lv_obj_t * pressed = lv_event_get_current_target_obj(e);
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        if(demo->choices[i] == pressed) demo->outcome = (nn_specimen_outcome_t)i;
    }
    show_outcome(demo);
}

static void show_reported(demo_t * demo)
{
    char context[TEXT_MAX];
    context_text(context, sizeof(context), demo->reported);
    nn_setpoint_set_context(demo->setpoint, context);
}

/** The room follows the accepted setpoint in half-degree steps: reported changes, desired does not. */
static void drift_cb(lv_timer_t * timer)
{
    demo_t * demo = lv_timer_get_user_data(timer);
    int32_t gap = demo->applied - demo->reported;
    if(gap == 0) {
        lv_timer_pause(timer);
        return;
    }
    demo->reported += gap > 0 ? LV_MIN(gap, SP_STEP) : LV_MAX(gap, -SP_STEP);
    show_reported(demo);
}

static void command_done(nn_specimen_outcome_t outcome, void * user_data)
{
    demo_t * demo = user_data;
    nn_setpoint_set_pending(demo->setpoint, NULL);
    if(outcome == NN_SPECIMEN_OUTCOME_ACK) {
        demo->applied = nn_setpoint_get_value(demo->setpoint);
        show_reported(demo);
        lv_timer_resume(demo->drift);
        return;
    }
    nn_setpoint_set_value(demo->setpoint, demo->applied);
    nn_setpoint_set_error(demo->setpoint, outcome == NN_SPECIMEN_OUTCOME_TIMEOUT
                                              ? "Device not responding, kept previous value"
                                              : "Command rejected, kept previous value");
}

static void commit_cb(lv_event_t * e)
{
    demo_t * demo = lv_event_get_user_data(e);
    nn_setpoint_set_pending(demo->setpoint, "Sending to device...");
    nn_specimen_command(demo->setpoint, demo->outcome, command_done, demo);
}

static void demo_deleted_cb(lv_event_t * e)
{
    demo_t * demo = lv_event_get_user_data(e);
    lv_timer_delete(demo->drift);
    lv_free(demo);
}

static void build_demo(lv_obj_t * grid)
{
    demo_t * demo = lv_malloc_zeroed(sizeof(*demo));
    LV_ASSERT_MALLOC(demo);
    if(demo == NULL) return;
    demo->outcome = NN_SPECIMEN_OUTCOME_ACK;
    demo->applied = SP_START;
    demo->reported = SP_REPORTED;

    lv_obj_t * live = cell(grid, "Live: tap - or +", 1, 1);
    demo->setpoint = setpoint_create(live);
    lv_obj_add_event_cb(demo->setpoint, commit_cb, LV_EVENT_READY, demo);
    demo->drift = lv_timer_create(drift_cb, DRIFT_PERIOD_MS, demo);
    lv_timer_pause(demo->drift);
    lv_obj_add_event_cb(live, demo_deleted_cb, LV_EVENT_DELETE, demo);

    lv_obj_t * choices = cell(grid, "Simulated outcome:", 2, 1);
    for(int i = 0; i < OUTCOME_COUNT; i++) {
        demo->choices[i] = nn_button_create(choices);
        nn_button_set_size(demo->choices[i], NN_BUTTON_SIZE_SM);
        nn_button_set_text(demo->choices[i], outcome_names[i]);
        lv_obj_add_event_cb(demo->choices[i], choice_cb, LV_EVENT_CLICKED, demo);
    }
    show_outcome(demo);
}

void nn_specimen_setpoint(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    /* LVGL keeps pointers to the track descriptors: they must be static. */
    static const int32_t columns[] = { LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST };
    static const int32_t rows[] = { LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_TEMPLATE_LAST };

    nn_specimen_page(screen, config, "Setpoint");

    lv_obj_t * grid = nn_specimen_section(screen);
    lv_obj_set_width(grid, lv_pct(100));
    lv_obj_set_grid_dsc_array(grid, columns, rows);

    setpoint_create(cell(grid, "default", 0, 0));
    nn_setpoint_set_pending(setpoint_create(cell(grid, "pending", 1, 0)), "Sending to device...");
    nn_setpoint_set_error(setpoint_create(cell(grid, "error", 2, 0)), "Device not responding, kept previous value");
    lv_obj_t * offline = setpoint_create(cell(grid, "offline", 0, 1));
    nn_setpoint_set_context(offline, "Offline, cannot adjust");
    lv_obj_add_state(offline, LV_STATE_DISABLED);
    build_demo(grid);

    lv_obj_t * chart = nn_specimen_text(grid, NN_SPECIMEN_TEXT_CAPTION,
                                        "tap -> 0.6 s -> pending -> ack: applied, the reading follows  |  "
                                        "error or timeout: previous value + reason  |  offline: locked");
    lv_obj_set_grid_cell(chart, LV_GRID_ALIGN_STRETCH, 0, 3, LV_GRID_ALIGN_START, 2, 1);
    lv_label_set_long_mode(chart, LV_LABEL_LONG_MODE_WRAP);
}
