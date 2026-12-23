/**
 * Behaviour tests for the LVGL widgets: what a screenshot cannot show (PLAYBOOK §16.17).
 * Headless, with simulated time and a scripted finger on the 1024x600 panel. Prints one line per check;
 * exits non-zero on any failure. Run by `npm run sim` before the renders.
 */
#include <stdio.h>
#include <string.h>

#include "lvgl.h"
#include "nn_app_shell_lvgl.h"
#include "nn_audit.h"
#include "nn_badge.h"
#include "nn_banner.h"
#include "nn_dialog.h"
#include "nn_button.h"
#include "nn_device_card.h"
#include "nn_list.h"
#include "nn_module_fixtures.h"
#include "nn_setpoint.h"
#include "nn_slider.h"
#include "nn_status_bar.h"
#include "nn_status_dot.h"
#include "nn_toast.h"
#include "nn_nav_rail.h"
#include "nn_toggle.h"
#include "nn_ui.h"

static int failures;
static int checks;

static void check(bool ok, const char * what)
{
    checks++;
    if(ok) {
        printf("ok   %s\n", what);
    }
    else {
        printf("FAIL %s\n", what);
        failures++;
    }
}

/* ---------------------------------------------------------------- simulated panel and finger */

static uint32_t now_ms;
static lv_point_t finger;
static bool finger_down;

static uint32_t tick(void)
{
    return now_ms;
}

