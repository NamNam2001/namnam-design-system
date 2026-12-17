/**
 * @file nn_audit.c
 * Geometry audit of a rendered LVGL tree (see nn_audit.h). Public LVGL API only.
 */
#include "nn_audit.h"

#define MAX_CONTROLS 256
#define TEXT_BYTES 24

typedef struct {
    nn_audit_report_t report;
    void * user_data;
    const nn_tokens_t * tokens;
    uint32_t problems;
    lv_obj_t * controls[MAX_CONTROLS];
    uint32_t control_count;
    uint32_t unlisted; /* controls past MAX_CONTROLS: checked, but not for overlap */
} audit_t;

static const char * const rule_names[NN_AUDIT_RULE_COUNT] = { "hit-area", "overlap", "containment", "overflow" };

const char * nn_audit_rule_name(nn_audit_rule_t rule)
{
    return rule < NN_AUDIT_RULE_COUNT ? rule_names[rule] : "?";
}

/* ---------------------------------------------------------------- areas (LVGL coordinates are inclusive) */

static int32_t width_of(const lv_area_t * a)
{
    return a->x2 - a->x1 + 1;
}

static int32_t height_of(const lv_area_t * a)
{
    return a->y2 - a->y1 + 1;
}

static bool intersects(const lv_area_t * a, const lv_area_t * b)
{
    return a->x1 <= b->x2 && b->x1 <= a->x2 && a->y1 <= b->y2 && b->y1 <= a->y2;
}

/** How far `inner` reaches past `outer` on its worst side, in px; 0 or less means inside. */
static int32_t overshoot(const lv_area_t * inner, const lv_area_t * outer)
{
    int32_t over = outer->x1 - inner->x1;
    over = LV_MAX(over, inner->x2 - outer->x2);
    over = LV_MAX(over, outer->y1 - inner->y1);
    return LV_MAX(over, inner->y2 - outer->y2);
}

/**
 * The area an object paints: its box, plus its focus ring when one is drawn in the current state. LVGL draws the
 * ring outward from the box grown by the outline pad, so it reaches ring + pad past the box: nothing for a ring
 * inset by its width (pad = -width, the web's outline-offset: -width).
 */
static void painted_area(const lv_obj_t * obj, lv_area_t * area)
{
    lv_obj_get_coords(obj, area);
    int32_t ring = lv_obj_get_style_outline_width(obj, LV_PART_MAIN);
    if(ring <= 0 || lv_obj_get_style_outline_opa(obj, LV_PART_MAIN) == LV_OPA_TRANSP) return;
    int32_t grow = LV_MAX(0, ring + lv_obj_get_style_outline_pad(obj, LV_PART_MAIN));
    area->x1 -= grow;
    area->y1 -= grow;
    area->x2 += grow;
    area->y2 += grow;
}

/* ---------------------------------------------------------------- objects */

static bool is_control(const lv_obj_t * obj)
{
    static const lv_obj_class_t * const classes[] = {
#if LV_USE_BUTTON
        &lv_button_class,
#endif
#if LV_USE_SWITCH
        &lv_switch_class,
#endif
#if LV_USE_SLIDER
        &lv_slider_class,
#endif
#if LV_USE_CHECKBOX
        &lv_checkbox_class,
#endif
#if LV_USE_DROPDOWN
        &lv_dropdown_class,
#endif
#if LV_USE_ROLLER
        &lv_roller_class,
#endif
#if LV_USE_TEXTAREA
        &lv_textarea_class,
#endif
#if LV_USE_BUTTONMATRIX
        &lv_buttonmatrix_class,
#endif
        NULL,
    };
    for(size_t i = 0; classes[i] != NULL; i++) {
        if(lv_obj_has_class(obj, classes[i])) return true;
    }
#if LV_USE_ARC
    if(lv_obj_has_class(obj, &lv_arc_class)) return lv_obj_is_clickable(obj); /* a knob, not a spinner */
#endif
    return false;
}

static const char * kind_of(const lv_obj_t * obj)
{
#if LV_USE_BUTTON
    if(lv_obj_has_class(obj, &lv_button_class)) return "button";
#endif
#if LV_USE_LABEL
    if(lv_obj_has_class(obj, &lv_label_class)) return "label";
#endif
#if LV_USE_SWITCH
    if(lv_obj_has_class(obj, &lv_switch_class)) return "switch";
#endif
#if LV_USE_SLIDER
    if(lv_obj_has_class(obj, &lv_slider_class)) return "slider";
#endif
#if LV_USE_ARC
    if(lv_obj_has_class(obj, &lv_arc_class)) return "arc";
#endif
    return "object";
}

