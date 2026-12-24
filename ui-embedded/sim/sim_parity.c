/**
 * Web <-> LVGL parity cases (see sim_parity.h). The case lists live here only: parity.mjs reads them from the JSON.
 */
#include "sim_parity.h"

#include <stdio.h>
#include <string.h>

#include "nn_button.h"
#include "nn_device_card.h"
#include "nn_list.h"
#include "nn_setpoint.h"
#include "nn_slider.h"
#include "nn_badge.h"
#include "nn_banner.h"
#include "nn_toast.h"
#include "nn_dialog.h"
#include "nn_status_dot.h"
#include "nn_status_bar.h"
#include "nn_nav_rail.h"
#include "nn_toggle.h"
#include "nn_channel_tile.h"
#include "nn_video_card.h"
#include "../widgets/nn_media_card.h"
#include "nn_ui.h"
#include "sim_png.h"

#define MARGIN 16
#define MAX_CASES 25 /* 5 columns x 5 rows of the smallest cell fit the 1024x600 panel */
#define LABEL "Turn on"
#define SLIDER_W 180
#define SETPOINT_W 400
#define SETPOINT_UNIT "°C"
#define LIST_W 460
#define CARD_W 240

typedef enum { STATE_DEFAULT, STATE_PRESSED, STATE_FOCUSED, STATE_DISABLED, STATE_BUSY, STATE_COUNT } state_t;

static const char * const state_names[STATE_COUNT] = { "default", "pressed", "focused", "disabled", "busy" };

typedef struct {
    state_t state;
    nn_button_variant_t variant; /* button */
    nn_button_size_t size;       /* button */
    bool icon_only;              /* button */
    bool checked;                /* toggle */
    lv_obj_t * obj;
    int32_t value;               /* slider; setpoint in tenths */
    bool normal;                 /* slider: normal range 40-80 */
    bool error;                  /* setpoint */
    const char * meta;           /* setpoint: the context, pending or error line; device card: the status line */
    nn_device_card_behavior_t behavior; /* device card */
    nn_device_card_status_t status;     /* device card */
    bool compact;                       /* device card */
    bool pending;                       /* device card */
    const char * title;                 /* device card */
    const char * reading;               /* device card: the value, NULL for no reading */
    const char * unit;                  /* device card */
    nn_badge_tone_t tone;               /* badge */
    nn_status_dot_status_t dot_status;  /* status dot */
    bool wrap;                          /* status dot */
} case_t;

typedef struct {
    const sim_parity_target_t * target;
    FILE * f;
    bool first; /* first entry of the current JSON object */
} writer_t;

/* ---------------------------------------------------------------- frame and colors */

/** The frame pixel as 0xRRGGBB, expanding RGB565 by bit replication. */
static uint32_t pixel_at(const sim_parity_target_t * target, int32_t x, int32_t y)
{
    if(x < 0 || y < 0 || x >= target->width || y >= target->height) return 0;
    uint32_t v = target->frame[(size_t)y * (size_t)target->width + (size_t)x];
    uint32_t r = (v >> 11) & 0x1F;
    uint32_t g = (v >> 5) & 0x3F;
    uint32_t b = v & 0x1F;
    return (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((b << 3) | (b >> 2));
}

/** `color` at `opa` over `base` (0xRRGGBB). */
static uint32_t mix_over(lv_color_t color, uint32_t base, uint32_t opa)
{
    uint32_t channels[3] = { color.red, color.green, color.blue };
    uint32_t out = 0;
    for(int i = 0; i < 3; i++) {
        uint32_t under = (base >> (16 - 8 * i)) & 0xFF;
        out = (out << 8) | ((channels[i] * opa + under * (255 - opa) + 127) / 255);
    }
    return out;
}

/* ---------------------------------------------------------------- JSON */

static void key(writer_t * w, const char * name)
{
    fprintf(w->f, "%s\"%s\": ", w->first ? "" : ", ", name);
    w->first = false;
}

typedef enum {
    MEASURE_X = 1 << 0,    /* x: null when it follows text before it (the platforms' fonts differ, PLAYBOOK §18 Q5) */
    MEASURE_W = 1 << 1,    /* width: null when it depends on text */
    MEASURE_RING = 1 << 2, /* focus ring: off where LVGL draws something else with the outline (the slider's halo) */
    MEASURE_Y = 1 << 3,
    MEASURE_SKIP_HEIGHT = 1 << 4, /* content height depends on platform font metrics */
    MEASURE_ALL = MEASURE_X | MEASURE_W | MEASURE_RING | MEASURE_Y,
} measure_t;

/**
 * A part: its box, radius, border (the left side, as the web reads it: a divider on top is not a border) and focus
 * ring; fields left out of `measure` are null and not compared.
 */
static void part_measure(writer_t * w, const char * name, lv_obj_t * obj, unsigned measure)
{
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    key(w, name);
    fprintf(w->f, "{ \"x\": ");
    if(measure & MEASURE_X) fprintf(w->f, "%d", (int)a.x1);
    else fprintf(w->f, "null");
    fprintf(w->f, ", \"y\": ");
    if(measure & MEASURE_Y) fprintf(w->f, "%d", (int)a.y1);
    else fprintf(w->f, "null");
    fprintf(w->f, ", \"w\": ");
    if(measure & MEASURE_W) fprintf(w->f, "%d", (int)lv_area_get_width(&a));
    else fprintf(w->f, "null");
    /* The spinner draws a circular indicator arc. CSS uses a rounded border. */
    const bool arc = lv_obj_check_type(obj, &lv_arc_class);
    int32_t border = lv_obj_get_style_border_width(obj, LV_PART_MAIN);
    if(lv_obj_get_style_border_opa(obj, LV_PART_MAIN) == LV_OPA_TRANSP) border = 0;
    if(!(lv_obj_get_style_border_side(obj, LV_PART_MAIN) & LV_BORDER_SIDE_LEFT)) border = 0;
    fprintf(w->f, ", \"h\": ");
    if(measure & MEASURE_SKIP_HEIGHT) fprintf(w->f, "null");
    else fprintf(w->f, "%d", (int)lv_area_get_height(&a));
    fprintf(w->f, ", \"radius\": %d, \"border\": %d, \"ring\": ",
            arc ? LV_RADIUS_CIRCLE : (int)lv_obj_get_style_radius(obj, LV_PART_MAIN),
            arc ? (int)lv_obj_get_style_arc_width(obj, LV_PART_INDICATOR) : (int)border);
    int32_t ring = lv_obj_get_style_outline_width(obj, LV_PART_MAIN);
    if((measure & MEASURE_RING) && ring > 0 && lv_obj_get_style_outline_opa(obj, LV_PART_MAIN) > LV_OPA_TRANSP) {
        fprintf(w->f, "[%d, %d] }", (int)ring, (int)lv_obj_get_style_outline_pad(obj, LV_PART_MAIN));
    }
    else {
        fprintf(w->f, "null }");
    }
}

static void part(writer_t * w, const char * name, lv_obj_t * obj, bool with_width)
{
    part_measure(w, name, obj, with_width ? MEASURE_ALL : (MEASURE_ALL & ~(unsigned)MEASURE_W));
}

/** A color sample at an absolute position, or null when the case has nothing there to compare. */
static uint32_t sample(writer_t * w, const char * name, bool present, int32_t x, int32_t y)
{
    key(w, name);
    if(!present) {
        fprintf(w->f, "null");
        return 0;
    }
    uint32_t rgb = pixel_at(w->target, x, y);
    fprintf(w->f, "{ \"x\": %d, \"y\": %d, \"color\": \"#%06X\" }", (int)x, (int)y, (unsigned)rgb);
    return rgb;
}

/**
 * Text color: the label's color at its opacity over the sample `over`, as the web computes it; layers that fade the
 * label (opa_layered on it or an ancestor, the web's opacity) count too.
 */
static void ink(writer_t * w, const char * part_name, const char * over, lv_obj_t * label, uint32_t under)
{
    uint32_t opa = (uint32_t)lv_obj_get_style_text_opa(label, LV_PART_MAIN) *
                   (uint32_t)lv_obj_get_style_opa(label, LV_PART_MAIN) / 255;
    for(lv_obj_t * o = label; o != NULL; o = lv_obj_get_parent(o)) {
        opa = opa * (uint32_t)lv_obj_get_style_opa_layered(o, LV_PART_MAIN) / 255;
    }
    key(w, part_name);
    fprintf(w->f, "{ \"over\": \"%s\", \"color\": \"#%06X\" }", over,
            (unsigned)mix_over(lv_obj_get_style_text_color(label, LV_PART_MAIN), under, opa));
}

/* ---------------------------------------------------------------- widgets */

static void force(lv_obj_t * obj, state_t state)
{
    lv_obj_set_clickable(obj, false);
    if(state == STATE_PRESSED) lv_obj_add_state(obj, LV_STATE_PRESSED);
    if(state == STATE_FOCUSED) lv_obj_add_state(obj, LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY);
    if(state == STATE_DISABLED) lv_obj_add_state(obj, LV_STATE_DISABLED);
}

/* Button: every variant x state at md, the other text sizes, and icon-only at every size. */
static const char * const variant_names[NN_BUTTON_VARIANT_COUNT] = { "primary", "secondary", "ghost", "danger" };
static const char * const size_names[NN_BUTTON_SIZE_COUNT] = { "sm", "md", "lg" };

static size_t button_cases(case_t * cases)
{
    size_t n = 0;
    for(int v = 0; v < NN_BUTTON_VARIANT_COUNT; v++) {
        for(int s = 0; s < STATE_COUNT; s++) {
            cases[n++] = (case_t){ (state_t)s, (nn_button_variant_t)v, NN_BUTTON_SIZE_MD, false, false, NULL };
        }
    }
    cases[n++] = (case_t){ STATE_DEFAULT, NN_BUTTON_VARIANT_PRIMARY, NN_BUTTON_SIZE_SM, false, false, NULL };
    cases[n++] = (case_t){ STATE_DEFAULT, NN_BUTTON_VARIANT_PRIMARY, NN_BUTTON_SIZE_LG, false, false, NULL };
    for(int s = 0; s < NN_BUTTON_SIZE_COUNT; s++) {
        cases[n++] = (case_t){ STATE_DEFAULT, NN_BUTTON_VARIANT_SECONDARY, (nn_button_size_t)s, true, false, NULL };
    }
    return n;
}

static lv_obj_t * button_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * b = nn_button_create(parent);
    nn_button_set_variant(b, c->variant);
    nn_button_set_size(b, c->size);
    nn_button_set_icon(b, c->icon_only ? LV_SYMBOL_SETTINGS : LV_SYMBOL_POWER);
    if(!c->icon_only) nn_button_set_text(b, LABEL);
    force(b, c->state);
    if(c->state == STATE_BUSY) nn_button_set_loading(b, true);
    return b;
}