static void read_cb(lv_indev_t * indev, lv_indev_data_t * data)
{
    LV_UNUSED(indev);
    data->point = finger;
    data->state = finger_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void flush_cb(lv_display_t * display, const lv_area_t * area, uint8_t * px_map)
{
    LV_UNUSED(area);
    LV_UNUSED(px_map);
    lv_display_flush_ready(display);
}

/** Lets simulated time pass: input is read, timers and animations run. */
static void wait_ms(uint32_t ms)
{
    for(uint32_t done = 0; done < ms; done += 10) {
        now_ms += 10;
        lv_timer_handler();
    }
}

static void tap_at(int32_t x, int32_t y)
{
    finger.x = x;
    finger.y = y;
    finger_down = true;
    wait_ms(100);
    finger_down = false;
    wait_ms(100);
}

/** Drags up from a point and returns how far the object scrolled. */
static int32_t drag_up(lv_obj_t * obj, int32_t x, int32_t y)
{
    const int32_t before = lv_obj_get_scroll_y(obj);
    finger.x = x;
    finger_down = true;
    for(int32_t step = 0; step <= 4; step++) {
        finger.y = y - 20 * step;
        wait_ms(50);
    }
    wait_ms(200);
    finger_down = false;
    wait_ms(100);
    return lv_obj_get_scroll_y(obj) - before;
}

static void tap(lv_obj_t * obj)
{
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    tap_at((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
}

static int clicks;
static int parent_clicks;

static void on_click(lv_event_t * e)
{
    LV_UNUSED(e);
    clicks++;
}

static void on_parent_click(lv_event_t * e)
{
    LV_UNUSED(e);
    parent_clicks++;
}

static bool bg_is(lv_obj_t * obj, lv_color_t expected)
{
    return lv_color_eq(lv_obj_get_style_bg_color(obj, LV_PART_MAIN), expected);
}

/* ---------------------------------------------------------------- tests */

static void test_button(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * screen = lv_obj_get_screen(parent);

    lv_obj_t * b = nn_button_create(parent);
    nn_button_set_icon(b, LV_SYMBOL_POWER);
    nn_button_set_text(b, "Turn on");
    lv_obj_center(b);
    lv_obj_set_event_bubble(b, true); /* worst case: the app lets clicks reach a clickable parent */
    lv_obj_add_event_cb(b, on_click, LV_EVENT_CLICKED, NULL);
    lv_obj_update_layout(screen);

    check(nn_button_is(b), "button: nn_button_is() knows its own buttons");
    check(!nn_button_is(parent), "button: nn_button_is() rejects other objects");
    check(lv_obj_get_height(b) == t->button_height_md, "button: md height is button.height.md");
    check(nn_button_get_variant(b) == NN_BUTTON_VARIANT_PRIMARY && nn_button_get_size(b) == NN_BUTTON_SIZE_MD,
          "button: defaults are primary / md (spec \"defaults\")");

    tap(b);
    check(clicks == 1 && parent_clicks == 1, "button: a tap clicks once (and bubbles when the app asks)");

    int32_t width = lv_obj_get_width(b);
    nn_button_set_loading(b, true);
    lv_obj_update_layout(screen);
    check(nn_button_get_loading(b), "button: loading is reported");
    check(lv_obj_get_width(b) == width, "button: loading keeps the measured width");
    tap(b);
    check(clicks == 1, "button: loading blocks activation");
    check(parent_clicks == 1, "button: a blocked click does not reach the parent either");
    nn_button_set_loading(b, false);
    tap(b);
    check(clicks == 2, "button: clicks work again when loading ends");

    lv_obj_add_state(b, LV_STATE_PRESSED);
    wait_ms(t->motion_duration_micro * 3);
    check(bg_is(b, nn_color_over(t->button_state_layer_fill, t->button_primary_bg, t->opacity_state_pressed)),
          "button: pressed = dark state layer pre-blended over primary bg");
    lv_obj_remove_state(b, LV_STATE_PRESSED);

    nn_button_set_variant(b, NN_BUTTON_VARIANT_GHOST);
    lv_obj_add_state(b, LV_STATE_PRESSED);
    wait_ms(t->motion_duration_micro * 3);
    check(bg_is(b, nn_color(t->button_ghost_fg)) &&
          lv_obj_get_style_bg_opa(b, LV_PART_MAIN) == t->opacity_state_pressed,
          "button: ghost pressed = content color at opacity.state.pressed");
    lv_obj_remove_state(b, LV_STATE_PRESSED);
    nn_button_set_variant(b, NN_BUTTON_VARIANT_PRIMARY);

    lv_obj_add_state(b, LV_STATE_DISABLED);
    wait_ms(t->motion_duration_micro * 3);
    lv_obj_t * label = lv_obj_get_child(b, 1);
    check(lv_obj_get_style_text_opa(label, LV_PART_MAIN) == t->button_disabled_opacity,
          "button: disabled content is at button.disabled.opacity");
    int parent_before = parent_clicks;
    tap(b);
    check(clicks == 2, "button: disabled does not click");
    if(parent_clicks != parent_before) {
        printf("note a tap on a disabled button reached its clickable parent (LVGL hit-tests past it)\n");
    }
    lv_obj_remove_state(b, LV_STATE_DISABLED);

    nn_button_set_variant(b, NN_BUTTON_VARIANT_SECONDARY);
    check(bg_is(b, nn_color(nn_tokens_dark_7in.button_secondary_bg)), "theme: secondary bg in dark");
    nn_ui_set_tokens(&nn_tokens_light_7in);
    wait_ms(t->motion_duration_micro * 3);
    check(bg_is(b, nn_color(nn_tokens_light_7in.button_secondary_bg)),
          "theme: nn_ui_set_tokens() restyles a live button (light)");
    nn_ui_set_tokens(&nn_tokens_dark_7in);
    wait_ms(t->motion_duration_micro * 3);

    lv_obj_t * icon_only = nn_button_create(parent);
    nn_button_set_icon(icon_only, LV_SYMBOL_SETTINGS);
    nn_button_set_size(icon_only, NN_BUTTON_SIZE_LG);
    lv_obj_update_layout(screen);
    int32_t looks_square = (int32_t)((float)t->button_height_lg / t->display_pixel_aspect + 0.5f);
    check(lv_obj_get_width(icon_only) == looks_square && lv_obj_get_height(icon_only) == t->button_height_lg,
          "button: icon-only looks square on the panel (width = height / display.pixel-aspect)");
    nn_button_set_size(icon_only, NN_BUTTON_SIZE_SM);
    lv_obj_update_layout(screen);
    check(lv_obj_get_width(icon_only) >= t->hit_area_min, "button: icon-only is never narrower than hit-area.min");
    nn_button_set_size(icon_only, NN_BUTTON_SIZE_LG);

    lv_obj_t * longer = nn_button_create(parent);
    nn_button_set_icon(longer, LV_SYMBOL_POWER);
    nn_button_set_text(longer, "Shut down the whole system now");
    lv_obj_set_width(longer, t->button_height_md * 3);
    lv_obj_update_layout(screen);
    lv_obj_update_layout(screen);
    lv_area_t box, text;
    lv_obj_get_content_coords(longer, &box);
    lv_obj_get_coords(lv_obj_get_child(longer, 1), &text);
    check(text.x1 >= box.x1 && text.x2 <= box.x2, "button: a long label stays inside the padding box (ends in dots)");
    check(lv_label_get_long_mode(lv_obj_get_child(longer, 1)) == LV_LABEL_LONG_MODE_DOTS, "button: label long mode is DOTS");

    /* Hit area: a panel whose hit-area.min is above the sm height gets an invisible click margin. */
    static nn_tokens_t roomy;
    roomy = nn_tokens_dark_7in;
    roomy.hit_area_min = t->button_height_sm + 2 * t->space_sm;
    lv_obj_t * small = nn_button_create(parent);
    nn_button_set_size(small, NN_BUTTON_SIZE_SM);
    nn_button_set_text(small, "Small");
    lv_obj_align(small, LV_ALIGN_TOP_MID, 0, t->space_3xl);
    lv_obj_add_event_cb(small, on_click, LV_EVENT_CLICKED, NULL);
    nn_ui_set_tokens(&roomy);
    lv_obj_update_layout(screen);
    lv_area_t s;
    lv_obj_get_coords(small, &s);
    int before = clicks;
    tap_at((s.x1 + s.x2) / 2, s.y1 - t->space_xs);
    check(clicks == before + 1, "button: hit area extends to hit-area.min around a small button");
    nn_ui_set_tokens(&nn_tokens_dark_7in);
    lv_obj_update_layout(screen);
    tap_at((s.x1 + s.x2) / 2, s.y1 - t->space_xs);
    check(clicks == before + 1, "button: no extra margin when the button already meets hit-area.min");

    lv_obj_delete(small);
    lv_obj_delete(longer);
    lv_obj_delete(icon_only);
    lv_obj_delete(b);
    wait_ms(50);
    check(lv_obj_get_child_count(parent) == 0, "button: delete frees the button and its parts");
}

/* ---------------------------------------------------------------- audit: each rule fires on a broken layout */

/* ---------------------------------------------------------------- toggle */

/* After a transition's duration: input is read and animations step once per refresh period, so allow two more. */
#define SETTLE_MS 100

static int changes;

static void on_change(lv_event_t * e)
{
    LV_UNUSED(e);
    changes++;
}

static lv_obj_t * track_of(lv_obj_t * toggle)
{
    return lv_obj_get_child(toggle, 0);
}

static lv_obj_t * thumb_of(lv_obj_t * toggle)
{
    return lv_obj_get_child(track_of(toggle), 0);
}

static void test_toggle(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    int32_t gap = (t->toggle_height - t->toggle_thumb_size) / 2;
    int32_t travel = t->toggle_width - t->toggle_height + t->toggle_thumb_size - nn_square_width(t, t->toggle_thumb_size);

    lv_obj_t * toggle = nn_toggle_create(parent);
    lv_obj_center(toggle);
    lv_obj_add_event_cb(toggle, on_change, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(toggle, on_click, LV_EVENT_CLICKED, NULL);
    wait_ms(50);
    lv_obj_t * track = track_of(toggle);
    lv_obj_t * thumb = thumb_of(toggle);

    lv_area_t root;
    lv_area_t touch;
    lv_obj_get_coords(toggle, &root);
    lv_obj_get_click_area(toggle, &touch);
    check(nn_toggle_is(toggle) && !nn_toggle_get_checked(toggle), "toggle: created off");
    check(lv_area_get_width(&root) >= t->toggle_hit_area && lv_area_get_height(&root) >= t->toggle_hit_area &&
          lv_area_get_width(&touch) >= t->hit_area_min && lv_area_get_height(&touch) >= t->hit_area_min,
          "toggle: the whole object is the hit area (>= toggle.hit-area, >= hit-area.min)");

    /* Above the track, inside the hit area. */
    clicks = 0;
    changes = 0;
    parent_clicks = 0;
    lv_area_t box;
    lv_obj_get_coords(track, &box);
    tap_at((root.x1 + root.x2) / 2, (root.y1 + box.y1) / 2);
    check(nn_toggle_get_checked(toggle) && changes == 1 && clicks == 1 && parent_clicks == 0,
          "toggle: a tap beside the track turns it on, sends VALUE_CHANGED, does not reach the parent");

    wait_ms(t->toggle_duration + SETTLE_MS);
    lv_area_t knob;
    lv_obj_get_coords(track, &box);
    lv_obj_get_coords(thumb, &knob);
    check(box.x2 - knob.x2 == gap && knob.y1 - box.y1 == gap,
          "toggle: on, the thumb rests at the right end with the same gap as off");
    check(bg_is(track, nn_color(t->toggle_on_track_bg)) && bg_is(thumb, nn_color(t->toggle_on_thumb)),
          "toggle: on colors on track and thumb");

    nn_toggle_set_pending(toggle, true);
    lv_obj_t * spinner = lv_obj_get_child(thumb, 0);
    clicks = 0;
    changes = 0;
    tap(toggle);
    check(nn_toggle_get_checked(toggle) && changes == 0 && clicks == 0 && spinner != NULL && !lv_obj_is_hidden(spinner),
          "toggle: pending shows the spinner and ignores taps (no flip, no click, no VALUE_CHANGED)");

    nn_toggle_set_checked(toggle, false);
    nn_toggle_set_pending(toggle, false);
    check(!nn_toggle_get_checked(toggle) && changes == 0 && lv_obj_is_hidden(spinner),
          "toggle: a revert from code sends no VALUE_CHANGED; pending off hides the spinner");
    wait_ms(t->toggle_duration + SETTLE_MS);
    lv_obj_get_coords(track, &box);
    lv_obj_get_coords(thumb, &knob);
    check(knob.x1 - box.x1 == gap, "toggle: off, the thumb slides back to the left end");

    finger.x = (root.x1 + root.x2) / 2;
    finger.y = (root.y1 + root.y2) / 2;
    finger_down = true;
    wait_ms(t->motion_duration_micro + SETTLE_MS);
    check(bg_is(track, nn_color_over(t->toggle_off_thumb, t->toggle_off_track_bg, t->opacity_state_pressed)),
          "toggle: pressed, the state layer is pre-blended into the track");
    finger_down = false;
    wait_ms(100);
    nn_toggle_set_checked(toggle, false); /* the release was a click: back to off */
    wait_ms(t->toggle_duration + SETTLE_MS);

    lv_obj_add_state(toggle, LV_STATE_DISABLED);
    changes = 0;
    tap(toggle);
    check(!nn_toggle_get_checked(toggle) && changes == 0 &&
          lv_obj_get_style_opa_layered(track, LV_PART_MAIN) == t->toggle_disabled_opacity,
          "toggle: disabled ignores taps; track and thumb fade together (opa_layered)");
    lv_obj_remove_state(toggle, LV_STATE_DISABLED);

    nn_ui_set_tokens(&nn_tokens_light_7in);
    check(bg_is(track, nn_color(nn_tokens_light_7in.toggle_off_track_bg)), "toggle: a theme switch restyles the track");
    nn_ui_set_tokens(t);

    lv_obj_t * fresh = nn_toggle_create(parent);
    nn_toggle_set_checked(fresh, true);
    check(lv_obj_get_style_translate_x(thumb_of(fresh), LV_PART_MAIN) == travel,
          "toggle: a new toggle shows its state at once (no slide before the first draw)");
    wait_ms(50);
    nn_toggle_set_checked(fresh, false);
    wait_ms(10);
    int32_t moving = lv_obj_get_style_translate_x(thumb_of(fresh), LV_PART_MAIN);
    wait_ms(t->toggle_duration + SETTLE_MS);
    check(moving > 0 && moving < travel && lv_obj_get_style_translate_x(thumb_of(fresh), LV_PART_MAIN) == 0,
          "toggle: once drawn, changes slide (toggle.duration)");

    lv_obj_delete(fresh);
    lv_obj_delete(toggle);
}

/* ---------------------------------------------------------------- runtime helpers */

static void test_runtime(void)
{
    char buf[24];
    bool ok = true;
    nn_format_number(buf, sizeof(buf), 245, 1);
    ok = ok && strcmp(buf, "24.5") == 0;
    nn_format_number(buf, sizeof(buf), -5, 1);
    ok = ok && strcmp(buf, "-0.5") == 0;
    nn_format_number(buf, sizeof(buf), 7, 0);
    ok = ok && strcmp(buf, "7") == 0;
    nn_format_number(buf, sizeof(buf), INT32_MIN, 0);
    ok = ok && strcmp(buf, "-2147483648") == 0;
    nn_format_number(buf, sizeof(buf), 1005, 2);
    ok = ok && strcmp(buf, "10.05") == 0;
    nn_ui_set_decimal_mark(',');
    nn_format_number(buf, sizeof(buf), 245, 1);
    ok = ok && strcmp(buf, "24,5") == 0;
    nn_ui_set_decimal_mark('.');
    check(ok, "runtime: nn_format_number writes fixed-point values with the locale's decimal mark");

    const lv_font_t * font = nn_ui_font(NN_FONT_TEXT, 20, 400);
    int32_t line = lv_font_get_line_height(font);
    int32_t top = -1;
    int32_t bottom = -1;
    nn_line_box(font, line + 7, &top, &bottom);
    bool split = top == 3 && bottom == 4;
    nn_line_box(font, line - 4, &top, &bottom);
    check(split && top == 0 && bottom == 0, "runtime: nn_line_box splits the leading like CSS, never below zero");
}

/* ---------------------------------------------------------------- slider */

static int inputs;
static int commits;

static void on_input(lv_event_t * e)
{
    LV_UNUSED(e);
    inputs++;
}

static void on_commit(lv_event_t * e)
{
    LV_UNUSED(e);
    commits++;
}

static void press_at(int32_t x, int32_t y)
{
    finger.x = x;
    finger.y = y;
    finger_down = true;
    wait_ms(100);
}

static void release(void)
{
    finger_down = false;
    wait_ms(100);
}

static void send_key(lv_obj_t * obj, uint32_t key)
{
    lv_obj_send_event(obj, LV_EVENT_KEY, &key);
}

static int32_t mid(int32_t a, int32_t b)
{
    return (a + b) / 2;
}

static void test_slider(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    int32_t inset = t->slider_thumb_size / 2;
    int32_t track_w = 400;

    lv_obj_t * slider = nn_slider_create(parent);
    lv_obj_set_width(slider, track_w + t->slider_thumb_size);
    lv_obj_center(slider);
    nn_slider_set_value(slider, 50);
    nn_slider_set_normal_range(slider, 40, 80);
    lv_obj_add_event_cb(slider, on_input, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(slider, on_commit, LV_EVENT_READY, NULL);
    wait_ms(50);
    lv_obj_t * track = lv_obj_get_child(slider, 0);
    lv_obj_t * fill = lv_obj_get_child(track, 0);
    lv_obj_t * band = lv_obj_get_child(slider, 1);
    lv_obj_t * thumb = lv_obj_get_child(slider, 2);

    lv_area_t root;
    lv_area_t box;
    lv_area_t knob;
    lv_area_t line;
    lv_obj_get_coords(slider, &root);
    lv_obj_get_coords(track, &box);
    lv_obj_get_coords(thumb, &knob);
    int32_t inner = track_w - 2 * t->stroke_border;
    check(nn_slider_is(slider) && lv_area_get_height(&root) == t->slider_hit_area && box.x1 - root.x1 == inset &&
          lv_area_get_width(&box) == track_w && LV_ABS(mid(knob.x1, knob.x2) - (box.x1 + track_w / 2)) <= 1 &&
          lv_obj_get_width(fill) == inner / 2,
          "slider: track inset by half the thumb, thumb centered on the value, fill inside the border");
    lv_obj_get_coords(band, &line);
    check(!lv_obj_is_hidden(band) && line.x1 == box.x1 + t->stroke_border + (inner * 40 + 50) / 100 &&
          lv_area_get_width(&line) == (inner * 80 + 50) / 100 - (inner * 40 + 50) / 100 &&
          line.y1 == box.y2 + 1 - t->stroke_border + t->space_2xs,
          "slider: the normal band spans 40-80 of the track, space.2xs under it");

    inputs = 0;
    commits = 0;
    parent_clicks = 0;
    press_at(box.x1 + track_w / 4, root.y1 + 2); /* in the hit area, above the track */
    int32_t pressed_value = nn_slider_get_value(slider);
    bool halo = lv_obj_get_style_outline_width(thumb, LV_PART_MAIN) == inset - t->stroke_border &&
                lv_obj_get_style_outline_opa(thumb, LV_PART_MAIN) == t->opacity_state_pressed &&
                bg_is(thumb, nn_color_over(t->slider_fill_bg, t->slider_thumb_bg, t->opacity_state_pressed));
    finger.x = box.x1 + track_w * 3 / 4;
    wait_ms(100);
    int32_t moved_value = nn_slider_get_value(slider);
    int32_t commits_while_down = commits;
    finger.x = box.x2 + 40; /* past the end: clamped */
    finger.y = root.y2 + 40; /* below the slider: the drag goes on (press lock) */
    wait_ms(100);
    int32_t clamped = nn_slider_get_value(slider);
    release();
    check(pressed_value == 25 && moved_value == 75 && clamped == 100 && inputs == 3 && commits_while_down == 0 &&
          commits == 1 && parent_clicks == 0,
          "slider: a drag follows the finger (VALUE_CHANGED), clamps at the end, sends READY once on release");
    check(halo, "slider: pressed shows the halo (thumb outline at the pressed opacity, thumb pre-blended)");
    check(lv_obj_get_style_outline_width(thumb, LV_PART_MAIN) == 0, "slider: released, the halo is gone");

    nn_slider_set_step(slider, 10);
    inputs = 0;
    commits = 0;
    press_at(box.x1 + track_w * 33 / 100, mid(box.y1, box.y2));
    release();
    nn_slider_set_value(slider, 47);
    check(nn_slider_get_value(slider) == 50 && inputs == 1 && commits == 1,
          "slider: values snap to the step; a value from code snaps too and sends no event");

    inputs = 0;
    commits = 0;
    send_key(slider, LV_KEY_RIGHT);
    int32_t right = nn_slider_get_value(slider);
    send_key(slider, LV_KEY_DOWN);
    int32_t down = nn_slider_get_value(slider);
    send_key(slider, LV_KEY_HOME);
    int32_t home = nn_slider_get_value(slider);
    send_key(slider, LV_KEY_END);
    check(right == 60 && down == 50 && home == 0 && nn_slider_get_value(slider) == 100 && inputs == 4 && commits == 4,
          "slider: keys step, HOME / END jump; each key step is committed (READY)");

    lv_obj_add_state(slider, LV_STATE_DISABLED);
    inputs = 0;
    commits = 0;
    press_at(box.x1 + 10, mid(box.y1, box.y2));
    release();
    send_key(slider, LV_KEY_HOME);
    check(nn_slider_get_value(slider) == 100 && inputs == 0 && commits == 0 &&
          lv_obj_get_style_opa_layered(track, LV_PART_MAIN) == t->slider_disabled_opacity &&
          lv_obj_get_style_opa_layered(thumb, LV_PART_MAIN) == t->slider_disabled_opacity,
          "slider: disabled ignores drags and keys; track and thumb fade (opa_layered)");
    lv_obj_remove_state(slider, LV_STATE_DISABLED);

    lv_obj_set_width(slider, track_w / 2 + t->slider_thumb_size);
    nn_slider_set_value(slider, 0);
    wait_ms(50);
    lv_obj_get_coords(track, &box);
    lv_obj_get_coords(thumb, &knob);
    lv_obj_get_coords(slider, &root);
    check(lv_area_get_width(&box) == track_w / 2 && lv_obj_get_width(fill) == 0 && knob.x1 >= root.x1 &&
          LV_ABS(mid(knob.x1, knob.x2) - box.x1) <= 1,
          "slider: a new width re-places everything; at the minimum the thumb's center is on the track's start");

    nn_ui_set_tokens(&nn_tokens_light_7in);
    check(bg_is(track, nn_color(nn_tokens_light_7in.slider_track_bg)), "slider: a theme switch restyles the track");
    nn_ui_set_tokens(t);

    lv_obj_delete(slider);
}

/* ---------------------------------------------------------------- setpoint */

static const char * text_of(lv_obj_t * label)
{
    return lv_label_get_text(label);
}

static void test_setpoint(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();

    lv_obj_t * sp = nn_setpoint_create(parent);
    lv_obj_set_width(sp, 320);
    lv_obj_center(sp);
    nn_setpoint_set_label(sp, "Setpoint");
    nn_setpoint_set_format(sp, 1, "C");
    nn_setpoint_set_range(sp, 160, 300);
    nn_setpoint_set_step(sp, 5);
    nn_setpoint_set_value(sp, 240);
    nn_setpoint_set_context(sp, "context");
    lv_obj_add_event_cb(sp, on_input, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(sp, on_commit, LV_EVENT_READY, NULL);
    wait_ms(50);
    lv_obj_t * row = lv_obj_get_child(sp, 1);
    lv_obj_t * dec = lv_obj_get_child(row, 0);
    lv_obj_t * number = lv_obj_get_child(lv_obj_get_child(row, 1), 0);
    lv_obj_t * inc = lv_obj_get_child(row, 2);
    lv_obj_t * meta = lv_obj_get_child(sp, 2);
    lv_obj_t * spinner = lv_obj_get_child(meta, 0);
    lv_obj_t * text = lv_obj_get_child(meta, 1);

    check(nn_setpoint_is(sp) && strcmp(text_of(number), "24.0") == 0 && strcmp(text_of(text), "context") == 0 &&
          lv_obj_get_height(sp) == t->setpoint_label_line + 2 * t->setpoint_gap + t->button_height_lg +
                                       t->setpoint_meta_line,
          "setpoint: shows the value and context; rows on CSS line heights (label, buttons, meta)");

    inputs = 0;
    commits = 0;
    tap(inc);
    bool at_once = strcmp(text_of(number), "24.5") == 0 && nn_setpoint_get_value(sp) == 245 && inputs == 1;
    wait_ms(300);
    int32_t early = commits;
    wait_ms(300);
    check(at_once && early == 0 && commits == 1,
          "setpoint: a tap changes the desired value at once; READY follows 600 ms after it");

    commits = 0;
    tap(inc);
    wait_ms(200);
    tap(inc);
    wait_ms(400);
    int32_t during = commits;
    wait_ms(200);
    check(nn_setpoint_get_value(sp) == 255 && during == 0 && commits == 1,
          "setpoint: taps in a row restart the delay: one READY for the last value");

    nn_setpoint_set_pending(sp, "sending");
    bool pending = nn_setpoint_get_pending(sp) && !lv_obj_is_hidden(spinner) && strcmp(text_of(text), "sending") == 0 &&
                   lv_color_eq(lv_obj_get_style_text_color(number, LV_PART_MAIN), nn_color(t->setpoint_pending_fg));
    nn_setpoint_set_pending(sp, NULL);
    check(pending && lv_obj_is_hidden(spinner) && strcmp(text_of(text), "context") == 0,
          "setpoint: pending dims the value and turns a spinner on the context line; done, the context is back");

    nn_setpoint_set_value(sp, 240);
    nn_setpoint_set_error(sp, "failed");
    bool error = strcmp(text_of(text), "failed") == 0 &&
                 lv_color_eq(lv_obj_get_style_text_color(text, LV_PART_MAIN), nn_color(t->setpoint_error_fg));
    inputs = 0;
    tap(dec);
    check(error && inputs == 1 && strcmp(text_of(text), "context") == 0 &&
          lv_color_eq(lv_obj_get_style_text_color(text, LV_PART_MAIN), nn_color(t->text_secondary)),
          "setpoint: an error shows in the critical color; the next tap clears it");
    wait_ms(700);

    nn_setpoint_set_value(sp, 300);
    bool top = lv_obj_has_state(inc, LV_STATE_DISABLED) && !lv_obj_has_state(dec, LV_STATE_DISABLED);
    inputs = 0;
    tap(inc);
    nn_setpoint_set_value(sp, 100); /* below the range: clamped */
    check(top && inputs == 0 && nn_setpoint_get_value(sp) == 160 && lv_obj_has_state(dec, LV_STATE_DISABLED),
          "setpoint: at the ends the step button is disabled; values from code are clamped");

    nn_setpoint_set_value(sp, 240);
    lv_obj_add_state(sp, LV_STATE_DISABLED);
    inputs = 0;
    tap(inc);
    bool locked = inputs == 0 && lv_obj_has_state(inc, LV_STATE_DISABLED) && lv_obj_has_state(dec, LV_STATE_DISABLED) &&
                  lv_color_eq(lv_obj_get_style_text_color(number, LV_PART_MAIN), nn_color(t->text_secondary));
    lv_obj_remove_state(sp, LV_STATE_DISABLED);
    check(locked && !lv_obj_has_state(inc, LV_STATE_DISABLED) && !lv_obj_has_state(dec, LV_STATE_DISABLED),
          "setpoint: disabled (offline) locks both buttons and dims the value; enabled again, they follow the range");

    nn_ui_set_decimal_mark(',');
    nn_setpoint_set_value(sp, 245);
    bool comma = strcmp(text_of(number), "24,5") == 0;
    nn_ui_set_decimal_mark('.');
    nn_ui_set_tokens(&nn_tokens_light_7in);
    bool restyled = lv_color_eq(lv_obj_get_style_text_color(text, LV_PART_MAIN),
                                nn_color(nn_tokens_light_7in.text_secondary));
    nn_ui_set_tokens(t);
    check(comma && restyled, "setpoint: the value uses the locale's decimal mark; a theme switch restyles it");

    commits = 0;
    tap(inc);
    lv_obj_delete(sp);
    wait_ms(700);
    check(commits == 0, "setpoint: deleted before the delay ends, no READY and no stray timer");
}

static int rule_hits[NN_AUDIT_RULE_COUNT];

static void count_rule(nn_audit_rule_t rule, const char * message, void * user_data)
{
    LV_UNUSED(message);
    LV_UNUSED(user_data);
    rule_hits[rule]++;
}

static uint32_t audit_area(lv_obj_t * area)
{
    memset(rule_hits, 0, sizeof(rule_hits));
    return nn_audit(area, count_rule, NULL);
}

/* ---------------------------------------------------------------- list */

static lv_border_side_t divider_of(lv_obj_t * row)
{
    return lv_obj_get_style_border_side(row, LV_PART_MAIN);
}

static lv_obj_t * part_of(lv_obj_t * row, int32_t part, int32_t child)
{
    lv_obj_t * box = lv_obj_get_child(row, part);
    return child < 0 ? box : lv_obj_get_child(box, child);
}

static void test_list(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();

    /* "thiet bi . phong hop, cafe, don u" with Vietnamese marks, as UTF-8 bytes (sources stay ASCII) */
    char caps[] = "thi\xE1\xBA\xBFt b\xE1\xBB\x8B \xC2\xB7 ph\xC3\xB2ng h\xE1\xBB\x8Dp, caf\xC3\xA9 \xC4\x91\xC6\xA1n \xC6\xB0u";
    nn_text_upper(caps);
    check(strcmp(caps, "THI\xE1\xBA\xBET B\xE1\xBB\x8A \xC2\xB7 PH\xC3\x92NG H\xE1\xBB\x8CP, CAF\xC3\x89 \xC4\x90\xC6\xA0N "
                       "\xC6\xAFU") == 0,
          "runtime: nn_text_upper capitalizes Vietnamese (NFC) and Latin-1 in place, other characters stay");

    lv_obj_t * list = nn_list_create(parent);
    lv_obj_set_width(list, 400);
    nn_list_set_header(list, "Settings");
    lv_obj_t * a = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE);
    nn_list_item_set_icon(a, LV_SYMBOL_WIFI);
    nn_list_item_set_title(a, "Wi-Fi");
    nn_list_item_set_subtitle(a, "Office");
    nn_list_item_set_value(a, "Connected");
    lv_obj_t * b = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC);
    nn_list_item_set_title(b, "Firmware");
    nn_list_item_set_value(b, "1.4.2");
    lv_obj_t * c = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC);
    nn_list_item_set_title(c, "Ceiling light");
    lv_obj_t * toggle = nn_toggle_create(nn_list_item_get_trailing(c));
    lv_obj_add_event_cb(a, on_click, LV_EVENT_CLICKED, NULL);
    wait_ms(50);

    lv_obj_t * header = lv_obj_get_child(list, 0);
    check(nn_list_is(list) && nn_list_item_is(a) && !nn_list_item_is(list) && !nn_list_is(a) &&
          strcmp(lv_label_get_text(header), "SETTINGS") == 0 &&
          lv_obj_get_height(header) == t->space_sm + t->list_header_line + t->space_2xs,
          "list: the header shows in capitals on its own line box (space.sm + list.header-line + space.2xs)");
    check(divider_of(a) == LV_BORDER_SIDE_NONE && divider_of(b) == LV_BORDER_SIDE_TOP &&
          divider_of(c) == LV_BORDER_SIDE_TOP && lv_obj_get_height(a) == t->list_item_min_height &&
          lv_obj_get_height(b) == t->list_item_min_height,
          "list: rows are list-item.min-height tall; every row after the first draws the divider");

    lv_area_t row;
    lv_area_t title;
    lv_obj_get_coords(b, &row);
    lv_obj_get_coords(part_of(b, 1, 0), &title);
    int32_t inner = t->list_item_min_height - t->stroke_border - 2 * t->list_item_padding_y;
    int32_t offset = title.y1 - (row.y1 + t->stroke_border + t->list_item_padding_y);
    check(LV_ABS(2 * offset - (inner - t->list_item_title_line)) <= 1 && lv_obj_is_hidden(part_of(b, 1, 1)) &&
          lv_obj_is_hidden(part_of(b, 0, -1)) && lv_obj_is_hidden(part_of(b, 2, 1)),
          "list: a row without subtitle, icon or chevron centers its title and leaves the empty parts out");
    check(lv_obj_get_height(c) == t->stroke_border + 2 * t->list_item_padding_y + LV_MAX(t->toggle_hit_area, t->toggle_height),
          "list: a row grows to fit a taller control (the toggle's hit area)");

    clicks = 0;
    parent_clicks = 0;
    tap(a);
    check(clicks == 1 && parent_clicks == 0 && lv_obj_get_width(a) >= t->hit_area_min,
          "list: an interactive row is one tap target (LV_EVENT_CLICKED), not passed to the parent");

    lv_area_t box;
    lv_obj_get_coords(a, &box);
    press_at(box.x1 + t->list_item_padding_x / 2, mid(box.y1, box.y2));
    wait_ms(t->motion_duration_micro + SETTLE_MS);
    bool pressed = lv_obj_get_style_bg_opa(a, LV_PART_MAIN) == t->opacity_state_pressed &&
                   bg_is(a, nn_color(t->text_primary));
    release();
    wait_ms(t->motion_duration_micro + SETTLE_MS);
    check(pressed && lv_obj_get_style_bg_opa(a, LV_PART_MAIN) == LV_OPA_TRANSP,
          "list: pressed, the row shows the state layer (text.primary at the pressed opacity); released, it fades out");

    parent_clicks = 0;
    bool checked = nn_toggle_get_checked(toggle);
    tap(b);
    int32_t through = parent_clicks;
    tap(toggle);
    check(!lv_obj_is_clickable(b) && through == 1 && nn_toggle_get_checked(toggle) != checked && parent_clicks == 1,
          "list: a static row takes no taps (they reach what is below it); its toggle works on its own");

    lv_obj_add_state(toggle, LV_STATE_FOCUS_KEY);
    wait_ms(SETTLE_MS);
    audit_area(list);
    lv_obj_remove_state(toggle, LV_STATE_FOCUS_KEY);
    check(rule_hits[NN_AUDIT_OVERFLOW] == 0,
          "list: a focused control in the trailing slot keeps its whole ring (drawn and redrawn past the slot)");

    lv_obj_set_hidden(toggle, true);
    wait_ms(SETTLE_MS);
    bool gone = lv_obj_is_hidden(part_of(c, 2, -1));
    lv_obj_set_hidden(toggle, false);
    wait_ms(SETTLE_MS);
    check(gone && !lv_obj_is_hidden(part_of(c, 2, -1)),
          "list: the trailing slot follows its control when the owner hides or shows it");

    lv_obj_add_state(a, LV_STATE_DISABLED);
    clicks = 0;
    tap(a);
    lv_opa_t faded = t->list_item_disabled_opacity;
    check(clicks == 0 && lv_obj_get_style_opa_layered(part_of(a, 0, -1), LV_PART_MAIN) == faded &&
          lv_obj_get_style_opa_layered(part_of(a, 1, -1), LV_PART_MAIN) == faded &&
          lv_obj_get_style_opa_layered(part_of(a, 2, -1), LV_PART_MAIN) == faded &&
          lv_obj_get_style_opa_layered(a, LV_PART_MAIN) == LV_OPA_COVER,
          "list: disabled, a row takes no taps; icon, texts and trailing fade, the row (divider) does not");
    lv_obj_remove_state(a, LV_STATE_DISABLED);

    lv_group_t * group = lv_group_create();
    lv_group_set_default(group);
    lv_obj_t * focusable = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_INTERACTIVE);
    lv_obj_t * plain = nn_list_item_create(list, NN_LIST_ITEM_BEHAVIOR_STATIC);
    check(lv_obj_get_group(focusable) == group && lv_obj_get_group(plain) == NULL &&
          !lv_obj_is_hidden(part_of(focusable, 2, 1)) && lv_obj_is_hidden(part_of(plain, 2, -1)),
          "list: interactive rows join the focus group and show a chevron; a static row with nothing to trail hides the slot");
    lv_group_set_default(NULL);
    lv_group_delete(group);
    lv_obj_delete(focusable);
    lv_obj_delete(plain);

    lv_obj_delete(a);
    bool first_after_delete = divider_of(b) == LV_BORDER_SIDE_NONE && divider_of(c) == LV_BORDER_SIDE_TOP;
    lv_obj_move_to_index(c, 1); /* right after the header */
    check(first_after_delete && divider_of(c) == LV_BORDER_SIDE_NONE && divider_of(b) == LV_BORDER_SIDE_TOP,
          "list: the divider follows the order when rows are deleted or moved");

    nn_list_set_header(list, NULL);
    check(lv_obj_get_child_count(list) == 2 && divider_of(c) == LV_BORDER_SIDE_NONE,
          "list: the header can be removed; the rows stay as they are");

    nn_ui_set_tokens(&nn_tokens_light_7in);
    check(bg_is(list, nn_color(nn_tokens_light_7in.list_bg)) &&
          lv_color_eq(lv_obj_get_style_border_color(b, LV_PART_MAIN), nn_color(nn_tokens_light_7in.list_item_divider)),
          "list: a theme switch restyles the surface and the dividers");
    nn_ui_set_tokens(t);

    lv_obj_delete(list);
}

/* ---------------------------------------------------------------- device card */

enum { CARD_HEADER, CARD_TITLE, CARD_VALUE, CARD_STATUS };

static lv_obj_t * card_part(lv_obj_t * card, int32_t part, int32_t child)
{
    lv_obj_t * box = lv_obj_get_child(card, part);
    return child < 0 ? box : lv_obj_get_child(box, child);
}

static bool text_color_is(lv_obj_t * obj, uint32_t rgb)
{
    return lv_color_eq(lv_obj_get_style_text_color(obj, LV_PART_MAIN), nn_color(rgb));
}

static int32_t card_height(const nn_tokens_t * t, bool compact, int32_t status_lines)
{
    int32_t icon = compact ? t->device_card_compact_icon_size : t->device_card_icon_size;
    int32_t padding = compact ? t->device_card_compact_padding : t->device_card_padding;
    int32_t value = compact ? t->device_card_compact_value_line : t->device_card_value_line;
    return 2 * t->stroke_border + 2 * padding + LV_MAX(icon, t->device_card_control_height) +
           t->device_card_title_line + value + status_lines * t->device_card_meta_line + 3 * t->device_card_gap;
}

static void test_device_card(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    const int32_t card_w = 240;

    lv_obj_t * card = nn_device_card_create(parent, NN_DEVICE_CARD_BEHAVIOR_TOGGLE);
    lv_obj_set_width(card, card_w);
    nn_device_card_set_icon(card, LV_SYMBOL_TINT);
    nn_device_card_set_title(card, "Air conditioner");
    nn_device_card_set_value(card, "24", "\xC2\xB0" "C");
    nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OK, "Off");
    lv_obj_add_event_cb(card, on_change, LV_EVENT_VALUE_CHANGED, NULL);
    wait_ms(50);

    lv_obj_t * header = card_part(card, CARD_HEADER, -1);
    lv_obj_t * icon = card_part(card, CARD_HEADER, 0);
    lv_obj_t * toggle = card_part(card, CARD_HEADER, 1);
    lv_obj_t * number = card_part(card, CARD_VALUE, 0);
    lv_obj_t * unit = card_part(card, CARD_VALUE, 1);
    lv_obj_t * dot = card_part(card, CARD_STATUS, 0);
    lv_obj_t * text = card_part(card, CARD_STATUS, 1);
    lv_obj_t * spinner = card_part(card, CARD_STATUS, 2);

    bool regular = lv_obj_get_height(card) == card_height(t, false, 1) &&
                   lv_obj_get_height(card_part(card, CARD_VALUE, -1)) == t->device_card_value_line;
    nn_device_card_set_density(card, NN_DEVICE_CARD_DENSITY_COMPACT);
    wait_ms(SETTLE_MS);
    bool compact = lv_obj_get_height(card) == card_height(t, true, 1);
    nn_device_card_set_density(card, NN_DEVICE_CARD_DENSITY_DEFAULT);
    wait_ms(SETTLE_MS);
    check(nn_device_card_is(card) && regular && compact && lv_obj_get_height(card) == card_height(t, false, 1),
          "device card: header, title, value and status on their line boxes, gap apart, in both densities; "
          "the unit does not grow the value's line");

    lv_area_t h;
    lv_area_t k;
    lv_area_t k_area;
    lv_area_t track;
    lv_obj_get_coords(header, &h);
    lv_obj_get_coords(toggle, &k);
    lv_obj_get_coords(lv_obj_get_child(toggle, 0), &track);
    int32_t spill = (t->device_card_control_hit_area - t->device_card_control_height) / 2;
    check(nn_toggle_is(toggle) && k.y1 == h.y1 - spill && track.y1 == h.y1 && track.y2 == h.y2 && k.x2 == h.x2,
          "device card: the toggle's track fills the header and its hit area spills into the padding (the web's margins)");

    lv_obj_add_state(toggle, LV_STATE_FOCUS_KEY);
    wait_ms(SETTLE_MS);
    audit_area(card);
    lv_obj_remove_state(toggle, LV_STATE_FOCUS_KEY);
    check(rule_hits[NN_AUDIT_OVERFLOW] == 0 && rule_hits[NN_AUDIT_CONTAINMENT] == 0,
          "device card: the toggle's hit area and focused ring past the header are drawn and redrawn");

    changes = 0;
    tap(toggle);
    bool desired = changes == 1 && nn_device_card_get_active(card) && nn_toggle_get_checked(toggle);
    wait_ms(t->motion_duration_micro + SETTLE_MS);
    check(desired && text_color_is(icon, t->device_card_icon_on),
          "device card: a tap shows the desired state at once (toggle and icon) and sends LV_EVENT_VALUE_CHANGED");

    changes = 0;
    nn_device_card_set_active(card, false); /* the owner reverts: the command failed */
    bool quiet = changes == 0;              /* no LV_EVENT_VALUE_CHANGED: a revert starts no new command */
    nn_device_card_set_error(card, "No response");
    bool shown = strcmp(lv_label_get_text(text), "No response") == 0 &&
                 text_color_is(text, t->device_card_status_critical) && bg_is(dot, nn_color(t->device_card_status_critical));
    nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OK, "Off");
    bool kept = strcmp(lv_label_get_text(text), "No response") == 0;
    changes = 0;
    tap(toggle);
    check(quiet && shown && kept && changes == 1 && strcmp(lv_label_get_text(text), "Off") == 0 &&
              text_color_is(text, t->device_card_meta_fg) && bg_is(dot, nn_color(t->device_card_status_ok)),
          "device card: a revert from code sends no event; a failed command shows critical (text and dot) through "
          "status updates, until the next tap");

    nn_device_card_set_error(card, "Rejected");
    nn_device_card_set_pending(card, "Turning on...");
    wait_ms(SETTLE_MS);
    lv_area_t words;
    lv_area_t spin;
    lv_obj_get_coords(text, &words);
    lv_obj_get_coords(spinner, &spin);
    bool busy = nn_device_card_get_pending(card) && nn_toggle_get_pending(toggle) && !lv_obj_is_hidden(spinner) &&
                strcmp(lv_label_get_text(text), "Turning on...") == 0 && spin.x1 == words.x2 + 1 + t->space_xs;
    changes = 0;
    tap(toggle);
    bool locked = changes == 0;
    nn_device_card_set_pending(card, NULL);
    wait_ms(SETTLE_MS);
    check(busy && locked && lv_obj_is_hidden(spinner) && !nn_toggle_get_pending(toggle),
          "device card: pending clears the error, shows the message with a spinner right after it and locks the toggle");

    nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OFFLINE, "Offline");
    wait_ms(t->motion_duration_micro + SETTLE_MS);
    changes = 0;
    tap(toggle);
    bool offline = changes == 0 && lv_obj_has_state(toggle, LV_STATE_DISABLED) &&
                   text_color_is(number, t->device_card_meta_fg) && text_color_is(icon, t->device_card_meta_fg) &&
                   bg_is(dot, nn_color(t->device_card_status_offline)) && nn_device_card_get_status(card) == NN_DEVICE_CARD_STATUS_OFFLINE;
    nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_OK, "Running");
    check(offline && !lv_obj_has_state(toggle, LV_STATE_DISABLED),
          "device card: offline disables the toggle and shows value and icon as secondary; online again, it works");

    nn_device_card_set_status(card, NN_DEVICE_CARD_STATUS_WARNING, "Filter needs cleaning, airflow reduced by half");
    nn_device_card_set_value(card, "Cooling at full power", "kW");
    wait_ms(SETTLE_MS);
    lv_area_t row;
    lv_area_t num;
    lv_area_t u;
    lv_obj_get_coords(card_part(card, CARD_STATUS, -1), &row);
    lv_obj_get_coords(text, &words);
    lv_obj_get_coords(card_part(card, CARD_VALUE, -1), &h);
    lv_obj_get_coords(number, &num);
    lv_obj_get_coords(unit, &u);
    int32_t lines = lv_obj_get_height(text) / t->device_card_meta_line;
    check(words.x2 <= row.x2 && lines >= 2 && lv_obj_get_height(text) == lines * t->device_card_meta_line &&
              text_color_is(text, t->device_card_status_warning) && u.x2 <= h.x2 && num.x2 < u.x1 &&
              lv_obj_get_height(number) >= 2 * t->device_card_value_line,
          "device card: a long status or value wraps inside the card (lines on their line height) instead of running out");

    nn_device_card_set_value(card, NULL, "\xC2\xB0" "C");
    check(strcmp(lv_label_get_text(number), "-") == 0,
          "device card: no reading shows a dash (an em dash where the font has one; the built-in font has none)");

    nn_ui_set_tokens(&nn_tokens_light_7in);
    bool themed = bg_is(card, nn_color(nn_tokens_light_7in.device_card_bg)) &&
                  bg_is(dot, nn_color(nn_tokens_light_7in.device_card_status_warning)) &&
                  text_color_is(text, nn_tokens_light_7in.device_card_status_warning);
    nn_ui_set_tokens(t);
    check(themed, "device card: a theme switch restyles the surface and the status row it shows");

    lv_group_t * group = lv_group_create();
    lv_group_set_default(group);
    lv_obj_t * room = nn_device_card_create(parent, NN_DEVICE_CARD_BEHAVIOR_INTERACTIVE);
    lv_group_set_default(NULL);
    lv_obj_set_pos(room, card_w + 20, 0);
    lv_obj_set_width(room, card_w);
    nn_device_card_set_title(room, "Meeting room A");
    lv_obj_add_event_cb(room, on_click, LV_EVENT_CLICKED, NULL);
    wait_ms(50);
    clicks = 0;
    tap(room);
    bool clicked = clicks == 1;
    lv_area_t r;
    lv_obj_get_coords(room, &r);
    press_at(r.x1 + t->device_card_padding / 2, mid(r.y1, r.y2));
    wait_ms(t->motion_duration_micro + SETTLE_MS);
    bool pressed = bg_is(room, nn_color_over(t->text_primary, t->device_card_bg, (lv_opa_t)t->opacity_state_pressed));
    release();
    wait_ms(t->motion_duration_micro + SETTLE_MS);
    lv_obj_t * room_header = card_part(room, CARD_HEADER, -1);
    check(clicked && pressed && bg_is(room, nn_color(t->device_card_bg)) && lv_obj_get_group(room) == group &&
              lv_obj_get_child_count(room_header) == 2 && !nn_toggle_is(lv_obj_get_child(room_header, 1)),
          "device card: an interactive card is one tap target in the focus group, with a pressed state and a chevron");
    lv_group_delete(group);

    lv_obj_t * sensor = nn_device_card_create(parent, NN_DEVICE_CARD_BEHAVIOR_READ_ONLY);
    lv_obj_set_pos(sensor, 2 * (card_w + 20), 0);
    lv_obj_set_width(sensor, card_w);
    wait_ms(50);
    parent_clicks = 0;
    tap(sensor);
    check(!lv_obj_is_clickable(sensor) && lv_obj_get_child_count(card_part(sensor, CARD_HEADER, -1)) == 1 &&
              parent_clicks == 1,
          "device card: a read-only card has no control and takes no taps");

    bool centered = true;
    lv_obj_t * headers[] = { header, room_header, card_part(sensor, CARD_HEADER, -1) };
    for(size_t i = 0; i < sizeof(headers) / sizeof(headers[0]); i++) {
        lv_obj_get_coords(headers[i], &h);
        bool tall = lv_area_get_height(&h) == LV_MAX(t->device_card_icon_size, t->device_card_control_height);
        for(uint32_t j = 0; j < lv_obj_get_child_count(headers[i]); j++) {
            lv_obj_get_coords(lv_obj_get_child(headers[i], (int32_t)j), &k_area);
            centered = centered && tall && (k_area.y1 + k_area.y2) / 2 == (h.y1 + h.y2) / 2;
        }
    }
    check(centered, "device card: the header is as tall with or without a control and centers what it holds "
                    "(titles line up across cards)");

    lv_obj_delete(card);
    lv_obj_delete(room);
    lv_obj_delete(sensor);
}

