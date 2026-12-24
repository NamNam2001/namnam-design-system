/**
 * NamNam PC simulator (PLAYBOOK §14). Renders the embedded specimens with the real widget code and LVGL.
 *
 *   nn_sim [--out DIR]   headless: one PNG per specimen x theme, e.g. DIR/button-dark.png (default DIR: out),
 *                        DIR/fonts.json: every font face the code asked for (PLAYBOOK §13.1), and
 *                        DIR/parity-<widget>-<theme>.json|png: cases measured for tools/sim/parity.mjs (sim_parity.c)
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
#include "nn_specimen.h"
#include "nn_ui.h"
#include "nn_hal_lvgl.h"
#include "nn_mock_hal.h"
#include "sim_home.h"
#include "sim_caro.h"
#include "sim_game.h"
#include "sim_media.h"
#include "sim_chatbot.h"
#include "sim_parity.h"
#include "sim_png.h"

/* The target panel (PLAYBOOK §13). */
#define PANEL_WIDTH 1024
#define PANEL_HEIGHT 600
#define PANEL_NAME "7in 1024x600"
#define COMPACT_WIDTH 800
#define COMPACT_HEIGHT 480

/* Simulated time per step and steps per settle: long enough for every transition and enter animation. */
#define SETTLE_STEP_MS 50
#define SETTLE_STEPS 20

typedef struct {
    const char * name;
    void (*build)(lv_obj_t * screen, const nn_specimen_config_t * config);
} page_t;

static const page_t pages[] = {
    { "button", nn_specimen_button },
    { "toggle", nn_specimen_toggle },
    { "slider", nn_specimen_slider },
    { "setpoint", nn_specimen_setpoint },
    { "list", nn_specimen_list },
    { "device-card", nn_specimen_device_card },
    { "device-card-live", nn_specimen_device_card_live },
};