static lv_obj_t * text_label(lv_obj_t * button)
{
    uint32_t count = lv_obj_get_child_count(button);
    for(uint32_t i = 0; i < count; i++) {
        lv_obj_t * child = lv_obj_get_child(button, (int32_t)i);
        if(lv_obj_check_type(child, &lv_label_class) && strcmp(lv_label_get_text(child), LABEL) == 0) return child;
    }
    return NULL;
}

static void button_write(writer_t * w, const case_t * c)
{
    lv_obj_t * b = c->obj;
    fprintf(w->f, "\"props\": { \"variant\": \"%s\", \"size\": \"%s\", \"shape\": \"%s\", \"state\": \"%s\" }, ",
            variant_names[c->variant], size_names[c->size], c->icon_only ? "icon" : "text",
            c->state == STATE_BUSY ? "loading" : state_names[c->state]);

    fprintf(w->f, "\"parts\": { ");
    w->first = true;
    part(w, "root", b, c->icon_only); /* text widths wait for a shared font (PLAYBOOK §18 Q5) */
    fprintf(w->f, " }, \"samples\": { ");

    lv_area_t a;
    lv_obj_get_coords(b, &a);
    int32_t mid = a.y1 + (a.y2 - a.y1) / 2;
    int32_t border = lv_obj_get_style_border_width(b, LV_PART_MAIN);
    bool edge = border > 0 && lv_obj_get_style_border_opa(b, LV_PART_MAIN) > LV_OPA_TRANSP;
    w->first = true;
    uint32_t fill = sample(w, "fill", true, a.x1 + border + 2, mid);
    sample(w, "edge", edge, a.x1, mid);
    sample(w, "ring", c->state == STATE_FOCUSED, a.x1 - lv_obj_get_style_outline_pad(b, LV_PART_MAIN) - 1, mid);
    fprintf(w->f, " }, \"inks\": { ");

    w->first = true;
    lv_obj_t * label = c->state == STATE_BUSY ? NULL : text_label(b);
    if(label != NULL) ink(w, "label", "fill", label, fill);
    fprintf(w->f, " }");
}

/* Toggle: off and on x every state. */
static size_t toggle_cases(case_t * cases)
{
    size_t n = 0;
    for(int on = 0; on < 2; on++) {
        for(int s = 0; s < STATE_COUNT; s++) {
            cases[n++] = (case_t){ (state_t)s, NN_BUTTON_VARIANT_PRIMARY, NN_BUTTON_SIZE_MD, false, on == 1, NULL };
        }
    }
    return n;
}

static lv_obj_t * toggle_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * t = nn_toggle_create(parent);
    nn_toggle_set_checked(t, c->checked);
    force(t, c->state);
    if(c->state == STATE_BUSY) nn_toggle_set_pending(t, true);
    return t;
}

static void toggle_write(writer_t * w, const case_t * c)
{
    lv_obj_t * track = lv_obj_get_child(c->obj, 0);
    lv_obj_t * thumb = lv_obj_get_child(track, 0);
    fprintf(w->f, "\"props\": { \"checked\": %s, \"state\": \"%s\" }, ", c->checked ? "true" : "false",
            c->state == STATE_BUSY ? "pending" : state_names[c->state]);

    fprintf(w->f, "\"parts\": { ");
    w->first = true;
    part(w, "root", c->obj, true);
    part(w, "track", track, true);
    part(w, "thumb", thumb, true);
    fprintf(w->f, " }, \"samples\": { ");

    lv_area_t t;
    lv_area_t k;
    lv_obj_get_coords(track, &t);
    lv_obj_get_coords(thumb, &k);
    int32_t mid = t.y1 + (t.y2 - t.y1) / 2;
    int32_t cap = lv_area_get_height(&t) / 2; /* the free end of the track, away from the thumb */
    int32_t free_x = c->checked ? t.x1 + cap : t.x2 - cap;
    int32_t straight_x = t.x1 + lv_area_get_width(&t) / 2; /* the top edge, where it is a straight line */
    w->first = true;
    sample(w, "track", true, free_x, mid);
    sample(w, "edge", true, straight_x, t.y1);
    sample(w, "thumb", true, k.x1 + lv_area_get_width(&k) / 2, k.y1 + lv_area_get_height(&k) / 2);
    sample(w, "ring", c->state == STATE_FOCUSED, straight_x, t.y1 - lv_obj_get_style_outline_pad(track, LV_PART_MAIN) - 1);
    fprintf(w->f, " }, \"inks\": { }");
}

/* Slider: every state with the normal band, then the ends and a value that rounds. */
static size_t slider_cases(case_t * cases)
{
    size_t n = 0;
    for(int s = 0; s <= STATE_DISABLED; s++) cases[n++] = (case_t){ .state = (state_t)s, .value = 62, .normal = true };
    cases[n++] = (case_t){ .state = STATE_DEFAULT, .value = 0 };
    cases[n++] = (case_t){ .state = STATE_DEFAULT, .value = 37 };
    cases[n++] = (case_t){ .state = STATE_DEFAULT, .value = 100 };
    return n;
}

static lv_obj_t * slider_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * s = nn_slider_create(parent);
    lv_obj_set_width(s, SLIDER_W);
    nn_slider_set_value(s, c->value);
    if(c->normal) nn_slider_set_normal_range(s, 40, 80);
    force(s, c->state);
    return s;
}

/** Whether x is clear of the thumb and whatever it draws around itself (halo, ring). */
static bool beside_thumb(const lv_area_t * thumb, int32_t reach, int32_t x)
{
    return x < thumb->x1 - reach || x > thumb->x2 + reach;
}