static lv_obj_t * plain_box(lv_obj_t * parent, int32_t width, int32_t height)
{
    lv_obj_t * box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_size(box, width, height);
    return box;
}

static void test_audit(lv_obj_t * screen)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * area = plain_box(screen, lv_pct(100), lv_pct(100));

    lv_obj_t * clean = nn_button_create(area);
    nn_button_set_text(clean, "Turn on");
    lv_obj_center(clean);
    check(audit_area(area) == 0, "audit: a clean layout has no problems");

    lv_obj_set_height(clean, t->hit_area_min - t->space_md);
    audit_area(area);
    check(rule_hits[NN_AUDIT_HIT_AREA] == 1, "audit: hit-area fires on a control below hit-area.min");
    lv_obj_delete(clean);

    /* Two small buttons whose click margins reach into each other. */
    static nn_tokens_t roomy;
    roomy = *t;
    roomy.hit_area_min = t->button_height_sm + 2 * t->space_sm;
    nn_ui_set_tokens(&roomy);
    lv_obj_t * left = nn_button_create(area);
    lv_obj_t * right = nn_button_create(area);
    nn_button_set_size(left, NN_BUTTON_SIZE_SM);
    nn_button_set_size(right, NN_BUTTON_SIZE_SM);
    nn_button_set_text(left, "On");
    nn_button_set_text(right, "Off");
    lv_obj_set_pos(left, t->space_3xl, t->space_3xl);
    lv_obj_align_to(right, left, LV_ALIGN_OUT_RIGHT_MID, t->space_xs, 0);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERLAP] == 1 && rule_hits[NN_AUDIT_HIT_AREA] == 0,
          "audit: overlap fires when two touch areas meet");
    lv_obj_delete(left);
    lv_obj_delete(right);
    nn_ui_set_tokens(t);

    /* A scrolled list can extend behind its fixed footer. Only the visible portion can be tapped. */
    lv_obj_t * viewport = plain_box(area, lv_pct(100), t->button_height_md);
    lv_obj_set_scrollable(viewport, true);
    lv_obj_t * row = nn_button_create(viewport);
    lv_obj_set_y(row, t->space_md);
    lv_obj_t * footer = nn_button_create(area);
    lv_obj_set_y(footer, t->button_height_md);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERLAP] == 0, "audit: clipped row cannot take a footer tap");
    lv_obj_set_y(footer, t->button_height_md - t->space_sm);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERLAP] == 1, "audit: visible row and footer still collide");
    lv_obj_delete(viewport);
    lv_obj_delete(footer);

    /* A part pushed into the button's padding. */
    lv_obj_t * holder = nn_button_create(area);
    nn_button_set_text(holder, "Settings");
    lv_obj_t * part = plain_box(holder, t->space_md, t->space_md);
    lv_obj_set_floating(part, true);
    lv_obj_set_pos(part, -t->button_padding_x_md, 0);
    audit_area(area);
    check(rule_hits[NN_AUDIT_CONTAINMENT] == 1, "audit: containment fires on a part in the padding");
    lv_obj_delete(holder);

    /* A part's ring (like a toggle's focus ring on its track) reaching past its control. */
    lv_obj_t * control = nn_button_create(area);
    nn_button_set_text(control, "Ring");
    lv_obj_center(control);
    lv_obj_t * ringed = plain_box(control, t->space_md, t->space_md);
    lv_obj_set_style_outline_width(ringed, t->stroke_focus, LV_PART_MAIN);
    lv_obj_set_style_outline_pad(ringed, t->button_height_md, LV_PART_MAIN);
    lv_obj_set_style_outline_opa(ringed, LV_OPA_COVER, LV_PART_MAIN);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERFLOW] == 1 && rule_hits[NN_AUDIT_CONTAINMENT] == 0,
          "audit: overflow fires on a part's ring clipped by its control");
    lv_obj_set_overflow_visible(control, true);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERFLOW] == 1, "audit: overflow fires on a ring past the redraw area of its control");
    lv_obj_set_ext_draw_size(control, 2 * t->button_height_md);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERFLOW] == 0, "audit: a ring inside the redraw area of its control passes");
    lv_obj_delete(control);

    /* A box wider than the frame that clips it. */
    lv_obj_t * frame = plain_box(area, t->button_height_md * 2, t->button_height_md);
    lv_obj_t * wide = plain_box(frame, t->button_height_md * 3, t->space_md);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERFLOW] == 1, "audit: overflow fires on a box wider than its clipping parent");

    /* A ring inset by its width (a list row's) at the edge of the frame that clips it. */
    lv_obj_set_width(wide, t->button_height_md * 2);
    lv_obj_set_style_outline_width(wide, t->stroke_focus, LV_PART_MAIN);
    lv_obj_set_style_outline_pad(wide, -t->stroke_focus, LV_PART_MAIN);
    lv_obj_set_style_outline_opa(wide, LV_OPA_COVER, LV_PART_MAIN);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERFLOW] == 0, "audit: a ring inset by its width stays inside, even at a clipping edge");

    lv_obj_delete(area);
}

