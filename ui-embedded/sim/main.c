/**
 * NamNam PC simulator (PLAYBOOK §14). Renders the embedded specimens with the real widget code and LVGL.
 *
 *   nn_sim [--out DIR]   headless: one PNG per specimen x theme, e.g. DIR/button-dark.png (default DIR: out),
 *                        DIR/fonts.json: every font face the code asked for (PLAYBOOK §13.1), and
 *                        DIR/parity-<theme>.json|png: Button cases measured for tools/sim/parity.mjs (web parity)
 *   nn_sim --window      Windows: interactive window (mouse = touch, Tab = keypad focus); close it to quit
 *
 * Headless renders are deterministic: time is simulated, so transitions finish and spinners stop at the
 * same angle on every run and every machine.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#include "lvgl.h"
#include "nn_audit.h"
#include "nn_button.h"
#include "nn_specimen.h"
#include "nn_ui.h"
#include "sim_png.h"

/* The target panel (PLAYBOOK §13). */
#define PANEL_WIDTH 1024
#define PANEL_HEIGHT 600
#define PANEL_NAME "7in 1024x600"

/* Simulated time per step and steps per settle: long enough for every transition and enter animation. */
#define SETTLE_STEP_MS 50
#define SETTLE_STEPS 20

typedef struct {
    const char * name;
    void (*build)(lv_obj_t * screen, const nn_specimen_config_t * config);
} page_t;

static const page_t pages[] = {
    { "button", nn_specimen_button },
};

static const nn_specimen_config_t config = { &nn_tokens_dark_7in, &nn_tokens_light_7in, PANEL_NAME };

/* ---------------------------------------------------------------- font faces (PLAYBOOK §13.1) */

/* Every role x size x weight the widgets and specimens ask for: the faces the product font is converted to. */
typedef struct {
    nn_font_role_t role;
    int32_t size;
    uint16_t weight;
} face_t;

static face_t faces[64];
static size_t face_count;

static const lv_font_t * recording_resolver(nn_font_role_t role, int32_t size_px, uint16_t weight)
{
    size_t i = 0;
    while(i < face_count && !(faces[i].role == role && faces[i].size == size_px && faces[i].weight == weight)) i++;
    if(i == face_count && face_count < sizeof(faces) / sizeof(faces[0])) {
        faces[face_count].role = role;
        faces[face_count].size = size_px;
        faces[face_count].weight = weight;
        face_count++;
    }
    return nn_ui_builtin_font(role, size_px, weight);
}

static int compare_faces(const void * a, const void * b)
{
    const face_t * x = a;
    const face_t * y = b;
    if(x->role != y->role) return (int)x->role - (int)y->role;
    if(x->size != y->size) return x->size < y->size ? -1 : 1;
    return (int)x->weight - (int)y->weight;
}

static int write_faces(const char * path)
{
    qsort(faces, face_count, sizeof(faces[0]), compare_faces);
    FILE * f = fopen(path, "w");
    if(f == NULL) return -1;
    fprintf(f, "{\n  \"about\": \"Font faces the LVGL code asks for (npm run sim). Convert the product font to exactly these (PLAYBOOK 13.1).\",\n  \"faces\": [\n");
    printf("ok   fonts: ");
    for(size_t i = 0; i < face_count; i++) {
        const char * role = faces[i].role == NN_FONT_ICON ? "icon" : "text";
        fprintf(f, "    { \"role\": \"%s\", \"size\": %d, \"weight\": %u }%s\n", role, (int)faces[i].size,
                (unsigned)faces[i].weight, i + 1 < face_count ? "," : "");
        printf("%s%s %d/%u", i > 0 ? ", " : "", role, (int)faces[i].size, (unsigned)faces[i].weight);
    }
    fprintf(f, "  ]\n}\n");
    printf(" -> %s\n", path);
    return fclose(f);
}

/* ---------------------------------------------------------------- headless */

static void print_problem(nn_audit_rule_t rule, const char * message, void * user_data)
{
    printf("FAIL audit %s [%s]: %s\n", nn_audit_rule_name(rule), (const char *)user_data, message);
}

static uint16_t frame[PANEL_WIDTH * PANEL_HEIGHT];
static uint32_t sim_time_ms;

static uint32_t sim_tick(void)
{
    return sim_time_ms;
}

static void flush_cb(lv_display_t * display, const lv_area_t * area, uint8_t * px_map)
{
    int32_t width = lv_area_get_width(area);
    for(int32_t y = area->y1; y <= area->y2; y++) {
        memcpy(&frame[(size_t)y * PANEL_WIDTH + (size_t)area->x1], px_map + (size_t)(y - area->y1) * (size_t)width * 2,
               (size_t)width * 2);
    }
    lv_display_flush_ready(display);
}