static void slider_write(writer_t * w, const case_t * c)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * track = lv_obj_get_child(c->obj, 0);
    lv_obj_t * fill = lv_obj_get_child(track, 0);
    lv_obj_t * band = lv_obj_get_child(c->obj, 1);
    lv_obj_t * thumb = lv_obj_get_child(c->obj, 2);
    fprintf(w->f, "\"props\": { \"value\": %d, \"normal\": %s, \"state\": \"%s\" }, ", (int)c->value,
            c->normal ? "true" : "false", state_names[c->state]);

    fprintf(w->f, "\"parts\": { ");
    w->first = true;
    part(w, "root", c->obj, true);
    part(w, "track", track, true);
    part(w, "fill", fill, true);
    if(c->normal) part(w, "range", band, true);
    part_measure(w, "thumb", thumb, c->state == STATE_PRESSED ? (MEASURE_ALL & ~(unsigned)MEASURE_RING) : MEASURE_ALL);
    fprintf(w->f, " }, \"samples\": { ");

    lv_area_t tr;
    lv_area_t k;
    lv_area_t b;
    lv_obj_get_coords(track, &tr);
    lv_obj_get_coords(thumb, &k);
    lv_obj_get_coords(band, &b);
    int32_t border = t->stroke_border;
    int32_t reach = t->slider_thumb_size / 2;
    int32_t mid = tr.y1 + (tr.y2 - tr.y1) / 2;
    int32_t center = k.x1 + lv_area_get_width(&k) / 2;
    int32_t free_x = tr.x2 - border - 2;
    int32_t fill_x = tr.x1 + border + 2;
    int32_t edge_x = tr.x1 + lv_area_get_width(&tr) / 4;
    int32_t band_x = b.x1 + 2;
    w->first = true;
    sample(w, "track", beside_thumb(&k, reach, free_x), free_x, mid);
    sample(w, "fill", lv_obj_get_width(fill) > 2 * border + 4 && beside_thumb(&k, reach, fill_x), fill_x, mid);
    sample(w, "edge", beside_thumb(&k, reach, edge_x), edge_x, tr.y1);
    sample(w, "range", c->normal && beside_thumb(&k, reach, band_x), band_x, b.y1);
    sample(w, "thumb", true, center, k.y1 + lv_area_get_height(&k) / 4); /* above the track: thumb over canvas */
    sample(w, "halo", true, center, k.y1 - reach / 2);                   /* canvas unless pressed */
    sample(w, "ring", c->state == STATE_FOCUSED, center, k.y1 - t->stroke_focus_offset - 1);
    fprintf(w->f, " }, \"inks\": { }");
}

/* Setpoint: default, pending, error, offline, and both ends of the range (one step button disabled). */
static size_t setpoint_cases(case_t * cases)
{
    size_t n = 0;
    cases[n++] = (case_t){ .state = STATE_DEFAULT, .value = 240, .meta = "Now 26.0" };
    cases[n++] = (case_t){ .state = STATE_BUSY, .value = 240, .meta = "Sending" };
    cases[n++] = (case_t){ .state = STATE_DEFAULT, .value = 240, .error = true, .meta = "No response" };
    cases[n++] = (case_t){ .state = STATE_DISABLED, .value = 240, .meta = "Offline" };
    cases[n++] = (case_t){ .state = STATE_DEFAULT, .value = 160, .meta = "Now 26.0" };
    cases[n++] = (case_t){ .state = STATE_DEFAULT, .value = 300, .meta = "Now 26.0" };
    return n;
}

static lv_obj_t * setpoint_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * sp = nn_setpoint_create(parent);
    lv_obj_set_width(sp, SETPOINT_W);
    nn_setpoint_set_label(sp, "Setpoint");
    nn_setpoint_set_format(sp, 1, SETPOINT_UNIT);
    nn_setpoint_set_range(sp, 160, 300);
    nn_setpoint_set_step(sp, 5);
    nn_setpoint_set_value(sp, c->value);
    nn_setpoint_set_context(sp, c->meta);
    if(c->state == STATE_BUSY) nn_setpoint_set_pending(sp, c->meta);
    if(c->error) nn_setpoint_set_error(sp, c->meta);
    if(c->state == STATE_DISABLED) lv_obj_add_state(sp, LV_STATE_DISABLED);
    return sp;
}

/** A sample inside a button's border, where its fill shows. */
static uint32_t button_fill(writer_t * w, const char * name, lv_obj_t * button)
{
    lv_area_t a;
    lv_obj_get_coords(button, &a);
    int32_t border = lv_obj_get_style_border_width(button, LV_PART_MAIN);
    return sample(w, name, true, a.x1 + border + 2, a.y1 + (a.y2 - a.y1) / 2);
}

static void setpoint_write(writer_t * w, const case_t * c)
{
    lv_obj_t * label = lv_obj_get_child(c->obj, 0);
    lv_obj_t * row = lv_obj_get_child(c->obj, 1);
    lv_obj_t * meta = lv_obj_get_child(c->obj, 2);
    lv_obj_t * dec = lv_obj_get_child(row, 0);
    lv_obj_t * value = lv_obj_get_child(row, 1);
    lv_obj_t * inc = lv_obj_get_child(row, 2);
    lv_obj_t * number = lv_obj_get_child(value, 0);
    lv_obj_t * unit = lv_obj_get_child(value, 1);
    lv_obj_t * text = lv_obj_get_child(meta, 1);
    const char * state = c->state == STATE_BUSY ? "pending" : c->error ? "error" : state_names[c->state];
    fprintf(w->f, "\"props\": { \"state\": \"%s\", \"value\": %d.%d, \"meta\": \"%s\" }, ", state,
            (int)(c->value / 10), (int)(c->value % 10), c->meta);

    fprintf(w->f, "\"parts\": { ");
    w->first = true;
    part(w, "root", c->obj, true);
    part(w, "label", label, true);
    part(w, "row", row, true);
    part(w, "dec", dec, true);
    part(w, "value", value, true);
    part(w, "inc", inc, true);
    part(w, "meta", meta, true);
    fprintf(w->f, " }, \"samples\": { ");

    lv_area_t a;
    lv_obj_get_coords(label, &a);
    w->first = true;
    uint32_t bg = sample(w, "bg", true, a.x1 + 1, a.y2 + 1); /* the gap under the label: the canvas */
    button_fill(w, "dec", dec);
    button_fill(w, "inc", inc);
    fprintf(w->f, " }, \"inks\": { ");

    w->first = true;
    ink(w, "label", "bg", label, bg);
    ink(w, "value", "bg", number, bg);
    ink(w, "unit", "bg", unit, bg);
    ink(w, "meta", "bg", text, bg);
    fprintf(w->f, " }");
}

/* List: a header, an interactive row in every state (no hover on touch), then a static row with the divider. */
static size_t list_cases(case_t * cases)
{
    size_t n = 0;
    for(int s = 0; s <= STATE_DISABLED; s++) cases[n++] = (case_t){ .state = (state_t)s };
    return n;
}

static lv_obj_t * list_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * list = nn_list_create(parent);
    lv_obj_set_width(list, LIST_W);
    nn_list_set_header(list, "Settings");
    lv_obj_t * row = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE);
    nn_list_item_set_icon(row, LV_SYMBOL_SETTINGS);
    nn_list_item_set_title(row, "Operating mode");
    nn_list_item_set_subtitle(row, state_names[c->state]);
    nn_list_item_set_value(row, "Auto");
    force(row, c->state);
    lv_obj_t * info = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC);
    nn_list_item_set_icon(info, LV_SYMBOL_SD_CARD);
    nn_list_item_set_title(info, "Firmware");
    nn_list_item_set_value(info, "1.4.2");
    return list;
}

static void list_write(writer_t * w, const case_t * c)
{
    lv_obj_t * header = lv_obj_get_child(c->obj, 0);
    lv_obj_t * row = lv_obj_get_child(c->obj, 1);
    lv_obj_t * info = lv_obj_get_child(c->obj, 2);
    lv_obj_t * leading = lv_obj_get_child(row, 0);
    lv_obj_t * title = lv_obj_get_child(lv_obj_get_child(row, 1), 0);
    lv_obj_t * subtitle = lv_obj_get_child(lv_obj_get_child(row, 1), 1);
    lv_obj_t * trailing = lv_obj_get_child(row, 2);
    lv_obj_t * value = lv_obj_get_child(trailing, 0);
    lv_obj_t * info_title = lv_obj_get_child(lv_obj_get_child(info, 1), 0);
    fprintf(w->f, "\"props\": { \"state\": \"%s\" }, ", state_names[c->state]);

    fprintf(w->f, "\"parts\": { ");
    w->first = true;
    part(w, "root", c->obj, true);
    part(w, "header", header, true);
    part(w, "row", row, true);
    part(w, "leading", leading, true);
    part(w, "title", title, false);
    part(w, "subtitle", subtitle, false);
    part_measure(w, "trailing", trailing, MEASURE_RING); /* after the title: x and width follow the text */
    part(w, "info", info, true);
    part(w, "info-title", info_title, false);
    fprintf(w->f, " }, \"samples\": { ");

    lv_area_t list;
    lv_area_t h;
    lv_area_t r;
    lv_area_t i;
    lv_obj_get_coords(c->obj, &list);
    lv_obj_get_coords(header, &h);
    lv_obj_get_coords(row, &r);
    lv_obj_get_coords(info, &i);
    int32_t border = lv_obj_get_style_border_width(c->obj, LV_PART_MAIN);
    int32_t row_mid = r.y1 + (r.y2 - r.y1) / 2;
    int32_t ring_x = r.x1 + lv_obj_get_style_outline_width(row, LV_PART_MAIN) / 2;
    w->first = true;
    sample(w, "edge", true, list.x1 + lv_area_get_width(&list) / 2, list.y1);
    uint32_t surface = sample(w, "surface", true, list.x1 + border + 2, h.y1 + 2);
    uint32_t under = sample(w, "row", true, r.x1 + 3, row_mid); /* the state layer, inside the ring */
    sample(w, "ring", c->state == STATE_FOCUSED, ring_x, row_mid);
    sample(w, "divider", true, i.x1 + lv_area_get_width(&i) / 2, i.y1);
    uint32_t info_bg = sample(w, "info-bg", true, i.x1 + 3, i.y1 + (i.y2 - i.y1) / 2);
    fprintf(w->f, " }, \"inks\": { ");

    w->first = true;
    ink(w, "header", "surface", header, surface);
    ink(w, "leading", "row", leading, under);
    ink(w, "title", "row", title, under);
    ink(w, "subtitle", "row", subtitle, under);
    ink(w, "trailing", "row", value, under);
    ink(w, "info-title", "info-bg", info_title, info_bg);
    fprintf(w->f, " }");
}