static void test_badge_dot(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * badge = nn_badge_create(parent);
    check(lv_obj_is_hidden(badge) && !lv_obj_is_clickable(badge), "badge: empty badge is hidden and noninteractive");
    nn_badge_set_count(badge, NN_BADGE_DEFAULT_MAX + 1, NN_BADGE_DEFAULT_MAX);
    nn_badge_set_tone(badge, NN_BADGE_TONE_CRITICAL);
    lv_obj_update_layout(badge);
    check(strcmp(text_of(badge), "99+") == 0 && lv_obj_get_height(badge) == t->badge_height
          && lv_obj_get_width(badge) >= nn_square_width(t, t->badge_height),
          "badge: capped count and caption-height pill");
    check(lv_color_eq(lv_obj_get_style_bg_color(badge, LV_PART_MAIN), nn_color(t->badge_critical_bg)),
          "badge: critical tone follows tokens");
    nn_badge_set_text(badge, "New");
    check(strcmp(text_of(badge), "New") == 0, "badge: text tags replace counts");
    nn_badge_set_count(badge, 0, NN_BADGE_DEFAULT_MAX);
    check(lv_obj_is_hidden(badge), "badge: zero hides a previously visible badge");
    lv_obj_delete(badge);

    lv_obj_t * row = nn_status_dot_create(parent, NN_STATUS_DOT_LAYOUT_WRAP);
    lv_obj_set_width(row, t->control_height_lg + t->space_xl);
    lv_obj_t * dot = lv_obj_get_child(row, 0);
    lv_obj_t * label = lv_obj_get_child(row, 1);
    nn_status_dot_set_status(row, NN_STATUS_DOT_STATUS_WARNING, "Supply filter needs cleaning");
    lv_obj_update_layout(row);
    check(lv_obj_get_height(label) > t->status_dot_label_line &&
          lv_obj_get_width(dot) == nn_square_width(t, t->status_dot_size),
          "status dot: narrow text wraps and the marker is physically round");
    lv_area_t marker, first_line;
    lv_obj_get_coords(dot, &marker);
    lv_obj_get_coords(label, &first_line);
    check(marker.y1 == first_line.y1 + (t->status_dot_label_line - t->status_dot_size) / 2,
          "status dot: marker centers on the first line when text wraps");
    check(text_color_is(label, t->status_dot_status_warning) && !lv_obj_is_clickable(row),
          "status dot: warning text shares the marker tone and stays noninteractive");
    nn_status_dot_set_status(row, NN_STATUS_DOT_STATUS_OFFLINE, NULL);
    check(strcmp(text_of(label), "Offline") == 0 && text_color_is(label, t->status_dot_label_fg),
          "status dot: an absent label still shows the state in words");
    lv_obj_delete(row);
}

