/**
 * NamNam PC simulator (PLAYBOOK §14). Renders the embedded specimens with the real widget code and LVGL.
 *
 *   nn_sim [--out DIR]   headless: one PNG per specimen x theme, e.g. DIR/button-dark.png (default DIR: out)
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

/* ---------------------------------------------------------------- headless */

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