/* ---------------------------------------------------------------- device card */

static const char * const control_names[NN_DEVICE_CARD_BEHAVIOR_COUNT] = { "toggle", "none", "chevron" };
static const char * const status_names[NN_DEVICE_CARD_STATUS_COUNT] = { "ok", "warning", "critical", "info", "offline" };

/**
 * DeviceCard: every status on toggle cards, pending, a failed command, read-only cards, then compact cards with the
 * interactive card's states. The last row is compact: three default-density rows do not fit the 600 px panel.
 */
static size_t device_card_cases(case_t * cases)
{
    const nn_device_card_behavior_t toggle = NN_DEVICE_CARD_BEHAVIOR_TOGGLE;
    const nn_device_card_behavior_t read_only = NN_DEVICE_CARD_BEHAVIOR_READ_ONLY;
    const nn_device_card_behavior_t interactive = NN_DEVICE_CARD_BEHAVIOR_INTERACTIVE;
    const case_t list[] = {
        { .behavior = toggle, .checked = true, .title = "Air conditioner", .reading = "24", .unit = "°C", .meta = "Running" },
        { .behavior = toggle, .title = "Ceiling light", .reading = "Off", .meta = "Off" },
        { .behavior = toggle, .status = NN_DEVICE_CARD_STATUS_WARNING, .checked = true, .title = "Exhaust fan",
          .reading = "Level 3", .meta = "Check filter" },
        { .behavior = toggle, .status = NN_DEVICE_CARD_STATUS_OFFLINE, .checked = true, .title = "Smart plug",
          .reading = "0.8", .unit = "kW", .meta = "Offline" },
        { .behavior = toggle, .checked = true, .pending = true, .title = "Air conditioner", .reading = "22", .unit = "°C",
          .meta = "Turning on..." },
        { .behavior = toggle, .error = true, .title = "Blinds", .reading = "Open", .meta = "Rejected" },
        { .behavior = read_only, .status = NN_DEVICE_CARD_STATUS_CRITICAL, .title = "Sensor", .unit = "°C", .meta = "Fault" },
        { .behavior = read_only, .status = NN_DEVICE_CARD_STATUS_INFO, .checked = true, .title = "Controller",
          .reading = "1.4.2", .meta = "Update" },
        { .behavior = toggle, .compact = true, .checked = true, .title = "Pump", .reading = "3.2", .unit = "bar", .meta = "Running" },
        { .behavior = interactive, .compact = true, .checked = true, .title = "Meeting room", .reading = "3", .unit = "on",
          .meta = "Normal" },
        { .behavior = interactive, .compact = true, .checked = true, .state = STATE_PRESSED, .title = "Meeting room",
          .reading = "3", .unit = "on", .meta = "Normal" },
        { .behavior = interactive, .compact = true, .checked = true, .state = STATE_FOCUSED, .title = "Meeting room",
          .reading = "3", .unit = "on", .meta = "Normal" },
    };
    size_t n = sizeof(list) / sizeof(list[0]);
    for(size_t i = 0; i < n; i++) cases[i] = list[i];
    return n;
}

static lv_obj_t * device_card_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * card = nn_device_card_create(parent, c->behavior);
    lv_obj_set_width(card, CARD_W);
    if(c->compact) nn_device_card_set_density(card, NN_DEVICE_CARD_DENSITY_COMPACT);
    nn_device_card_set_icon(card, LV_SYMBOL_HOME);
    nn_device_card_set_title(card, c->title);
    nn_device_card_set_value(card, c->reading, c->unit);
    nn_device_card_set_status(card, c->status, c->pending || c->error ? "Running" : c->meta);
    nn_device_card_set_active(card, c->checked);
    if(c->pending) nn_device_card_set_pending(card, c->meta); /* the message replaces the reported text */
    if(c->error) nn_device_card_set_error(card, c->meta);
    if(c->behavior == NN_DEVICE_CARD_BEHAVIOR_INTERACTIVE) force(card, c->state);
    return card;
}

static void json_text(writer_t * w, const char * name, const char * text)
{
    key(w, name);
    if(text == NULL) fprintf(w->f, "null");
    else fprintf(w->f, "\"%s\"", text);
}

static void json_flag(writer_t * w, const char * name, bool on)
{
    key(w, name);
    fprintf(w->f, "%s", on ? "true" : "false");
}

static void device_card_write(writer_t * w, const case_t * c)
{
    lv_obj_t * card = c->obj;
    lv_obj_t * header = lv_obj_get_child(card, 0);
    lv_obj_t * icon = lv_obj_get_child(header, 0);
    lv_obj_t * end = lv_obj_get_child(header, 1); /* the toggle or the chevron */
    lv_obj_t * title = lv_obj_get_child(card, 1);
    lv_obj_t * value = lv_obj_get_child(card, 2);
    lv_obj_t * number = lv_obj_get_child(value, 0);
    lv_obj_t * unit = lv_obj_get_child(value, 1);
    lv_obj_t * status = lv_obj_get_child(card, 3);
    lv_obj_t * dot = lv_obj_get_child(status, 0);
    lv_obj_t * text = lv_obj_get_child(status, 1);
    bool toggle = c->behavior == NN_DEVICE_CARD_BEHAVIOR_TOGGLE;
    bool interactive = c->behavior == NN_DEVICE_CARD_BEHAVIOR_INTERACTIVE;

    fprintf(w->f, "\"props\": { ");
    w->first = true;
    json_text(w, "control", control_names[c->behavior]);
    json_text(w, "status", status_names[c->status]);
    json_text(w, "statusText", c->meta);
    json_flag(w, "active", c->checked);
    json_flag(w, "pending", c->pending);
    json_flag(w, "error", c->error);
    json_flag(w, "compact", c->compact);
    json_text(w, "state", state_names[c->state]);
    json_text(w, "title", c->title);
    json_text(w, "value", c->reading);
    json_text(w, "unit", c->unit);
    fprintf(w->f, " }, \"parts\": { ");

    w->first = true;
    part(w, "root", card, true);
    part(w, "header", header, true);
    part(w, "icon", icon, true);
    if(toggle) part(w, "control", end, true);
    if(interactive) part(w, "chevron", end, true);
    part(w, "title", title, true);
    part(w, "value", value, true);
    part(w, "status", status, true);
    fprintf(w->f, " }, \"samples\": { ");

    lv_area_t a;
    lv_area_t d;
    lv_obj_get_coords(card, &a);
    lv_obj_get_coords(dot, &d);
    int32_t border = lv_obj_get_style_border_width(card, LV_PART_MAIN);
    int32_t ring = lv_obj_get_style_outline_width(card, LV_PART_MAIN);
    int32_t ring_x = a.x1 - lv_obj_get_style_outline_pad(card, LV_PART_MAIN) - (ring + 1) / 2;
    int32_t mid_x = a.x1 + lv_area_get_width(&a) / 2;
    w->first = true;
    sample(w, "edge", true, mid_x, a.y1);
    uint32_t surface = sample(w, "surface", true, mid_x, a.y1 + border + 2); /* the padding: the state layer too */
    sample(w, "ring", c->state == STATE_FOCUSED, ring_x, a.y1 + lv_area_get_height(&a) / 2);
    sample(w, "dot", true, d.x1 + lv_area_get_width(&d) / 2, d.y1 + lv_area_get_height(&d) / 2);
    fprintf(w->f, " }, \"inks\": { ");

    w->first = true;
    ink(w, "icon", "surface", icon, surface);
    if(interactive) ink(w, "chevron", "surface", end, surface);
    ink(w, "title", "surface", title, surface);
    ink(w, "value", "surface", number, surface); /* the web's number is the value's own text */
    if(c->unit != NULL) ink(w, "unit", "surface", unit, surface);
    ink(w, "status", "surface", text, surface); /* the web's status text is the row's own text */
    fprintf(w->f, " }");
}