static uint32_t status_id;
static bool nav_reselected;

static void on_indicator(uint32_t id, void * context)
{
    LV_UNUSED(context);
    status_id = id;
    clicks++;
}

static void on_destination(lv_obj_t * rail, uint32_t id, bool reselected, void * context)
{
    LV_UNUSED(rail);
    nav_reselected = reselected;
    on_indicator(id, context);
}

static void print_status_audit(nn_audit_rule_t rule, const char * message, void * context)
{
    LV_UNUSED(context);
    printf("     %s: %s\n", nn_audit_rule_name(rule), message);
}

static void test_status_navigation(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_group_t * old_group = lv_group_get_default();
    lv_group_t * group = lv_group_create();
    lv_group_set_default(group);
    lv_obj_t * bar = nn_status_bar_create(parent);
    nn_status_bar_set_time(bar, "14:30 | Monday, 16 November");
    nn_status_bar_item_t indicators[] = {
        { .id = 1, .icon = LV_SYMBOL_WIFI },
        { .id = 2, .icon = LV_SYMBOL_BELL, .status = NN_STATUS_BAR_STATUS_CRITICAL, .on_tap = on_indicator },
        { .id = 3, .icon = LV_SYMBOL_WARNING, .label = "A deliberately long connection message shown in the status bar",
          .status = NN_STATUS_BAR_STATUS_WARNING },
    };
    nn_status_bar_set_items(bar, indicators, sizeof(indicators) / sizeof(indicators[0]));
    lv_obj_t * items = lv_obj_get_child(bar, 1);
    lv_obj_t * action = lv_obj_get_child(items, 1);
    lv_group_focus_obj(action);
    lv_obj_update_layout(bar);
    check(lv_obj_get_height(action) >= t->hit_area_min && nn_audit(bar, print_status_audit, NULL) == 0,
          "status bar: long indicators and clock fit with full-size targets");
    check(strcmp(text_of(lv_obj_get_child(action, 1)), "Critical") == 0,
          "status bar: a colored status has fallback words");
    clicks = 0;
    tap(action);
    check(clicks == 1 && status_id == 2, "status bar: a tap reports its indicator ID exactly once");

    const nn_status_bar_item_t reordered[] = { indicators[1], indicators[0] };
    lv_group_focus_obj(action);
    nn_status_bar_set_items(bar, reordered, sizeof(reordered) / sizeof(reordered[0]));
    check(lv_obj_get_child(items, 0) == action && lv_group_get_focused(group) == action &&
          lv_obj_get_child_count(items) == 2, "status bar: reorder keeps identity and focus and removes obsolete items");
    indicators[1].disabled = true;
    nn_status_bar_set_items(bar, &indicators[1], 1);
    lv_obj_send_event(action, LV_EVENT_CLICKED, NULL);
    check(clicks == 1 && lv_obj_has_state(lv_obj_get_child(action, 1), LV_STATE_DISABLED),
          "status bar: disabled action dims its content and ignores activation");

    const int32_t bar_height = lv_obj_get_height(bar);
    lv_obj_delete(bar);
    lv_obj_t * rail = nn_nav_rail_create(parent, on_destination, NULL);
    lv_obj_t * home = nn_nav_rail_add(rail, 1, LV_SYMBOL_HOME, "Home");
    lv_obj_t * alarms = nn_nav_rail_add(rail, 2, LV_SYMBOL_BELL, "Alarms");
    nn_nav_rail_add(rail, 3, LV_SYMBOL_LIST, "Devices");
    nn_nav_rail_add(rail, 4, LV_SYMBOL_SETTINGS, "Settings");
    nn_nav_rail_set_current(rail, 1);
    nn_nav_rail_set_badge(rail, 2, NN_BADGE_DEFAULT_MAX + 1, NN_BADGE_TONE_CRITICAL);
    lv_obj_t * pill = lv_obj_get_child(alarms, 0);
    lv_obj_t * badge = lv_obj_get_child(pill, 1);
    lv_obj_update_layout(rail);
    int32_t panel_height = lv_display_get_vertical_resolution(lv_display_get_default());
    check(lv_obj_get_height(rail) + bar_height <= panel_height && audit_area(rail) == 0,
          "navigation rail: four destinations and status bar fit the panel with a capped badge");
    check(strcmp(text_of(badge), "99+") == 0 && lv_obj_has_state(lv_obj_get_child(home, 0), LV_STATE_CHECKED),
          "navigation rail: selected pill state and capped badge reach the composed parts");
    clicks = 0;
    tap(home);
    check(clicks == 1 && status_id == 1 && nav_reselected, "navigation rail: current destination reports reselection");
    tap(alarms);
    check(clicks == 2 && status_id == 2 && !nav_reselected && lv_obj_has_state(home, LV_STATE_CHECKED),
          "navigation rail: another destination reports selection and leaves routing to the owner");
    nn_nav_rail_set_current(rail, 2);
    nn_nav_rail_set_disabled(rail, 1, true);
    nn_nav_rail_set_badge(rail, 2, 0, NN_BADGE_TONE_NEUTRAL);
    lv_obj_send_event(home, LV_EVENT_CLICKED, NULL);
    check(clicks == 2 && lv_obj_has_state(pill, LV_STATE_CHECKED) && lv_obj_is_hidden(badge),
          "navigation rail: selection moves, zero clears the badge and disabled ignores activation");
    lv_obj_t * last = nn_nav_rail_add(rail, 5, LV_SYMBOL_DIRECTORY, "More");
    lv_obj_set_height(rail, panel_height - bar_height);
    lv_obj_update_layout(rail);
    lv_obj_scroll_to_view(last, LV_ANIM_OFF);
    lv_area_t rail_area, last_area;
    lv_obj_get_coords(rail, &rail_area);
    lv_obj_get_coords(last, &last_area);
    check(last_area.y1 >= rail_area.y1 && last_area.y2 <= rail_area.y2,
          "navigation rail: the fifth destination is reachable within the remaining panel height");
    lv_obj_set_height(rail, 200);
    lv_obj_update_layout(rail);
    lv_obj_scroll_to_y(rail, 0, LV_ANIM_OFF);
    lv_obj_get_coords(home, &last_area);
    lv_obj_get_coords(rail, &rail_area);
    const int32_t gap = last_area.y2 + 1 + lv_obj_get_style_pad_row(rail, LV_PART_MAIN) / 2;
    check(lv_obj_get_style_pad_row(rail, LV_PART_MAIN) > 1 && drag_up(rail, (rail_area.x1 + rail_area.x2) / 2, gap) > 40,
          "navigation rail: a drag from between two destinations scrolls");
    lv_obj_delete(rail);
    lv_group_set_default(old_group);
    lv_group_delete(group);
}