static void settle(void)
{
    for(int i = 0; i < SETTLE_STEPS; i++) {
        sim_time_ms += SETTLE_STEP_MS;
        lv_timer_handler();
    }
}

static void make_dir(const char * path)
{
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

/* ---------------------------------------------------------------- web parity (npm run test:parity) */

/*
 * Button cases measured from the RGB565 frame: size, radius, border, and the colors of the fill, the edge, the focus
 * ring and the text. tools/sim/parity.mjs renders the same cases (read from this file) on the web specimen and
 * compares. The case list lives here only.
 */
#define PARITY_COLUMNS 5
#define PARITY_CELL_W 200
#define PARITY_CELL_H 110
#define PARITY_MARGIN 16
#define PARITY_MAX 32
#define PARITY_LABEL "Turn on"

typedef enum { STATE_DEFAULT, STATE_PRESSED, STATE_FOCUSED, STATE_DISABLED, STATE_LOADING, STATE_COUNT } parity_state_t;

typedef struct {
    nn_button_variant_t variant;
    nn_button_size_t size;
    bool icon_only;
    parity_state_t state;
    lv_obj_t * button;
} parity_case_t;

static const char * const variant_names[NN_BUTTON_VARIANT_COUNT] = { "primary", "secondary", "ghost", "danger" };
static const char * const size_names[NN_BUTTON_SIZE_COUNT] = { "sm", "md", "lg" };
static const char * const state_names[STATE_COUNT] = { "default", "pressed", "focused", "disabled", "loading" };

static size_t add_case(parity_case_t * cases, size_t n, nn_button_variant_t variant, nn_button_size_t size,
                       bool icon_only, parity_state_t state)
{
    cases[n].variant = variant;
    cases[n].size = size;
    cases[n].icon_only = icon_only;
    cases[n].state = state;
    cases[n].button = NULL;
    return n + 1;
}

/** Every variant x state at md, the other text sizes, and icon-only at every size. */
static size_t parity_cases(parity_case_t * cases)
{
    size_t n = 0;
    for(int v = 0; v < NN_BUTTON_VARIANT_COUNT; v++) {
        for(int s = 0; s < STATE_COUNT; s++) n = add_case(cases, n, (nn_button_variant_t)v, NN_BUTTON_SIZE_MD, false, (parity_state_t)s);
    }
    n = add_case(cases, n, NN_BUTTON_VARIANT_PRIMARY, NN_BUTTON_SIZE_SM, false, STATE_DEFAULT);
    n = add_case(cases, n, NN_BUTTON_VARIANT_PRIMARY, NN_BUTTON_SIZE_LG, false, STATE_DEFAULT);
    for(int s = 0; s < NN_BUTTON_SIZE_COUNT; s++) n = add_case(cases, n, NN_BUTTON_VARIANT_SECONDARY, (nn_button_size_t)s, true, STATE_DEFAULT);
    return n;
}

/** The frame pixel as 0xRRGGBB, expanding RGB565 by bit replication. */
static uint32_t pixel_at(int32_t x, int32_t y)
{
    if(x < 0 || y < 0 || x >= PANEL_WIDTH || y >= PANEL_HEIGHT) return 0;
    uint32_t v = frame[(size_t)y * PANEL_WIDTH + (size_t)x];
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

static lv_obj_t * text_label(lv_obj_t * button)
{
    uint32_t count = lv_obj_get_child_count(button);
    for(uint32_t i = 0; i < count; i++) {
        lv_obj_t * child = lv_obj_get_child(button, (int32_t)i);
        if(lv_obj_check_type(child, &lv_label_class) && strcmp(lv_label_get_text(child), PARITY_LABEL) == 0) return child;
    }
    return NULL;
}

static void write_color(FILE * f, const char * key, bool present, uint32_t rgb)
{
    if(present) fprintf(f, ", \"%s\": \"#%06X\"", key, (unsigned)rgb);
    else fprintf(f, ", \"%s\": null", key);
}

static int run_parity(lv_display_t * display, const char * theme_name, const char * path, const char * png_path)
{
    const nn_tokens_t * t = nn_ui_tokens();
    parity_case_t cases[PARITY_MAX];
    size_t count = parity_cases(cases);

    lv_obj_t * previous = lv_screen_active();
    lv_obj_t * screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, nn_color(t->bg_canvas), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    for(size_t i = 0; i < count; i++) {
        parity_case_t * c = &cases[i];
        lv_obj_t * b = nn_button_create(screen);
        nn_button_set_variant(b, c->variant);
        nn_button_set_size(b, c->size);
        nn_button_set_icon(b, c->icon_only ? LV_SYMBOL_SETTINGS : LV_SYMBOL_POWER);
        if(!c->icon_only) nn_button_set_text(b, PARITY_LABEL);
        lv_obj_set_pos(b, PARITY_MARGIN + (int32_t)(i % PARITY_COLUMNS) * PARITY_CELL_W,
                       PARITY_MARGIN + (int32_t)(i / PARITY_COLUMNS) * PARITY_CELL_H);
        lv_obj_set_clickable(b, false);
        if(c->state == STATE_PRESSED) lv_obj_add_state(b, LV_STATE_PRESSED);
        if(c->state == STATE_FOCUSED) lv_obj_add_state(b, LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY);
        if(c->state == STATE_DISABLED) lv_obj_add_state(b, LV_STATE_DISABLED);
        if(c->state == STATE_LOADING) nn_button_set_loading(b, true);
        c->button = b;
    }
    lv_screen_load(screen);
    if(previous != NULL) lv_obj_delete(previous);
    settle();
    lv_obj_invalidate(screen);
    lv_refr_now(display);

    FILE * f = fopen(path, "w");
    if(f == NULL) return -1;
    fprintf(f, "{\n  \"theme\": \"%s\",\n  \"label\": \"%s\",\n  \"cases\": [\n", theme_name, PARITY_LABEL);
    for(size_t i = 0; i < count; i++) {
        const parity_case_t * c = &cases[i];
        lv_obj_t * b = c->button;
        lv_area_t a;
        lv_obj_get_coords(b, &a);
        int32_t mid = a.y1 + (a.y2 - a.y1) / 2;
        int32_t border = lv_obj_get_style_border_width(b, LV_PART_MAIN);
        bool edge = border > 0 && lv_obj_get_style_border_opa(b, LV_PART_MAIN) > LV_OPA_TRANSP;
        uint32_t fill = pixel_at(a.x1 + border + 2, mid);
        int32_t ring_x = a.x1 - lv_obj_get_style_outline_pad(b, LV_PART_MAIN) - 1;
        lv_obj_t * label = c->state == STATE_LOADING ? NULL : text_label(b);
        uint32_t ink = 0;
        if(label != NULL) {
            uint32_t opa = (uint32_t)lv_obj_get_style_text_opa(label, LV_PART_MAIN) *
                           (uint32_t)lv_obj_get_style_opa(label, LV_PART_MAIN) / 255;
            ink = mix_over(lv_obj_get_style_text_color(label, LV_PART_MAIN), fill, opa);
        }
        fprintf(f, "    { \"variant\": \"%s\", \"size\": \"%s\", \"shape\": \"%s\", \"state\": \"%s\", "
                   "\"x\": %d, \"y\": %d, \"w\": %d, \"h\": %d, \"radius\": %d, \"border\": %d, \"ringWidth\": %d, \"ringPad\": %d",
                variant_names[c->variant], size_names[c->size], c->icon_only ? "icon" : "text", state_names[c->state],
                (int)a.x1, (int)a.y1, (int)lv_area_get_width(&a), (int)lv_area_get_height(&a),
                (int)lv_obj_get_style_radius(b, LV_PART_MAIN), (int)border,
                (int)lv_obj_get_style_outline_width(b, LV_PART_MAIN), (int)lv_obj_get_style_outline_pad(b, LV_PART_MAIN));
        write_color(f, "fill", true, fill);
        write_color(f, "edge", edge, pixel_at(a.x1, mid));
        write_color(f, "ring", c->state == STATE_FOCUSED, pixel_at(ring_x, mid));
        write_color(f, "ink", label != NULL, ink);
        fprintf(f, " }%s\n", i + 1 < count ? "," : "");
    }
    fprintf(f, "  ]\n}\n");
    if(fclose(f) != 0) return -1;
    if(sim_png_write_rgb565(png_path, frame, PANEL_WIDTH, PANEL_HEIGHT) != 0) return -1;
    printf("ok   parity cases: %u Button cases (%s) -> %s\n", (unsigned)count, theme_name, path);
    return 0;
}

static int run_headless(const char * out_dir)
{
    lv_tick_set_cb(sim_tick);
    lv_display_t * display = lv_display_create(PANEL_WIDTH, PANEL_HEIGHT);
    size_t buffer_size = (size_t)PANEL_WIDTH * PANEL_HEIGHT * 2;
    void * buffer = malloc(buffer_size);
    if(display == NULL || buffer == NULL) {
        fprintf(stderr, "FAIL out of memory\n");
        return 1;
    }
    lv_display_set_buffers(display, buffer, NULL, (uint32_t)buffer_size, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display, flush_cb);
    make_dir(out_dir);

    const nn_tokens_t * themes[] = { config.dark, config.light };
    const char * theme_names[] = { "dark", "light" };
    nn_ui_set_font_resolver(recording_resolver);
    nn_ui_init(themes[0]);

    int failures = 0;
    for(size_t p = 0; p < sizeof(pages) / sizeof(pages[0]); p++) {
        for(size_t t = 0; t < 2; t++) {
            nn_ui_set_tokens(themes[t]);
            lv_obj_t * previous = lv_screen_active();
            lv_obj_t * screen = lv_obj_create(NULL);
            pages[p].build(screen, &config);
            lv_screen_load(screen);
            if(previous != NULL) lv_obj_delete(previous);
            settle();
            lv_obj_invalidate(screen);
            lv_refr_now(display);

            char where[64];
            snprintf(where, sizeof(where), "%s-%s", pages[p].name, theme_names[t]);
            if(nn_audit(screen, print_problem, where) == 0) printf("ok   audit %s: hit-area, overlap, containment, overflow\n", where);
            else failures++;

            char path[512];
            snprintf(path, sizeof(path), "%s/%s-%s.png", out_dir, pages[p].name, theme_names[t]);
            if(sim_png_write_rgb565(path, frame, PANEL_WIDTH, PANEL_HEIGHT) == 0) {
                printf("ok   %s\n", path);
            }
            else {
                fprintf(stderr, "FAIL could not write %s\n", path);
                failures++;
            }
        }
    }
    for(size_t t = 0; t < 2; t++) {
        nn_ui_set_tokens(themes[t]);
        char parity_path[512];
        char parity_png[512];
        snprintf(parity_path, sizeof(parity_path), "%s/parity-%s.json", out_dir, theme_names[t]);
        snprintf(parity_png, sizeof(parity_png), "%s/parity-%s.png", out_dir, theme_names[t]);
        if(run_parity(display, theme_names[t], parity_path, parity_png) != 0) {
            fprintf(stderr, "FAIL could not write %s\n", parity_path);
            failures++;
        }
    }

    char fonts_path[512];
    snprintf(fonts_path, sizeof(fonts_path), "%s/fonts.json", out_dir);
    if(write_faces(fonts_path) != 0) {
        fprintf(stderr, "FAIL could not write %s\n", fonts_path);
        failures++;
    }
    free(buffer);
    return failures == 0 ? 0 : 1;
}

/* ---------------------------------------------------------------- interactive window (Windows) */

#if LV_USE_WINDOWS
static uint32_t windows_tick(void)
{
    return (uint32_t)GetTickCount();
}

static int run_window(void)
{
    lv_tick_set_cb(windows_tick);
    lv_display_t * display =
        lv_windows_create_display(L"NamNam simulator - " PANEL_NAME, PANEL_WIDTH, PANEL_HEIGHT, 100, false, true);
    if(display == NULL) {
        fprintf(stderr, "FAIL could not open the window\n");
        return 1;
    }
    lv_windows_acquire_pointer_indev(display);
    lv_indev_t * keypad = lv_windows_acquire_keypad_indev(display);
    lv_group_t * group = lv_group_create();
    lv_group_set_default(group);
    lv_indev_set_group(keypad, group);

    nn_ui_init(config.dark);
    lv_obj_t * screen = lv_obj_create(NULL);
    nn_specimen_button(screen, &config);
    lv_screen_load(screen);

    HWND window = lv_windows_get_display_window_handle(display);
    while(IsWindow(window)) {
        uint32_t idle_ms = lv_timer_handler();
        Sleep(idle_ms > 0 && idle_ms < 50 ? idle_ms : 5);
    }
    return 0;
}
#endif

int main(int argc, char ** argv)
{
    const char * out_dir = "out";
    int window = 0;
    for(int i = 1; i < argc; i++) {
        if(strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_dir = argv[++i];
        else if(strcmp(argv[i], "--window") == 0) window = 1;
        else {
            fprintf(stderr, "usage: nn_sim [--out DIR] [--window]\n");
            return 2;
        }
    }

    lv_init();
    if(window) {
#if LV_USE_WINDOWS
        return run_window();
#else
        fprintf(stderr, "FAIL --window needs the Windows build (LV_USE_WINDOWS)\n");
        return 2;
#endif
    }
    return run_headless(out_dir);
}