static size_t badge_cases(case_t * cases)
{
    size_t n = 0;
    for(unsigned tone = 0; tone < NN_BADGE_TONE_COUNT; tone++) {
        cases[n++] = (case_t){ .tone = (nn_badge_tone_t)tone, .value = 3 };
        cases[n++] = (case_t){ .tone = (nn_badge_tone_t)tone, .value = NN_BADGE_DEFAULT_MAX + 1 };
        cases[n++] = (case_t){ .tone = (nn_badge_tone_t)tone, .reading = "New" };
    }
    return n;
}

static lv_obj_t * badge_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * badge = nn_badge_create(parent);
    nn_badge_set_tone(badge, c->tone);
    if(c->reading) nn_badge_set_text(badge, c->reading);
    else nn_badge_set_count(badge, c->value, NN_BADGE_DEFAULT_MAX);
    return badge;
}

static void badge_write(writer_t * w, const case_t * c)
{
    const char * names[] = { "neutral", "accent", "critical" };
    lv_area_t a;
    lv_obj_get_coords(c->obj, &a);
    fprintf(w->f, "\"props\": { \"tone\": \"%s\", \"count\": %d", names[c->tone], (int)c->value);
    if(c->reading) fprintf(w->f, ", \"text\": \"%s\"", c->reading);
    fprintf(w->f, " }, \"parts\": { ");
    w->first = true;
    part(w, "root", c->obj, false);
    fprintf(w->f, " }, \"samples\": { ");
    w->first = true;
    uint32_t bg = sample(w, "fill", true, a.x1 + lv_area_get_width(&a) / 2, a.y1 + 1);
    fprintf(w->f, " }, \"inks\": { ");
    w->first = true;
    ink(w, "root", "fill", c->obj, bg);
    fprintf(w->f, " }");
}

static size_t dot_cases(case_t * cases)
{
    const char * labels[] = { "Normal", "Warning", "Critical", "Info", "Offline" };
    size_t n = 0;
    for(unsigned i = 0; i < NN_STATUS_DOT_STATUS_COUNT; i++) {
        cases[n++] = (case_t){ .dot_status = (nn_status_dot_status_t)i, .reading = labels[i] };
        cases[n++] = (case_t){ .dot_status = (nn_status_dot_status_t)i, .reading = labels[i], .wrap = true };
    }
    return n;
}

static lv_obj_t * dot_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * dot = nn_status_dot_create(parent, c->wrap ? NN_STATUS_DOT_LAYOUT_WRAP : NN_STATUS_DOT_LAYOUT_INLINE);
    lv_obj_set_width(dot, 220);
    nn_status_dot_set_status(dot, c->dot_status, c->reading);
    return dot;
}

static void dot_write(writer_t * w, const case_t * c)
{
    const char * status[] = { "ok", "warning", "critical", "info", "offline" };
    lv_obj_t * dot = lv_obj_get_child(c->obj, 0);
    lv_obj_t * label = lv_obj_get_child(c->obj, 1);
    lv_area_t a, d;
    lv_obj_get_coords(c->obj, &a);
    lv_obj_get_coords(dot, &d);
    fprintf(w->f, "\"props\": { \"status\": \"%s\", \"wrap\": %s, \"label\": \"%s\" }, \"parts\": { ",
            status[c->dot_status], c->wrap ? "true" : "false", c->reading);
    w->first = true;
    part(w, "root", c->obj, true);
    part(w, "dot", dot, true);
    part(w, "label", label, false);
    fprintf(w->f, " }, \"samples\": { ");
    w->first = true;
    uint32_t bg = sample(w, "canvas", true, a.x2, a.y1);
    sample(w, "marker", true, (d.x1 + d.x2) / 2, (d.y1 + d.y2) / 2);
    fprintf(w->f, " }, \"inks\": { ");
    w->first = true;
    ink(w, "label", "canvas", label, bg);
    fprintf(w->f, " }");
}

static size_t status_control_cases(case_t * cases)
{
    for(size_t i = 0; i < STATE_BUSY; i++) cases[i] = (case_t){ .state = (state_t)i };
    return STATE_BUSY;
}

static size_t bar_cases(case_t * cases)
{
    size_t n = status_control_cases(cases);
    for(size_t i = 0; i < n; i++) cases[i].value = NN_STATUS_BAR_STATUS_CRITICAL;
    cases[n++] = (case_t){ .value = NN_STATUS_BAR_STATUS_INFO };
    cases[n++] = (case_t){ .value = NN_STATUS_BAR_STATUS_WARNING };
    return n;
}

static void status_bar_tap(uint32_t id, void * context)
{
    (void)id;
    (void)context;
}

static lv_obj_t * status_bar_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * bar = nn_status_bar_create(parent);
    lv_obj_set_width(bar, 660);
    nn_status_bar_set_time(bar, "14:30 | Mon, 16 Nov");
    const nn_status_bar_item_t items[] = {
        { .id = 1, .icon = LV_SYMBOL_WIFI },
        { .id = 2, .icon = LV_SYMBOL_WARNING, .label = "3 alarms", .status = (nn_status_bar_status_t)c->value,
          .on_tap = status_bar_tap, .disabled = c->state == STATE_DISABLED },
    };
    nn_status_bar_set_items(bar, items, sizeof(items) / sizeof(items[0]));
    force(lv_obj_get_child(lv_obj_get_child(bar, 1), 1), c->state);
    return bar;
}

static void status_bar_write(writer_t * w, const case_t * c)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * time = lv_obj_get_child(c->obj, 0);
    lv_obj_t * item = lv_obj_get_child(lv_obj_get_child(c->obj, 1), 1);
    lv_obj_t * icon = lv_obj_get_child(item, 0);
    lv_obj_t * label = lv_obj_get_child(item, 1);
    lv_area_t a, box;
    lv_obj_get_coords(c->obj, &a);
    lv_obj_get_coords(item, &box);
    const char * statuses[] = { "neutral", "info", "warning", "critical" };
    fprintf(w->f, "\"props\": { \"state\": \"%s\", \"status\": \"%s\" }, \"parts\": { ", state_names[c->state], statuses[c->value]);
    w->first = true;
    part(w, "root", c->obj, true);
    part(w, "time", time, false);
    part_measure(w, "item", item, MEASURE_Y | MEASURE_RING);
    part_measure(w, "icon", icon, MEASURE_Y | MEASURE_W);
    part_measure(w, "label", label, MEASURE_Y);
    fprintf(w->f, " }, \"samples\": { ");
    w->first = true;
    uint32_t bg = sample(w, "canvas", true, a.x1 + 1, a.y1 + 1);
    int32_t center = (box.y1 + box.y2) / 2;
    uint32_t fill = sample(w, "fill", true, box.x2 - t->status_bar_item_padding_x / 2, center);
    sample(w, "ring", c->state == STATE_FOCUSED, box.x2 - t->stroke_focus / 2, center);
    fprintf(w->f, " }, \"inks\": { ");
    w->first = true;
    ink(w, "time", "canvas", time, bg);
    ink(w, "icon", "fill", icon, fill);
    ink(w, "label", "fill", label, fill);
    fprintf(w->f, " }");
}

static lv_obj_t * nav_create(lv_obj_t * parent, const case_t * c)
{
    lv_obj_t * rail = nn_nav_rail_create(parent, NULL, NULL);
    lv_obj_t * home = nn_nav_rail_add(rail, 1, LV_SYMBOL_HOME, "Home");
    lv_obj_t * alarms = nn_nav_rail_add(rail, 2, LV_SYMBOL_BELL, "Alarms");
    nn_nav_rail_add(rail, 3, LV_SYMBOL_LIST, "Devices");
    nn_nav_rail_set_current(rail, 1);
    nn_nav_rail_set_badge(rail, 2, 3, NN_BADGE_TONE_CRITICAL);
    force(home, c->state);
    force(alarms, c->state);
    return rail;
}