void nn_specimen_chat_parts(lv_obj_t *, const nn_specimen_config_t *);
static const page_t compact_pages[] = {
    { "media-youtube", sim_media_youtube },
    { "media-player", sim_media_player },
    { "media-youtube-vi", sim_media_youtube_vi },
    { "media-youtube-topic", sim_media_youtube_topic },
    { "media-youtube-recent", sim_media_youtube_recent },
    { "media-youtube-error", sim_media_youtube_error },
    { "media-player-vi", sim_media_player_vi },
    { "media-player-paused", sim_media_player_paused },
    { "media-next", sim_media_next },
    { "media-next-vi", sim_media_next_vi },
    { "media-next-loading", sim_media_next_loading },
    { "media-next-error", sim_media_next_error },
    { "media-player-more", sim_media_player_more },
    { "media-notice-resumed", sim_media_notice_resumed },
    { "media-notice-next", sim_media_notice_next },
    { "media-notice-still", sim_media_notice_still },
    { "media-tv", sim_media_tv },
    { "media-tv-vi", sim_media_tv_vi },
    { "media-favorites", sim_media_favorites },
    { "media-live", sim_media_live },
    { "media-live-vi", sim_media_live_vi },
    { "media-banner", sim_media_banner },
    { "media-drawer", sim_media_drawer },
    { "media-drawer-vi", sim_media_drawer_vi },
    { "media-drawer-favorites", sim_media_drawer_favorites },
    { "media-volume", sim_media_volume },
    { "media-more", sim_media_more },
    { "media-more-vi", sim_media_more_vi },
    { "media-more-dimmer", sim_media_more_dimmer },
    { "media-schedule", sim_media_schedule },
    { "media-schedule-loading", sim_media_schedule_loading },
    { "media-schedule-empty", sim_media_schedule_empty },
    { "media-schedule-error", sim_media_schedule_error },
    { "caro-new", sim_caro_new },
    { "caro-aim", sim_caro_aim },
    { "caro-thinking", sim_caro_thinking },
    { "caro-won", sim_caro_won },
    { "caro-lost", sim_caro_lost },
    { "caro-loading", sim_caro_loading },
    { "caro-failed", sim_caro_failed },
    { "caro-aim-en", sim_caro_aim_en },
    { "caro-won-en", sim_caro_won_en },
    { "game-tile", sim_game_tile },
    { "game-opening", sim_game_opening },
    { "game-pressed", sim_game_pressed },
    { "game-pressed-en", sim_game_pressed_en },
    { "game-diagonal", sim_game_diagonal },
    { "game-hold", sim_game_hold },
    { "game-hold-en", sim_game_hold_en },
    { "game-no-memory", sim_game_no_memory },
    { "game-busy", sim_game_busy },
    { "game-no-file", sim_game_no_file },
    { "game-stopped", sim_game_stopped },
    { "game-stopped-en", sim_game_stopped_en },
    { "chat-parts", nn_specimen_chat_parts },
    { "badge", nn_specimen_badge },
    { "status-dot", nn_specimen_status_dot },
    { "status-bar", nn_specimen_status_bar },
    { "nav-rail", nn_specimen_nav_rail },
    { "banner", nn_specimen_banner },
    { "toast", nn_specimen_toast },
    { "dialog", nn_specimen_dialog },
    { "dialog-neutral", nn_specimen_dialog_neutral },
    { "dialog-info", nn_specimen_dialog_info },
    { "dialog-warning", nn_specimen_dialog_warning },
    { "dialog-critical", nn_specimen_dialog_critical },
    { "alarm-center", nn_specimen_alarm_center },
    { "alarm-latched", nn_specimen_alarm_latched },
    { "alarm-queue", nn_specimen_alarm_queue },
    { "alarm-toast", nn_specimen_alarm_toast },
    { "alarm-banner", nn_specimen_alarm_banner },
    { "connection-state", nn_specimen_connection },
    { "app-shell", nn_specimen_app_shell },
    { "app-shell-lost", nn_specimen_app_shell_lost },
    { "app-shell-reconnecting", nn_specimen_app_shell_reconnecting },
    { "app-shell-offline", nn_specimen_app_shell_offline },
    { "app-shell-alarms", nn_specimen_app_shell_alarms },
    { "app-shell-recovered", nn_specimen_app_shell_recovered },
    { "app-shell-vi", nn_specimen_app_shell_vi },
    { "app-shell-pending", nn_specimen_app_shell_pending },
    { "app-shell-timeout", nn_specimen_app_shell_timeout },
};

static const nn_specimen_config_t config = { &nn_tokens_dark_7in, &nn_tokens_light_7in, PANEL_NAME };
static const nn_specimen_config_t compact_config = { &nn_tokens_dark_4in3, &nn_tokens_light_4in3, "4.3in 800x480" };

/* ---------------------------------------------------------------- font faces (PLAYBOOK §13.1) */

/* Every role x size x weight the widgets and specimens ask for: the faces the product font is converted to. */
typedef struct {
    nn_font_role_t role;
    int32_t size;
    uint16_t weight;
} face_t;

static face_t faces[64];
static size_t face_count;

/* The optional Vietnamese preview needs letters outside LVGL's Latin UI fonts.
 * Preserve the original symbol coverage and use the bundled message face for missing glyphs. */
LV_FONT_DECLARE(nn_font_chat_20);
static const lv_font_t * preview_resolver(nn_font_role_t role, int32_t size_px, uint16_t weight)
{
    static const lv_font_t * original[32];
    static lv_font_t fonts[32];
    const lv_font_t * base = nn_ui_builtin_font(role, size_px, weight);
    for(unsigned i = 0; i < sizeof fonts / sizeof *fonts; i++) {
        if(original[i] == base) return &fonts[i];
        if(!original[i]) {
            original[i] = base;
            fonts[i] = *base;
            fonts[i].fallback = &nn_font_chat_20;
            return &fonts[i];
        }
    }
    return base;
}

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

static lv_display_t * headless_display;

/** Lets simulated time pass, then redraws the whole active screen into frame. */
static void render(void)
{
    settle();
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(headless_display);
}

