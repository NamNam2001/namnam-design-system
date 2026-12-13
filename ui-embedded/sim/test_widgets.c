/**
 * Behaviour tests for the LVGL widgets: what a screenshot cannot show (PLAYBOOK §16.17).
 * Headless, with simulated time and a scripted finger on the 1024x600 panel. Prints one line per check;
 * exits non-zero on any failure. Run by `npm run sim` before the renders.
 */
#include <stdio.h>
#include <string.h>

#include "lvgl.h"
#include "nn_audit.h"
#include "nn_button.h"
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
    plain_box(frame, t->button_height_md * 3, t->space_md);
    audit_area(area);
    check(rule_hits[NN_AUDIT_OVERFLOW] == 1, "audit: overflow fires on a box wider than its clipping parent");

    lv_obj_delete(area);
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

    test_button(parent);
    test_toggle(parent);
    test_audit(lv_screen_active());

    printf("%s %d checks, %d failed\n", failures ? "FAIL" : "ok  ", checks, failures);
    return failures ? 1 : 0;
}