static void nav_write(writer_t * w, const case_t * c)
{
    lv_obj_t * home = lv_obj_get_child(c->obj, 0);
    lv_obj_t * alarms = lv_obj_get_child(c->obj, 1);
    lv_obj_t * pill = lv_obj_get_child(home, 0);
    lv_obj_t * alarm_pill = lv_obj_get_child(alarms, 0);
    lv_obj_t * badge = lv_obj_get_child(alarm_pill, 1);
    lv_obj_t * label = lv_obj_get_child(home, 1);
    lv_area_t a, p, q, b;
    lv_obj_get_coords(c->obj, &a);
    lv_obj_get_coords(pill, &p);
    lv_obj_get_coords(alarm_pill, &q);
    lv_obj_get_coords(badge, &b);
    fprintf(w->f, "\"props\": { \"state\": \"%s\" }, \"parts\": { ", state_names[c->state]);
    w->first = true;
    part(w, "root", c->obj, true);
    part(w, "home", home, true);
    part(w, "alarms", alarms, true);
    part(w, "pill", pill, true);
    part(w, "alarm-pill", alarm_pill, true);
    part_measure(w, "label", label, MEASURE_Y);
    /* The compact cover keeps the badge inside the touch target by trimming its upward overhang. */
    part_measure(w, "badge", badge, w->target->width == 800 ? 0 : MEASURE_Y);
    fprintf(w->f, " }, \"samples\": { ");
    w->first = true;
    uint32_t bg = sample(w, "canvas", true, a.x1 + 1, a.y1 + 1);
    uint32_t fill = sample(w, "current", true, (p.x1 + p.x2) / 2, p.y1 + 1);
    sample(w, "other", true, (q.x1 + q.x2) / 2, q.y1 + 1);
    sample(w, "badge-fill", true, (b.x1 + b.x2) / 2, b.y1 + 3);
    fprintf(w->f, " }, \"inks\": { ");
    w->first = true;
    ink(w, "icon", "current", lv_obj_get_child(pill, 0), fill);
    ink(w, "label", "canvas", label, bg);
    fprintf(w->f, " }");
}

typedef struct {
    const char * name;
    size_t (*cases)(case_t * cases);
    lv_obj_t * (*create)(lv_obj_t * parent, const case_t * c);
    void (*write)(writer_t * w, const case_t * c);
    int32_t cell_w; /* the grid the cases are laid out on */
    int32_t cell_h;
    int32_t columns;
    bool compact;
} widget_t;

static uint32_t surface_sample(writer_t * w, lv_obj_t * root)
{
    lv_area_t area;
    lv_obj_get_coords(root, &area);
    const int32_t middle = (area.x1 + area.x2) / 2;
    const int32_t border = nn_ui_tokens()->stroke_border;
    sample(w, "border", true, middle, area.y1);
    return sample(w, "surface", true, middle, area.y1 + border);
}

static void json_parts(writer_t * w)
{
    fprintf(w->f, " }, \"parts\": { ");
    w->first = true;
}

static uint32_t feedback_samples(writer_t * w, lv_obj_t * root)
{
    fprintf(w->f, " }, \"samples\": { ");
    w->first = true;
    uint32_t surface = surface_sample(w, root);
    fprintf(w->f, " }, \"inks\": { ");
    w->first = true;
    return surface;
}

static size_t banner_cases(case_t * cases)
{
    const char * titles[] = { "Info: service scheduled", "Warning: check the filter", "Critical: high temperature" };
    for(size_t i = 0; i < 3; i++) {
        cases[i] = (case_t){ .value = (int32_t)i, .title = titles[i], .meta = i ? "14:30" : NULL, .normal = i != 0 };
    }
    cases[3] = (case_t){ .value = NN_BANNER_STATUS_WARNING, .title = "Warning: service due" };
    return 4;
}

static lv_obj_t * banner_create(lv_obj_t * parent, const case_t * c)
{
    const nn_banner_config_t config = {
        .status = (nn_banner_status_t)c->value, .title = c->title, .meta = c->meta, .action = c->normal ? "View" : NULL,
    };
    lv_obj_t * banner = nn_banner_create(parent, &config);
    lv_obj_set_width(banner, 660);
    return banner;
}

static void banner_write(writer_t * w, const case_t * c)
{
    const char * statuses[] = { "info", "warning", "critical" };
    lv_obj_t * content = lv_obj_get_child(c->obj, 0);
    lv_obj_t * icon = lv_obj_get_child(content, 0);
    lv_obj_t * title = lv_obj_get_child(content, 1);
    lv_obj_t * meta = c->meta ? lv_obj_get_child(content, 2) : NULL;
    lv_obj_t * action = c->normal ? lv_obj_get_child(content, -1) : NULL;
    fprintf(w->f, "\"props\": { ");
    w->first = true;
    json_text(w, "status", statuses[c->value]);
    json_text(w, "title", c->title);
    json_text(w, "meta", c->meta);
    json_flag(w, "action", c->normal);
    json_parts(w);
    part(w, "root", c->obj, true);
    part(w, "icon", icon, true);
    part(w, "title", title, false);
    if(meta) part_measure(w, "meta", meta, MEASURE_Y);
    if(action) part_measure(w, "action", action, MEASURE_Y | MEASURE_RING);
    const uint32_t surface = feedback_samples(w, c->obj);
    ink(w, "icon", "surface", icon, surface);
    ink(w, "title", "surface", title, surface);
    if(meta) ink(w, "meta", "surface", meta, surface);
    fprintf(w->f, " }");
}

static size_t toast_cases(case_t * cases)
{
    cases[0] = (case_t){ .title = "Info: changes saved" };
    cases[1] = (case_t){ .title = "Info: service scheduled", .normal = true };
    cases[2] = (case_t){ .value = NN_TOAST_STATUS_ERROR, .title = "Error: command failed", .normal = true };
    cases[3] = (case_t){ .value = NN_TOAST_STATUS_ERROR, .title = "Error: device unavailable" };
    return 4;
}

static lv_obj_t * toast_create(lv_obj_t * parent, const case_t * c)
{
    const nn_toast_config_t config = { .status = (nn_toast_status_t)c->value, .text = c->title,
        .icon = c->normal ? (c->value == NN_TOAST_STATUS_ERROR ? LV_SYMBOL_WARNING : LV_SYMBOL_BELL) : NULL };
    return nn_toast_create_inline(parent, &config);
}

static void toast_write(writer_t * w, const case_t * c)
{
    lv_obj_t * icon = lv_obj_get_child(c->obj, 0);
    lv_obj_t * text = lv_obj_get_child(c->obj, 1);
    fprintf(w->f, "\"props\": { ");
    w->first = true;
    json_text(w, "status", c->value == NN_TOAST_STATUS_ERROR ? "error" : "info");
    json_text(w, "text", c->title);
    json_flag(w, "icon", c->normal);
    json_parts(w);
    part(w, "root", c->obj, false);
    if(c->normal) part(w, "icon", icon, true);
    part(w, "text", text, false);
    const uint32_t surface = feedback_samples(w, c->obj);
    if(c->normal) ink(w, "icon", "surface", icon, surface);
    ink(w, "text", "surface", text, surface);
    fprintf(w->f, " }");
}

static size_t dialog_cases(case_t * cases)
{
    cases[0] = (case_t){ .value = NN_DIALOG_STATUS_CRITICAL, .title = "Critical: heat", .meta = "14:30", .reading = "Check the equipment." };
    cases[1] = (case_t){ .value = NN_DIALOG_STATUS_WARNING, .title = "Warning: delete timer?", .normal = true, .reading = "The timer will be removed." };
    cases[2] = (case_t){ .value = NN_DIALOG_STATUS_INFO, .title = "Info: service due" };
    cases[3] = (case_t){ .value = NN_DIALOG_STATUS_NEUTRAL, .title = "Changes saved" };
    return 4;
}

static lv_obj_t * dialog_create(lv_obj_t * parent, const case_t * c)
{
    const char * icons[] = { NULL, LV_SYMBOL_BELL, LV_SYMBOL_WARNING, LV_SYMBOL_CLOSE };
    const nn_dialog_config_t config = {
        .status = (nn_dialog_status_t)c->value, .icon = icons[c->value], .title = c->title, .body = c->reading,
        .meta = c->meta, .dismiss = c->normal ? "Cancel" : NULL, .confirm = c->normal ? "Delete" : "OK",
        .destructive = c->normal,
    };
    lv_obj_t * dialog = nn_dialog_create_inline(parent, &config);
    lv_obj_set_width(dialog, 350);
    return dialog;
}