static int run_headless(const char * out_dir, bool compact)
{
    const int32_t width = compact ? COMPACT_WIDTH : PANEL_WIDTH;
    const int32_t height = compact ? COMPACT_HEIGHT : PANEL_HEIGHT;
    const nn_specimen_config_t * layout = compact ? &compact_config : &config;
    lv_tick_set_cb(sim_tick);
    lv_display_t * display = lv_display_create(width, height);
    size_t buffer_size = (size_t)width * (size_t)height * 2;
    void * buffer = malloc(buffer_size);
    if(display == NULL || buffer == NULL) {
        fprintf(stderr, "FAIL out of memory\n");
        if(display != NULL) lv_display_delete(display);
        free(buffer);
        return 1;
    }
    lv_display_set_buffers(display, buffer, NULL, (uint32_t)buffer_size, LV_DISPLAY_RENDER_MODE_FULL);
    nn_mock_hal_t framebuffer;
    nn_mock_hal_init(&framebuffer, frame, width, height);
    nn_hal_display_binding_t binding = { &framebuffer.hal, (size_t)width * sizeof(*frame) };
    nn_hal_bind_display(display, &binding);
    headless_display = display;
    make_dir(out_dir);

    const nn_tokens_t * themes[] = { layout->dark, layout->light };
    const char * theme_names[] = { "dark", "light" };
    nn_ui_set_font_resolver(recording_resolver);
    nn_ui_init(themes[0]);

    int failures = 0;
    const size_t legacy_count = compact ? 0 : sizeof(pages) / sizeof(pages[0]);
    for(size_t p = 0; p < legacy_count + sizeof(compact_pages) / sizeof(compact_pages[0]); p++) {
        const page_t * page = p < legacy_count ? &pages[p] : &compact_pages[p - legacy_count];
        for(size_t t = 0; t < 2; t++) {
            nn_ui_set_tokens(themes[t]);
            lv_obj_t * previous = lv_screen_active();
            lv_obj_t * screen = lv_obj_create(NULL);
            lv_screen_load(screen);
            if(previous != NULL) lv_obj_delete(previous);
            const bool media = strncmp(page->name, "media-", 6) == 0 || strncmp(page->name, "caro-", 5) == 0 ||
                               strncmp(page->name, "game-", 5) == 0;
            if(media) nn_ui_set_font_resolver(preview_resolver);
            page->build(screen, layout);
            render();
            if(media) nn_ui_set_font_resolver(recording_resolver);

            char where[64];
            snprintf(where, sizeof(where), "%s-%s%s", page->name, theme_names[t], compact ? "-4in3" : "");
            uint32_t problems = nn_audit(screen, print_problem, where);
            if(lv_obj_get_child_count(lv_layer_top())) problems += nn_audit(lv_layer_top(), print_problem, where);
            if(problems == 0) printf("ok   audit %s: hit-area, overlap, containment, overflow\n", where);
            else failures++;

            char path[512];
            snprintf(path, sizeof(path), "%s/%s-%s.png", out_dir, page->name, theme_names[t]);
            if(sim_png_write_rgb565(path, frame, width, height) == 0) {
                printf("ok   %s\n", path);
            }
            else {
                fprintf(stderr, "FAIL could not write %s\n", path);
                failures++;
            }
        }
    }
    for(size_t scene = 0; scene < SIM_HOME_SCENE_COUNT; scene++) {
        for(size_t t = 0; t < 2; t++) {
            nn_ui_set_tokens(themes[t]);
            lv_obj_t *previous = lv_screen_active();
            lv_obj_t *screen = lv_obj_create(NULL);
            lv_screen_load(screen);
            if(previous) lv_obj_delete(previous);
            const char *name = sim_home_name(scene);
            if(!sim_home_build(screen, scene)) {
                fprintf(stderr, "FAIL could not build %s\n", name);
                failures++;
                continue;
            }
            render();
            char label[64], path[512];
            snprintf(label, sizeof(label), "%s-%s%s", name, theme_names[t], compact ? "-4in3" : "");
            if(nn_audit(screen, print_problem, label) == 0) printf("ok   audit %s: hit-area, overlap, containment, overflow\n", label);
            else failures++;
            snprintf(path, sizeof(path), "%s/%s-%s.png", out_dir, name, theme_names[t]);
            if(sim_png_write_rgb565(path, frame, width, height) == 0) printf("ok   %s\n", path);
            else failures++;
            snprintf(path, sizeof(path), "%s/%s-%s.json", out_dir, name, theme_names[t]);
            if(sim_home_measure(path, frame, width, height) != 0) failures++;
        }
    }
    const sim_parity_target_t target = { display, frame, width, height, render };
    for(size_t t = 0; t < 2; t++) {
        nn_ui_set_tokens(themes[t]);
        if(compact) {
            nn_ui_set_font_resolver(preview_resolver);
            failures += sim_chatbot(&target, out_dir, theme_names[t]);
            nn_ui_set_font_resolver(recording_resolver);
        }
        failures += sim_parity_run(&target, out_dir, theme_names[t], compact);
    }

    char fonts_path[512];
    snprintf(fonts_path, sizeof(fonts_path), "%s/fonts.json", out_dir);
    if(write_faces(fonts_path) != 0) {
        fprintf(stderr, "FAIL could not write %s\n", fonts_path);
        failures++;
    }
    lv_display_delete(display);
    free(buffer);
    return failures == 0 ? 0 : 1;
}