static void test_shell_renderer(lv_obj_t * parent)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *owner = lv_obj_get_screen(parent);
    lv_obj_t *frame = lv_obj_create(parent);
    lv_obj_remove_style_all(frame);
    lv_obj_set_size(frame, lv_pct(100), lv_pct(100));
    lv_obj_set_flex_flow(frame, LV_FLEX_FLOW_COLUMN);
    lv_obj_t *bar = lv_obj_create(frame);
    lv_obj_t *rail = lv_obj_create(frame);
    lv_obj_t *banner = lv_obj_create(frame);
    lv_obj_t *history = lv_obj_create(frame);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_width(banner, lv_pct(100));
    nn_alarm_condition_t storage[8];
    nn_app_shell_t shell;
    nn_shell_renderer_t ui;
    nn_app_shell_init(&shell, storage, sizeof(storage) / sizeof(storage[0]));
    const nn_shell_slots_t slots = {
        .owner = owner, .bar_slot = bar, .rail_slot = rail, .banner_slot = banner, .history_slot = history,
    };
    nn_app_shell_bind(&ui, &shell, &slots);
    const nn_shell_event_t info = nn_demo_info(NN_DEMO_TIME);
    nn_app_shell_dispatch(&ui, &info);
    check(nn_toast_is_open() && ui.alarm.toast, "modules: info renders in Toast and history");
    const nn_dialog_config_t confirmation = { .title = "Delete the timer?", .dismiss = "Cancel",
                                              .confirm = "Delete", .destructive = true };
    nn_dialog_create(owner, NULL, &confirmation);
    const nn_shell_event_t critical = nn_demo_temperature(NN_DEMO_TIME);
    nn_app_shell_dispatch(&ui, &critical);
    check(nn_dialog_is_open() && !nn_toast_is_open() && lv_obj_get_child_count(lv_layer_top()) == 1,
          "modules: a critical dialog replaces an unrelated confirmation and removes the live toast");
    nn_app_shell_dispatch(&ui, &info);
    check(!nn_toast_is_open() && shell.center.history_count == 3,
          "modules: info under a critical dialog goes to history only");
    const nn_shell_event_t clear = nn_demo_close(NN_MODEL_ALARM_KIND_CLEAR, "temperature", NN_DEMO_TIME + 60000);
    nn_app_shell_dispatch(&ui, &clear);
    lv_obj_t *panel = lv_obj_get_child(ui.alarm.dialog, 0);
    check(nn_dialog_is_open() && strstr(text_of(lv_obj_get_child(panel, 2)), "Back to normal at 14:31"),
          "modules: a cleared critical alarm is still visible and shows its clear time");
    const char *title = text_of(lv_obj_get_child(lv_obj_get_child(panel, 0), 1));
    check(strcmp(title, "High temperature") == 0, "modules: the dialog renders the condition title");
    ui.vi = true;
    nn_app_shell_render(&ui, NULL);
    panel = lv_obj_get_child(ui.alarm.dialog, 0);
    check(strcmp(text_of(lv_obj_get_child(lv_obj_get_child(panel, 0), 1)), critical.data.alarm.title.vi) == 0 &&
          nn_app_shell_view(&shell).alarms.buzzer, "modules: changing language updates the dialog and preserves its latch");
    lv_obj_t *ack = lv_obj_get_child(lv_obj_get_child(panel, -1), 0);
    wait_ms(t->motion_duration_enter + 20);
    tap(ack);
    check(!nn_dialog_is_open() && !nn_app_shell_view(&shell).alarms.count,
          "modules: a real acknowledge tap removes the cleared alarm and its buzzer request");

    const nn_shell_event_t warning = nn_demo_humidity(NN_DEMO_TIME);
    nn_app_shell_dispatch(&ui, &warning);
    check(ui.alarm.banner != NULL && lv_obj_get_child_count(ui.rail) == NN_SHELL_DESTINATIONS,
          "modules: a warning populates Banner and the four-destination shell");
    lv_obj_t *bar_alarm = lv_obj_get_child(lv_obj_get_child(ui.bar, 1), 0);
    lv_obj_send_event(bar_alarm, LV_EVENT_CLICKED, NULL);
    check(shell.screen == NN_SHELL_ALARMS, "modules: the StatusBar alarm count opens Alarms");
    const nn_shell_event_t offline[] = { nn_demo_link(false, NN_DEMO_TIME), nn_demo_tick(NN_DEMO_TIME + NN_CONNECTION_OFFLINE_MS) };
    nn_app_shell_replay(&ui, offline, sizeof(offline) / sizeof(offline[0]));
    lv_obj_t *settings = lv_obj_get_child(ui.rail, NN_SHELL_SETTINGS);
    check(!lv_obj_has_state(settings, LV_STATE_DISABLED) && shell.connection.phase == NN_CONNECTION_OFFLINE &&
          shell.screen == NN_SHELL_ALARMS && ui.alarm.banner && !nn_toast_is_open(),
          "modules: replay preserves navigation and restores the offline warning without old toasts");
    lv_obj_send_event(settings, LV_EVENT_CLICKED, NULL);
    check(shell.screen == NN_SHELL_SETTINGS, "modules: NavRail stays usable while devices are locked");
    lv_obj_delete(frame);
}