static void dialog_write(writer_t * w, const case_t * c)
{
    const char * statuses[] = { NULL, "info", "warning", "critical" };
    lv_obj_t * header = lv_obj_get_child(c->obj, 0);
    lv_obj_t * icon = lv_obj_get_child(header, 0);
    lv_obj_t * title = lv_obj_get_child(header, 1);
    lv_obj_t * body = lv_obj_get_child(c->obj, 1);
    lv_obj_t * meta = lv_obj_get_child(c->obj, 2);
    lv_obj_t * actions = lv_obj_get_child(c->obj, -1);
    fprintf(w->f, "\"props\": { ");
    w->first = true;
    json_text(w, "status", statuses[c->value]);
    json_text(w, "title", c->title);
    json_text(w, "body", c->reading);
    json_text(w, "meta", c->meta);
    json_flag(w, "destructive", c->normal);
    json_parts(w);
    part(w, "root", c->obj, true);
    part(w, "header", header, true);
    if(c->value) part(w, "icon", icon, true);
    part(w, "title", title, false);
    if(c->reading) part(w, "body", body, true);
    if(c->meta) part(w, "meta", meta, true);
    part(w, "actions", actions, true);
    if(c->normal) part_measure(w, "dismiss", lv_obj_get_child(actions, 0), MEASURE_Y | MEASURE_RING);
    part_measure(w, "confirm", lv_obj_get_child(actions, -1), MEASURE_Y | MEASURE_RING);
    const uint32_t surface = feedback_samples(w, c->obj);
    if(c->value) ink(w, "icon", "surface", icon, surface);
    ink(w, "title", "surface", title, surface);
    if(c->reading) ink(w, "body", "surface", body, surface);
    if(c->meta) ink(w, "meta", "surface", meta, surface);
    fprintf(w->f, " }");
}

/* RFC 006/008/009/021/023. Measure stable parts, independent of spinner phase. */
#include "nn_progress.h"
#include "nn_spinner.h"
#include "nn_qr_code.h"
#include "nn_empty_state.h"
#include "nn_segmented.h"
#include "nn_bubble.h"
#include "nn_chips.h"
#include "nn_media_action.h"
#include "nn_caro_board.h"

static size_t chat_cases(case_t *cases)
{
    for(int i=0;i<3;i++) cases[i]=(case_t){.value=i};
    return 3;
}

static lv_obj_t *chat_part(lv_obj_t *screen,const case_t *c)
{
    int i=c->value;
    lv_obj_t *o=NULL;
    if(!strcmp(c->title,"bubble"))
        o=nn_bubble_create(screen,i==0?"You":i==1?"Assistant":"You · Incomplete","Hello");
    else if(!strcmp(c->title,"progress"))
        o=nn_progress_create(screen,"Saving",i==1?-1:60,i==2?"Error":NULL,i==2);
    else if(!strcmp(c->title,"empty-state"))
        o=nn_empty_state_create(screen,(nn_empty_state_kind_t)i,NULL,"Status",NULL,NULL,NULL,NULL);
    else if(!strcmp(c->title,"segmented")){
        o=nn_segmented_create(screen,NN_SEGMENTED_WIDTH_FILL);
        nn_segmented_add(o,"One",NULL);
        nn_segmented_add(o,"Two",NULL);
        nn_segmented_select(o,i==1,i==1);
        if(i==2)lv_obj_add_state(lv_obj_get_child(o,0),LV_STATE_DISABLED);
    }else if(!strcmp(c->title,"spinner"))
        return nn_spinner_create_sized(screen,(nn_spinner_size_t)i);
    else {
        o=nn_qr_code_create(screen,"https://example.com/help","Scan",NULL,(nn_qr_code_state_t)i,NULL,NULL,NULL);
        lv_obj_set_width(o,nn_square_width(nn_ui_tokens(),nn_ui_tokens()->qr_code_size));
        return o;
    }
    lv_obj_set_width(o,340);
    return o;
}

static void chat_write(writer_t*w,const case_t*c)
{
    lv_obj_t*o=c->obj;
    const char *name=c->title;
    fprintf(w->f,"\"props\": { \"index\": %d }, \"parts\": { ",(int)c->value);
    w->first=true;
    bool plate=!strcmp(name,"qr-code");
    bool spin=!strcmp(name,"spinner");
    bool track=!strcmp(name,"progress");
    bool segment=!strcmp(name,"segmented");
    if(plate)o=lv_obj_get_child(o,0);
    part(w,"root",o,true);
    if(track)part(w,"track",lv_obj_get_child(o,1),true);
    if(segment)part_measure(w,"option",lv_obj_get_child(o,0),MEASURE_Y|MEASURE_X);
    fprintf(w->f," }, \"samples\": { ");
    w->first=true;
    lv_area_t a;
    lv_obj_get_coords(o,&a);
    if(plate||!strcmp(name,"bubble")||segment)sample(w,"surface",true,a.x1+3,(a.y1+a.y2)/2);
    if(segment)sample(w,"selected",true,a.x1+16,(a.y1+a.y2)/2);
    if(track&&c->value!=1)sample(w,"fill",true,a.x1+20,a.y2-nn_ui_tokens()->progress_track_height/2);
    if(spin)sample(w,"center",true,(a.x1+a.x2)/2,(a.y1+a.y2)/2);
    fprintf(w->f," }, \"inks\": {}");
}

static size_t media_cases(case_t *cases)
{
    cases[0] = (case_t){ .value = 0 };
    cases[1] = (case_t){ .value = 1 };
    return 2;
}

static size_t tile_cases(case_t *cases)
{
    for (int i = 0; i < 4; i++) cases[i] = (case_t){ .value = i };
    return 4;
}

/* channel-tile: a card, the current card, a row and the current row. video-card: a card, a live one, a partly watched one
 * and a row. media-action: with a word, open, and the two round ones. chips: the second is selected in the last case. */
static lv_obj_t *media_part(lv_obj_t *screen, const case_t *c)
{
    enum { WIDTH = 240 };
    if (!strcmp(c->title, "video-card")) {
        if (c->value == 3) {
            lv_obj_t *row = nn_video_card_row_create(screen);
            lv_obj_set_width(row, WIDTH);
            nn_video_card_row_set(row, "Morning walk", "3:15");
            return row;
        }
        nn_model_video_item_t video = {
            .title = "Morning walk", .channel = "NamNam", .has_duration_s = c->value != 1,
            .duration_s = 195, .live = c->value == 1,
        };
        lv_obj_t *card = nn_video_card_create(screen, WIDTH, &video, NULL, false);
        if (c->value == 2) nn_media_card_set_progress(card, 40);
        return card;
    }
    if (!strcmp(c->title, "media-action")) {
        if (c->value > 1) return nn_media_action_create_round(screen, u8"\ue034", c->value == 3);
        lv_obj_t *action = nn_media_action_create(screen, u8"\ue896", c->value ? NULL : "Channels");
        if (c->value) lv_obj_set_state(action, LV_STATE_CHECKED, true);
        return action;
    }
    if (!strcmp(c->title, "chips")) {
        lv_obj_t *chips = nn_chips_create(screen);
        lv_obj_set_width(chips, WIDTH);
        nn_chips_add(chips, "All", false);
        nn_chips_add(chips, "Saved", true);
        nn_chips_select(chips, (size_t)c->value);
        return chips;
    }
    lv_obj_t *tile = nn_channel_tile_create(screen, c->value < 2 ? NN_CHANNEL_TILE_LAYOUT_CARD : NN_CHANNEL_TILE_LAYOUT_ROW);
    lv_obj_set_width(tile, WIDTH);
    nn_channel_tile_set(tile, &(nn_channel_tile_content_t){ .name = "Regional", .number = 3, .meta = "Morning news",
        .progress = c->value == 1 ? 40 : -1, .favorite = c->value == 1, .current = c->value % 2 == 1 });
    return tile;
}

static void media_write(writer_t *w, const case_t *c)
{
    const bool tile = !strcmp(c->title, "channel-tile"), chips = !strcmp(c->title, "chips");
    const bool action = !strcmp(c->title, "media-action"), video = !strcmp(c->title, "video-card");
    const bool row = video && c->value == 3, round = action && c->value > 1;
    lv_area_t a;
    fprintf(w->f, "\"props\": { \"index\": %d }, \"parts\": {", (int)c->value);
    w->first = true;
    part_measure(w, "root", c->obj, action && !round ? MEASURE_ALL & ~(unsigned)MEASURE_W :
                 tile || chips || row || round ? MEASURE_ALL : MEASURE_ALL | MEASURE_SKIP_HEIGHT);
    lv_obj_t *plate = chips ? lv_obj_get_child(lv_obj_get_child(c->obj, 0), 0) :
        tile ? nn_channel_tile_image(c->obj) : lv_obj_get_child(c->obj, 0);
    if (!action) part(w, "plate", plate, !chips);
    fprintf(w->f, "}, \"samples\": {");
    w->first = true;
    lv_obj_get_coords(plate, &a);
    if (!action) sample(w, "image surface", true, a.x1 + (tile ? 5 : 12), (a.y1 + a.y2) / 2);
    if (video) sample(w, "watched", c->value == 2, a.x1 + 20, a.y2 - 1);
    if (video) sample(w, "not watched", c->value == 2, a.x2 - 20, a.y2 - 1);
    if (tile) sample(w, "body surface", true, a.x1 - 4, (a.y1 + a.y2) / 2);
    else if (row) sample(w, "body surface", true, a.x2 + 4, (a.y1 + a.y2) / 2);
    else if (!chips && !action) sample(w, "body surface", true, a.x1 + 4, a.y2 + 5);
    lv_obj_get_coords(c->obj, &a);
    /* Beside the glyph, which the web draws as a word while its icon font loads. */
    if (action) sample(w, "surface", true, round ? (a.x1 + a.x2) / 2 : a.x1 + 5, round ? a.y1 + 5 : (a.y1 + a.y2) / 2);
    fprintf(w->f, "}, \"inks\": {}");
}