/** True for text that starts with a private-use code point: an icon glyph, not words. */
static bool is_icon_glyph(const char * text)
{
    const unsigned char * s = (const unsigned char *)text;
    if((s[0] & 0xF0) != 0xE0 || s[1] == 0 || s[2] == 0) return false;
    uint32_t cp = ((uint32_t)(s[0] & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) | (uint32_t)(s[2] & 0x3F);
    return cp >= 0xE000 && cp <= 0xF8FF;
}

/** The words of the first label at or below obj (icon glyphs skipped), or NULL. */
static const char * text_of(const lv_obj_t * obj)
{
#if LV_USE_LABEL
    if(lv_obj_has_class(obj, &lv_label_class)) {
        const char * text = lv_label_get_text(obj);
        return text != NULL && text[0] != '\0' && !is_icon_glyph(text) ? text : NULL;
    }
    uint32_t count = lv_obj_get_child_count(obj);
    for(uint32_t i = 0; i < count; i++) {
        const char * text = text_of(lv_obj_get_child(obj, (int32_t)i));
        if(text != NULL) return text;
    }
#else
    LV_UNUSED(obj);
#endif
    return NULL;
}

/** "button \"Turn on\" at 24,456": what a person can find on the screen. Copies whole UTF-8 characters only. */
static void describe(const lv_obj_t * obj, char * out, size_t size)
{
    char text[TEXT_BYTES + 4] = "";
    const char * source = text_of(obj);
    if(source != NULL) {
        size_t n = 0;
        while(source[n] != '\0' && n < TEXT_BYTES) n++;
        while(n > 0 && ((unsigned char)source[n] & 0xC0) == 0x80) n--; /* do not cut a character in half */
        lv_memcpy(text, source, n);
        text[n] = '\0';
        if(source[n] != '\0') lv_strcpy(text + n, "...");
    }
    lv_area_t box;
    lv_obj_get_coords(obj, &box);
    if(text[0] != '\0') lv_snprintf(out, size, "%s \"%s\" at %d,%d", kind_of(obj), text, (int)box.x1, (int)box.y1);
    else lv_snprintf(out, size, "%s at %d,%d", kind_of(obj), (int)box.x1, (int)box.y1);
}

static void problem(audit_t * audit, nn_audit_rule_t rule, const char * message)
{
    audit->problems++;
    if(audit->report != NULL) audit->report(rule, message, audit->user_data);
}

static bool is_ancestor(const lv_obj_t * ancestor, const lv_obj_t * obj)
{
    for(const lv_obj_t * p = lv_obj_get_parent(obj); p != NULL; p = lv_obj_get_parent(p)) {
        if(p == ancestor) return true;
    }
    return false;
}

/* ---------------------------------------------------------------- rules */

static void check_hit_area(audit_t * audit, lv_obj_t * control)
{
    lv_area_t touch;
    lv_obj_get_click_area(control, &touch);
    int32_t min = audit->tokens->hit_area_min;
    if(width_of(&touch) >= min && height_of(&touch) >= min) return;
    char who[96];
    char message[192];
    describe(control, who, sizeof(who));
    lv_snprintf(message, sizeof(message), "%s: touch area %dx%d is below hit-area.min %d", who, (int)width_of(&touch),
                (int)height_of(&touch), (int)min);
    problem(audit, NN_AUDIT_HIT_AREA, message);
}

/** The extra area around `obj` that LVGL redraws (shadow, outline, overflowing children), asked the way LVGL asks. */
static int32_t redraw_margin(lv_obj_t * obj)
{
    int32_t size = 0;
    lv_obj_send_event(obj, LV_EVENT_REFR_EXT_DRAW_SIZE, &size);
    return size;
}

/**
 * Every ancestor limits where `obj` can paint, up to the first one that scrolls (content past a scrolling box can
 * be scrolled into view): one that clips draws nothing past its box; one that shows overflow still redraws only its
 * box plus its redraw margin, so pixels past that go stale when they change (a focus ring that never goes away).
 */
static void check_overflow(audit_t * audit, lv_obj_t * obj)
{
    lv_area_t box;
    painted_area(obj, &box);
    if(width_of(&box) <= 0 || height_of(&box) <= 0) return;
    for(lv_obj_t * p = lv_obj_get_parent(obj); p != NULL; p = lv_obj_get_parent(p)) {
        if(lv_obj_is_scrollable(p)) return;
        bool shows_overflow = lv_obj_is_overflow_visible(p);
        lv_area_t limit;
        lv_obj_get_coords(p, &limit);
        if(shows_overflow) {
            int32_t margin = redraw_margin(p);
            limit.x1 -= margin;
            limit.y1 -= margin;
            limit.x2 += margin;
            limit.y2 += margin;
        }
        int32_t over = overshoot(&box, &limit);
        if(over <= 0) continue;
        char who[96];
        char owner[96];
        char message[224];
        describe(obj, who, sizeof(who));
        describe(p, owner, sizeof(owner));
        if(shows_overflow) {
            lv_snprintf(message, sizeof(message), "%s extends %d px past the redraw area of %s (LV_EVENT_REFR_EXT_DRAW_SIZE)",
                        who, (int)over, owner);
        }
        else {
            lv_snprintf(message, sizeof(message), "%s extends %d px past %s, which clips it", who, (int)over, owner);
        }
        problem(audit, NN_AUDIT_OVERFLOW, message);
        return;
    }
}

/**
 * Every visible part below `obj` stays inside the control's content box (its focus ring may not: rings sit outside
 * by design), and nothing it paints, ring included, is clipped or left out of a redraw.
 */
static void check_parts(audit_t * audit, const lv_obj_t * control, const lv_obj_t * obj, const lv_area_t * content)
{
    uint32_t count = lv_obj_get_child_count(obj);
    for(uint32_t i = 0; i < count; i++) {
        lv_obj_t * part = lv_obj_get_child(obj, (int32_t)i);
        if(lv_obj_is_hidden(part)) continue;
        lv_area_t box;
        lv_obj_get_coords(part, &box);
#if LV_USE_TEXTAREA
        /* A one-line textarea scrolls its internal label horizontally. Its viewport
         * clips the label, while the vertical line box must still fit in full. */
        if(lv_obj_has_class(control, &lv_textarea_class) && lv_textarea_get_one_line(control) &&
           part == lv_textarea_get_label(control) && lv_obj_is_scrollable(control) &&
           !lv_obj_is_overflow_visible(control) && width_of(&box) > width_of(content)) {
            box.x1 = LV_MAX(box.x1, content->x1);
            box.x2 = LV_MIN(box.x2, content->x2);
        }
#endif
        int32_t over = overshoot(&box, content);
        if(width_of(&box) > 0 && height_of(&box) > 0 && over > 0) {
            char who[96];
            char owner[96];
            char message[224];
            describe(part, who, sizeof(who));
            describe(control, owner, sizeof(owner));
            lv_snprintf(message, sizeof(message), "%s overflows the content box of %s by %d px", who, owner, (int)over);
            problem(audit, NN_AUDIT_CONTAINMENT, message);
        }
        check_overflow(audit, part);
        check_parts(audit, control, part, content);
    }
}

static lv_obj_tree_walk_res_t visit(lv_obj_t * obj, void * user_data)
{
    audit_t * audit = user_data;
    if(lv_obj_is_hidden(obj)) return LV_OBJ_TREE_WALK_SKIP_CHILDREN;
    check_overflow(audit, obj);
    if(!is_control(obj)) return LV_OBJ_TREE_WALK_NEXT;

    check_hit_area(audit, obj);
    lv_area_t content;
    lv_obj_get_content_coords(obj, &content);
    check_parts(audit, obj, obj, &content);
    if(audit->control_count < MAX_CONTROLS) audit->controls[audit->control_count++] = obj;
    else audit->unlisted++;
    return LV_OBJ_TREE_WALK_SKIP_CHILDREN; /* a control's parts are covered by containment */
}

/* A row cannot receive a tap outside a clipping scrollport. Keep full target
 * dimensions for the minimum-size rule and clip only for overlap comparisons. */
static bool reachable_area(lv_obj_t * obj, lv_area_t * touch)
{
    lv_obj_get_click_area(obj, touch);
    for(lv_obj_t * p = lv_obj_get_parent(obj); p != NULL; p = lv_obj_get_parent(p)) {
        if(!lv_obj_is_scrollable(p) || lv_obj_is_overflow_visible(p)) continue;
        lv_area_t viewport;
        lv_obj_get_coords(p, &viewport);
        if(!intersects(touch, &viewport)) return false;
        touch->x1 = LV_MAX(touch->x1, viewport.x1);
        touch->x2 = LV_MIN(touch->x2, viewport.x2);
        touch->y1 = LV_MAX(touch->y1, viewport.y1);
        touch->y2 = LV_MIN(touch->y2, viewport.y2);
    }
    return true;
}

static void check_overlaps(audit_t * audit)
{
    for(uint32_t i = 0; i < audit->control_count; i++) {
        for(uint32_t j = i + 1; j < audit->control_count; j++) {
            lv_obj_t * a = audit->controls[i];
            lv_obj_t * b = audit->controls[j];
            if(is_ancestor(a, b) || is_ancestor(b, a)) continue;
            lv_area_t touch_a;
            lv_area_t touch_b;
            if(!reachable_area(a, &touch_a) || !reachable_area(b, &touch_b)) continue;
            if(!intersects(&touch_a, &touch_b)) continue;
            char first[96];
            char second[96];
            char message[224];
            describe(a, first, sizeof(first));
            describe(b, second, sizeof(second));
            lv_snprintf(message, sizeof(message), "touch areas of %s and %s overlap", first, second);
            problem(audit, NN_AUDIT_OVERLAP, message);
        }
    }
}

uint32_t nn_audit(lv_obj_t * root, nn_audit_report_t report, void * user_data)
{
    LV_ASSERT_NULL(root);
    static audit_t audit; /* the control list is too big for small task stacks */
    lv_memzero(&audit, sizeof(audit));
    audit.report = report;
    audit.user_data = user_data;
    audit.tokens = nn_ui_tokens();
    LV_ASSERT_MSG(audit.tokens != NULL, "nn_audit: call nn_ui_init() first");

    lv_obj_update_layout(root);
    lv_obj_tree_walk(root, visit, &audit);
    check_overlaps(&audit);
    if(audit.unlisted > 0) {
        LV_LOG_WARN("nn_audit: %d controls past the first %d were not checked for overlap", (int)audit.unlisted, MAX_CONTROLS);
    }
    return audit.problems;
}