static void test_banner(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    const nn_banner_config_t config = {
        .status = NN_BANNER_STATUS_WARNING, .title = "Warning: the supply filter needs attention",
        .meta = "14:30", .action = "Details", .on_action = on_click,
    };
    lv_obj_t * banner = nn_banner_create(parent, &config);
    check(lv_obj_get_style_opa(banner, LV_PART_MAIN) == LV_OPA_TRANSP, "banner: enter starts transparent");
    wait_ms(t->motion_duration_enter + 20);
    lv_obj_t * content = lv_obj_get_child(banner, 0);
    lv_obj_t * title = lv_obj_get_child(content, 1);
    lv_obj_t * action = lv_obj_get_child(content, -1);
    lv_obj_t * icon = lv_obj_get_child(content, 0);
    check(lv_obj_get_height(banner) == t->banner_min_height && nn_button_get_size(action) == NN_BUTTON_SIZE_SM &&
          nn_button_get_variant(action) == NN_BUTTON_VARIANT_GHOST && audit_area(banner) == 0,
          "banner: minimum row and ghost action fit the panel");
    clicks = 0;
    tap(title);
    check(clicks == 0, "banner: message is not an action");
    tap(action);
    check(clicks == 1, "banner: only its button reports the action");
    lv_obj_set_width(banner, lv_pct(55));
    lv_label_set_text(title, "Warning: inspect the equipment before the next run. Contact the operator if the warning persists.");
    lv_obj_update_layout(banner);
    check(lv_obj_get_height(title) > t->banner_title_line && lv_obj_get_height(banner) > t->banner_min_height &&
          audit_area(banner) == 0, "banner: narrow messages wrap and grow the row without clipping");
    lv_label_set_text(title, u8"C\u1EA3nh b\u00E1o: Ki\u1EC3m tra b\u1ED9 l\u1ECDc tr\u01B0\u1EDBc khi ch\u1EA1y l\u1EA1i thi\u1EBFt b\u1ECB.");
    lv_obj_update_layout(banner);
    check(audit_area(banner) == 0, "banner: Vietnamese copy fits a narrow row");
    nn_banner_set_status(banner, NN_BANNER_STATUS_CRITICAL, NULL);
    check(text_color_is(icon, t->banner_status_critical) &&
          lv_color_eq(lv_obj_get_style_bg_color(banner, LV_PART_MAIN), nn_color(t->banner_bg)),
          "banner: status changes the icon but keeps the neutral surface");
    lv_obj_delete(banner);
}

static void test_toast(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * screen = lv_obj_get_screen(parent);
    lv_obj_t * action = nn_button_create(parent);
    nn_button_set_text(action, "Run action");
    lv_obj_align(action, LV_ALIGN_BOTTOM_MID, 0, -t->toast_margin);
    lv_obj_add_event_cb(action, on_click, LV_EVENT_CLICKED, NULL);
    const nn_toast_config_t sticky = {
        .status = NN_TOAST_STATUS_ERROR, .icon = LV_SYMBOL_WARNING, .text = "Error: action failed", .duration = 0,
    };
    lv_obj_t * toast = nn_toast_show(screen, &sticky);
    wait_ms(t->motion_duration_enter + 20);
    check(nn_toast_is_open() && lv_obj_get_parent(toast) == lv_layer_top() &&
          lv_obj_get_width(toast) <= t->toast_max_width && audit_area(lv_layer_top()) == 0,
          "toast: live top-layer surface fits over the bottom edge");
    lv_area_t under, over;
    lv_obj_get_coords(action, &under);
    lv_obj_get_coords(toast, &over);
    clicks = 0;
    const int32_t y = LV_MAX(under.y1, over.y1) + 1;
    tap_at((under.x1 + under.x2) / 2, y);
    check(y <= under.y2 && y <= over.y2 && clicks == 1 && nn_toast_is_open(),
          "toast: tapping through the message triggers the underlying action");
    nn_toast_dismiss();
    nn_toast_dismiss();
    check(!nn_toast_is_open() && lv_obj_get_child_count(lv_layer_top()) == 1, "toast: explicit dismissal starts one exit fade");
    /* Animation completion runs on LVGL refresh ticks, whose phase differs after the module scenarios. */
    wait_ms(t->motion_duration_exit + 2 * LV_DEF_REFR_PERIOD);
    check(lv_obj_get_child_count(lv_layer_top()) == 0, "toast: explicit dismissal removes the surface after its exit fade");

    nn_toast_config_t timed = { .status = NN_TOAST_STATUS_INFO, .text = "Info: changes saved",
                                .duration = NN_TOAST_DEFAULT_DURATION };
    nn_toast_show(screen, &timed);
    wait_ms(t->toast_duration - 20);
    check(nn_toast_is_open(), "toast: remains open until the default dwell time");
    wait_ms(30);
    check(!nn_toast_is_open() && lv_obj_get_child_count(lv_layer_top()) == 1, "toast: auto-hide starts the exit fade at the deadline");
    wait_ms(t->motion_duration_exit + 2 * LV_DEF_REFR_PERIOD);
    check(lv_obj_get_child_count(lv_layer_top()) == 0, "toast: timed dismissal removes the top-layer surface");

    timed.duration = t->motion_duration_enter;
    nn_toast_show(screen, &timed);
    wait_ms(50);
    lv_obj_t * replacement = nn_toast_show(screen, &sticky);
    wait_ms(t->motion_duration_enter + t->motion_duration_exit + 20);
    check(nn_toast_is_open() && lv_obj_get_child_count(lv_layer_top()) == 1 &&
          strcmp(text_of(lv_obj_get_child(replacement, 1)), sticky.text) == 0,
          "toast: the previous timer cannot close a replacement");
    nn_toast_config_t localized = sticky;
    localized.text = u8"L\u1ED7i: Kh\u00F4ng th\u1EC3 k\u1EBFt n\u1ED1i v\u1EDBi thi\u1EBFt b\u1ECB. Vui l\u00F2ng ki\u1EC3m tra k\u1EBFt n\u1ED1i tr\u01B0\u1EDBc khi th\u1EED l\u1EA1i.";
    nn_toast_show(screen, &localized);
    wait_ms(t->motion_duration_enter + 20);
    check(audit_area(lv_layer_top()) == 0, "toast: Vietnamese copy wraps inside the top layer");
    lv_obj_t * other = lv_obj_create(NULL);
    lv_screen_load(other);
    check(!nn_toast_is_open(), "toast: unloading its screen clears the overlay");
    lv_screen_load(screen);
    lv_obj_delete(other);
    lv_obj_delete(action);
}

static void read_keypad(lv_indev_t * indev, lv_indev_data_t * data)
{
    LV_UNUSED(indev);
    data->state = LV_INDEV_STATE_RELEASED;
}

static void dialog_done(nn_dialog_result_t result, void * context)
{
    unsigned * results = context;
    results[result]++;
}