static size_t one_case(case_t *cases)
{
    cases[0] = (case_t){ 0 };
    return 1;
}

/* One board with everything a cell can show. */
enum { BOARD_X = NN_CARO_CELL(2, 2), BOARD_O = NN_CARO_CELL(2, 5), BOARD_LAST = NN_CARO_CELL(5, 5), BOARD_WIN = NN_CARO_CELL(8, 3),
       BOARD_AIM = NN_CARO_CELL(10, 9) };

static lv_obj_t *board_create(lv_obj_t *screen, const case_t *c)
{
    LV_UNUSED(c);
    nn_caro_state_t state = { .phase = NN_CARO_YOUR_TURN, .last = BOARD_LAST, .line = { BOARD_WIN }, .line_count = 1 };
    state.cells[BOARD_X] = state.cells[BOARD_WIN] = NN_CARO_X;
    state.cells[BOARD_O] = state.cells[BOARD_LAST] = NN_CARO_O;
    lv_obj_t *board = nn_caro_board_create(screen);
    nn_caro_board_set(board, &state);
    nn_caro_board_aim(board, BOARD_AIM);
    return board;
}

static void board_write(writer_t *w, const case_t *c)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_area_t a;
    lv_obj_get_coords(c->obj, &a);
    const int32_t pitch = t->caro_board_cell, middle = (pitch + t->caro_board_grid_width) / 2;
    const int32_t inset = t->caro_board_piece_inset;
    const struct {
        const char *name;
        int32_t cell, x, y;
    } spots[] = {
        { "board", 0, 5, 5 }, { "grid", 0, 0, 9 }, { "right edge", 14, pitch, 9 },
        { "x", BOARD_X, middle, middle }, { "o", BOARD_O, inset + 1, middle }, { "inside o", BOARD_O, middle, middle },
        { "last border", BOARD_LAST, t->caro_board_grid_width, middle }, { "last surface", BOARD_LAST, middle, middle },
        { "win surface", BOARD_WIN, middle, 3 }, { "win piece", BOARD_WIN, middle, middle },
        { "aim border", BOARD_AIM, 1, middle }, { "aim surface", BOARD_AIM, middle, 5 },
        { "aim row", BOARD_AIM - 4, 6, middle }, { "aim column", BOARD_AIM - 2 * NN_CARO_SIZE, middle, 6 },
    };
    fprintf(w->f, "\"props\": { \"x\": %d, \"o\": %d, \"last\": %d, \"win\": %d, \"aim\": %d }, \"parts\": {",
            BOARD_X, BOARD_O, BOARD_LAST, BOARD_WIN, BOARD_AIM);
    w->first = true;
    part(w, "root", c->obj, true);
    fprintf(w->f, "}, \"samples\": {");
    w->first = true;
    for (size_t i = 0; i < sizeof(spots) / sizeof(*spots); i++)
        sample(w, spots[i].name, true, a.x1 + spots[i].cell % NN_CARO_SIZE * pitch + spots[i].x,
               a.y1 + spots[i].cell / NN_CARO_SIZE * pitch + spots[i].y);
    fprintf(w->f, "}, \"inks\": {}");
}

static const widget_t widgets[] = {
    { "caro-board", one_case, board_create, board_write, 0, 0, 1, true },
    { "video-card", tile_cases, media_part, media_write, 270, 220, 2, true },
    { "channel-tile", tile_cases, media_part, media_write, 270, 130, 2, true },
    { "chips", media_cases, media_part, media_write, 270, 100, 2, true },
    { "media-action", tile_cases, media_part, media_write, 270, 100, 2, true },
    { "bubble", chat_cases, chat_part, chat_write, 370, 135, 2, true },
    { "progress", chat_cases, chat_part, chat_write, 370, 100, 2, true },
    { "empty-state", chat_cases, chat_part, chat_write, 370, 220, 2, true },
    { "spinner", chat_cases, chat_part, chat_write, 80, 80, 3, true },
    { "segmented", chat_cases, chat_part, chat_write, 370, 120, 2, true },
    { "qr-code", chat_cases, chat_part, chat_write, 260, 350, 3, true },
    { "button", button_cases, button_create, button_write, 200, 110, 5, false },
    { "toggle", toggle_cases, toggle_create, toggle_write, 200, 110, 5, false },
    { "slider", slider_cases, slider_create, slider_write, 200, 110, 5, false },
    { "setpoint", setpoint_cases, setpoint_create, setpoint_write, 440, 180, 2, false },
    { "list", list_cases, list_create, list_write, 490, 200, 2, false },
    { "device-card", device_card_cases, device_card_create, device_card_write, 250, 200, 4, false },
    { "badge", badge_cases, badge_create, badge_write, 160, 60, 4, true },
    { "status-dot", dot_cases, dot_create, dot_write, 250, 60, 3, true },
    { "status-bar", bar_cases, status_bar_create, status_bar_write, 700, 76, 1, true },
    { "nav-rail", status_control_cases, nav_create, nav_write, 155, 300, 4, true },
    { "banner", banner_cases, banner_create, banner_write, 700, 96, 1, true },
    { "toast", toast_cases, toast_create, toast_write, 350, 96, 2, true },
    { "dialog", dialog_cases, dialog_create, dialog_write, 380, 270, 2, true },
};

/* ---------------------------------------------------------------- run */

static int run_widget(const sim_parity_target_t * target, const widget_t * widget, const char * out_dir,
                      const char * theme)
{
    const nn_tokens_t * t = nn_ui_tokens();
    case_t cases[MAX_CASES];
    size_t count = widget->cases(cases);

    lv_obj_t * previous = lv_screen_active();
    lv_obj_t * screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(screen);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_style_bg_color(screen, nn_color(t->bg_canvas), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    for(size_t i = 0; i < count; i++) {
        if(widget->create == chat_part || widget->create == media_part) cases[i].title=widget->name;
        cases[i].obj = widget->create(screen, &cases[i]);
        int32_t column = (int32_t)i % widget->columns;
        int32_t row = (int32_t)i / widget->columns;
        lv_obj_set_pos(cases[i].obj, MARGIN + column * widget->cell_w, MARGIN + row * widget->cell_h);
    }
    lv_screen_load(screen);
    if(previous != NULL) lv_obj_delete(previous);
    target->render();

    char path[512];
    snprintf(path, sizeof(path), "%s/parity-%s-%s.json", out_dir, widget->name, theme);
    writer_t w = { target, fopen(path, "w"), true };
    if(w.f == NULL) return 1;
    fprintf(w.f, "{\n  \"widget\": \"%s\",\n  \"theme\": \"%s\",\n  \"label\": \"%s\",\n  \"cases\": [\n", widget->name,
            theme, LABEL);
    for(size_t i = 0; i < count; i++) {
        fprintf(w.f, "    { ");
        widget->write(&w, &cases[i]);
        fprintf(w.f, " }%s\n", i + 1 < count ? "," : "");
    }
    fprintf(w.f, "  ]\n}\n");
    if(fclose(w.f) != 0) return 1;

    snprintf(path, sizeof(path), "%s/parity-%s-%s.png", out_dir, widget->name, theme);
    if(sim_png_write_rgb565(path, target->frame, target->width, target->height) != 0) return 1;
    printf("ok   parity cases: %u %s cases (%s) -> %s/parity-%s-%s.json\n", (unsigned)count, widget->name, theme,
           out_dir, widget->name, theme);
    return 0;
}

int sim_parity_run(const sim_parity_target_t * target, const char * out_dir, const char * theme, bool compact)
{
    int failures = 0;
    for(size_t i = 0; i < sizeof(widgets) / sizeof(widgets[0]); i++) {
        if(compact && !widgets[i].compact) continue;
        if(run_widget(target, &widgets[i], out_dir, theme) != 0) {
            fprintf(stderr, "FAIL could not write the %s parity cases (%s)\n", widgets[i].name, theme);
            failures++;
        }
    }
    return failures;
}