/* ---------------------------------------------------------------- interactive window (Windows) */

#if LV_USE_WINDOWS
static uint32_t windows_tick(void)
{
    return (uint32_t)GetTickCount();
}

static int run_window(const char *name)
{
    lv_tick_set_cb(windows_tick);
    lv_display_t * display =
        lv_windows_create_display(L"UI simulator - " PANEL_NAME, PANEL_WIDTH, PANEL_HEIGHT, 100, false, true);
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
    lv_screen_load(screen);
    const page_t *page = NULL;
    for(size_t i = 0; i < sizeof(pages) / sizeof(pages[0]); i++) {
        if(strcmp(pages[i].name, name) == 0) page = &pages[i];
    }
    for(size_t i = 0; i < sizeof(compact_pages) / sizeof(compact_pages[0]); i++) {
        if(strcmp(compact_pages[i].name, name) == 0) page = &compact_pages[i];
    }
    size_t home = 0;
    while(home < SIM_HOME_SCENE_COUNT && strcmp(sim_home_name(home), name) != 0) home++;
    if(!page && home == SIM_HOME_SCENE_COUNT) {
        fprintf(stderr, "FAIL unknown specimen %s\n", name);
        return 2;
    }
    if(page) page->build(screen, &config);
    else if(!sim_home_build(screen, home)) return 2;
    uint32_t last = windows_tick();

    HWND window = lv_windows_get_display_window_handle(display);
    while(IsWindow(window)) {
        if(!page) {
            const uint32_t now = windows_tick();
            sim_home_poll(now - last);
            last = now;
        }
        uint32_t idle_ms = lv_timer_handler();
        Sleep(idle_ms > 0 && idle_ms < 50 ? idle_ms : 5);
    }
    return 0;
}
#endif

int main(int argc, char ** argv)
{
    const char * out_dir = "out";
    const char * specimen = "button";
    int window = 0;
    for(int i = 1; i < argc; i++) {
        if(strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_dir = argv[++i];
        else if(strcmp(argv[i], "--window") == 0) window = 1;
        else if(strcmp(argv[i], "--specimen") == 0 && i + 1 < argc) specimen = argv[++i];
        else {
            fprintf(stderr, "usage: nn_sim [--out DIR] [--window [--specimen NAME]]\n");
            return 2;
        }
    }

    lv_init();
    if(window) {
#if LV_USE_WINDOWS
        return run_window(specimen);
#else
        (void)specimen;
        fprintf(stderr, "FAIL --window needs the Windows build (LV_USE_WINDOWS)\n");
        return 2;
#endif
    }
    char compact_dir[512];
    if(snprintf(compact_dir, sizeof(compact_dir), "%s/4in3", out_dir) >= (int)sizeof(compact_dir)) return 2;
    int result = run_headless(out_dir, false);
    return run_headless(compact_dir, true) || result;
}