static void test_dialog(lv_obj_t * parent)
{
    const nn_tokens_t * t = nn_ui_tokens();
    lv_obj_t * screen = lv_obj_get_screen(parent);
    lv_group_t * old_default = lv_group_get_default();
    lv_group_t * base = lv_group_create();
    lv_group_set_default(base);
    lv_indev_t * keypad = lv_indev_create();
    lv_indev_set_type(keypad, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(keypad, read_keypad);
    lv_indev_set_group(keypad, base);
    lv_obj_t * opener = nn_button_create(parent);
    nn_button_set_text(opener, "Open dialog");
    lv_obj_align(opener, LV_ALIGN_BOTTOM_LEFT, t->space_lg, -t->space_lg);
    lv_obj_add_event_cb(opener, on_click, LV_EVENT_CLICKED, NULL);
    lv_group_focus_obj(opener);
    unsigned results[] = { 0, 0 };
    nn_dialog_config_t config = {
        .status = NN_DIALOG_STATUS_WARNING, .icon = LV_SYMBOL_WARNING, .title = "Warning: delete the schedule?",
        .body = "This removes the next start and stop times.", .dismiss = "Cancel", .confirm = "Delete",
        .destructive = true, .on_done = dialog_done, .context = results,
    };
    lv_obj_t * dialog = nn_dialog_create(screen, opener, &config);
    wait_ms(t->motion_duration_enter + 20);
    lv_obj_t * panel = lv_obj_get_child(dialog, 0);
    lv_obj_t * actions = lv_obj_get_child(panel, -1);
    lv_obj_t * cancel = lv_obj_get_child(actions, 0);
    lv_obj_t * confirm = lv_obj_get_child(actions, 1);
    check(lv_obj_get_parent(dialog) == lv_layer_top() && lv_obj_get_style_bg_opa(dialog, LV_PART_MAIN) == t->dialog_scrim_opacity &&
          lv_obj_get_style_opa_layered(dialog, LV_PART_MAIN) == LV_OPA_COVER && audit_area(lv_layer_top()) == 0,
          "dialog: modal scrim and panel fit the top layer without a layered fade");
    check(lv_indev_get_group(keypad) != base && lv_group_get_focused(lv_indev_get_group(keypad)) == cancel &&
          nn_button_get_variant(confirm) == NN_BUTTON_VARIANT_DANGER, "dialog: destructive confirmation focuses the safe action first");
    lv_group_t * modal = lv_indev_get_group(keypad);
    lv_group_focus_next(modal);
    const bool reaches_confirm = lv_group_get_focused(modal) == confirm;
    lv_group_focus_next(modal);
    check(reaches_confirm && lv_group_get_focused(modal) == cancel,
          "dialog: focus navigation stays inside the modal and wraps to Cancel");
    check(nn_dialog_create(screen, opener, &config) == NULL, "dialog: a second modal cannot open over the first");
    clicks = 0;
    tap(opener);
    check(clicks == 0 && nn_dialog_is_open() && results[NN_DIALOG_RESULT_CONFIRMED] == 0,
          "dialog: a scrim tap neither dismisses nor reaches the underlying control");
    send_key(confirm, LV_KEY_ESC);
    check(!nn_dialog_is_open() && results[NN_DIALOG_RESULT_DISMISSED] == 1 && !results[NN_DIALOG_RESULT_CONFIRMED] &&
          lv_indev_get_group(keypad) == base && lv_group_get_focused(base) == opener,
          "dialog: Escape chooses Cancel and returns focus to the opener");

    dialog = nn_dialog_create(screen, opener, &config);
    wait_ms(t->motion_duration_enter + 20);
    actions = lv_obj_get_child(lv_obj_get_child(dialog, 0), -1);
    tap(lv_obj_get_child(actions, 1));
    check(!nn_dialog_is_open() && results[NN_DIALOG_RESULT_CONFIRMED] == 1 &&
          lv_group_get_focused(base) == opener, "dialog: only an explicit destructive action confirms");

    config.dismiss = NULL;
    check(nn_dialog_create(screen, opener, &config) == NULL, "dialog: destructive confirmation needs a safe alternative");
    config.destructive = false;
    config.status = NN_DIALOG_STATUS_CRITICAL;
    config.title = "Critical: high temperature";
    config.confirm = "Acknowledge";
    dialog = nn_dialog_create(screen, opener, &config);
    wait_ms(t->motion_duration_enter + 20);
    lv_obj_t * acknowledge = lv_group_get_focused(lv_indev_get_group(keypad));
    send_key(acknowledge, LV_KEY_ESC);
    check(nn_dialog_is_open() && results[NN_DIALOG_RESULT_DISMISSED] == 1,
          "dialog: a critical acknowledgment stays open on Escape");
    tap(acknowledge);
    check(!nn_dialog_is_open() && results[NN_DIALOG_RESULT_CONFIRMED] == 2,
          "dialog: a critical alarm closes on acknowledgment");

    char body[1600] = "";
    while(strlen(body) + 60 < sizeof(body)) strcat(body, "Check the devices in the server room. ");
    const char * short_body = config.body;
    config.body = body;
    dialog = nn_dialog_create(screen, opener, &config);
    wait_ms(t->motion_duration_enter + 20);
    lv_area_t panel_area;
    lv_obj_t * tall = lv_obj_get_child(dialog, 0);
    lv_obj_scroll_to_y(tall, 0, LV_ANIM_OFF);
    lv_obj_get_coords(tall, &panel_area);
    check(drag_up(tall, (panel_area.x1 + panel_area.x2) / 2, (panel_area.y1 + panel_area.y2) / 2) > 40 && nn_dialog_is_open(),
          "dialog: a drag on a long text scrolls it");
    nn_dialog_close(dialog);
    config.body = short_body;

    config.title = u8"Nghi\u00EAm tr\u1ECDng: Nhi\u1EC7t \u0111\u1ED9 qu\u00E1 cao";
    config.body = u8"Ki\u1EC3m tra thi\u1EBFt b\u1ECB trong ph\u00F2ng h\u1ECDp v\u00E0 x\u00E1c nh\u1EADn c\u1EA3nh b\u00E1o.";
    config.confirm = u8"X\u00E1c nh\u1EADn";
    dialog = nn_dialog_create(screen, opener, &config);
    wait_ms(t->motion_duration_enter + 20);
    check(audit_area(lv_layer_top()) == 0, "dialog: Vietnamese title, body and action fit inside the modal");
    lv_obj_delete(opener);
    nn_dialog_close(dialog);
    check(!nn_dialog_is_open() && lv_indev_get_group(keypad) == base,
          "dialog: closing restores the input group after its opener was deleted");
    nn_dialog_create(screen, NULL, &config);
    lv_obj_t * other = lv_obj_create(NULL);
    lv_screen_load(other);
    check(!nn_dialog_is_open() && results[NN_DIALOG_RESULT_CONFIRMED] == 2 && lv_indev_get_group(keypad) == base,
          "dialog: unloading the owner cancels the modal");
    lv_screen_load(screen);
    lv_obj_delete(other);
    lv_indev_delete(keypad);
    lv_group_set_default(old_default);
    lv_group_delete(base);
}

#include "nn_progress.h"
#include "nn_spinner.h"
#include "nn_qr_code.h"
#include "nn_empty_state.h"
#include "nn_segmented.h"
#include "nn_bubble.h"

static void test_chat_parts(lv_obj_t *parent)
{
    lv_obj_clean(parent);
    lv_obj_t *group = nn_segmented_create(parent, NN_SEGMENTED_WIDTH_FILL);
    lv_obj_t *one = nn_segmented_add(group, "One", NULL);
    lv_obj_t *two = nn_segmented_add(group, "Two", LV_SYMBOL_OK);
    nn_segmented_select(group, 1, true);
    check(lv_obj_has_state(two, LV_STATE_CHECKED) && !lv_obj_is_hidden(lv_obj_get_child(two, 0)),
          "Segmented pending shows desired and spinner");
    nn_segmented_select(group, 0, false);
    check(lv_obj_has_state(one, LV_STATE_CHECKED) && lv_obj_is_hidden(lv_obj_get_child(two, 0)),
          "Segmented rollback clears spinner");
    lv_obj_t *o = nn_bubble_create(parent, "You", NULL);
    lv_obj_t *body = lv_obj_get_child(o, 1);
    check(lv_obj_is_hidden(body) && !*lv_label_get_text(body), "Bubble hides a NULL body on creation");
    nn_bubble_set_message(o, "You", "A");
    check(!lv_obj_is_hidden(body), "Bubble reveals the first partial after a NULL body");
    nn_bubble_set_message(o, "You", "Final");
    check(lv_obj_get_child_count(o)==2 && !strcmp(lv_label_get_text(lv_obj_get_child(o,1)), "Final"), "Bubble replaces partial");
    nn_bubble_set_message(o, NULL, NULL);
    check(lv_obj_is_hidden(body) && !*lv_label_get_text(body) && !*lv_label_get_text(lv_obj_get_child(o, 0)),
          "Bubble clears previous speaker and body on NULL update");
    o = nn_progress_create(parent, "Save", -1, NULL, false);
    nn_progress_set(o, 150, "Error", true);
    lv_obj_t *bar = lv_obj_get_child(o,1);
    check(lv_bar_get_value(bar)==lv_bar_get_max_value(bar) && lv_obj_has_state(bar,LV_STATE_USER_1),
          "Progress stops and clamps on error");
    o = nn_empty_state_create(parent, NN_EMPTY_STATE_LOADING, NULL, "Loading", NULL, "Retry", NULL, NULL);
    check(lv_obj_get_child_count(o)==2, "EmptyState loading omits action");
    o = nn_spinner_create_sized(parent, NN_SPINNER_SIZE_LG);
    nn_spinner_set_spinning(o, false);
    check(lv_obj_is_hidden(o), "Spinner stops");
    check(!nn_qr_code_create(parent, "", NULL,NULL,NN_QR_CODE_READY,NULL,NULL,NULL), "QrCode rejects missing payload");
    o = nn_qr_code_create(parent, "test", "Expired", "secret", NN_QR_CODE_EXPIRED, "New code", NULL,NULL);
    check(o && lv_obj_get_child_count(lv_obj_get_child(o,1))==1 && nn_button_is(lv_obj_get_child(o,2)),
          "QrCode expired omits manual code and shows refresh");
    lv_obj_clean(parent);
}

int main(void)
{
    lv_init();
    lv_tick_set_cb(tick);

    lv_display_t * display = lv_display_create(1024, 600);
    static uint32_t buffer[1024 * 40 / 2]; /* 40 RGB565 lines; uint32_t keeps LVGL's 4-byte alignment */
    lv_display_set_buffers(display, buffer, NULL, sizeof(buffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush_cb);

    lv_indev_t * pointer = lv_indev_create();
    lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(pointer, read_cb);

    nn_ui_init(&nn_tokens_dark_7in);

    /* A clickable parent, like a card: taps that leak through a widget would show up here. */
    lv_obj_t * parent = lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(parent);
    lv_obj_set_size(parent, lv_pct(80), lv_pct(80));
    lv_obj_center(parent);
    lv_obj_set_clickable(parent, true);
    lv_obj_add_event_cb(parent, on_parent_click, LV_EVENT_CLICKED, NULL);

    test_runtime();
    test_button(parent);
    test_toggle(parent);
    test_slider(parent);
    test_setpoint(parent);
    test_list(parent);
    test_device_card(parent);
    test_audit(lv_screen_active());
    lv_obj_set_size(parent, lv_pct(100), lv_pct(100));
    test_badge_dot(parent);
    test_status_navigation(parent);
    test_banner(parent);
    test_toast(parent);
    test_dialog(parent);
    test_shell_renderer(parent);
    test_chat_parts(parent);
    lv_display_set_resolution(display, 800, 480);
    nn_ui_set_tokens(&nn_tokens_light_4in3);
    lv_obj_update_layout(parent);
    test_badge_dot(parent);
    test_status_navigation(parent);
    test_banner(parent);
    test_toast(parent);
    test_dialog(parent);
    test_shell_renderer(parent);
    test_chat_parts(parent);

    printf("%s %d checks, %d failed\n", failures ? "FAIL" : "ok  ", checks, failures);
    return failures ? 1 : 0;
}
