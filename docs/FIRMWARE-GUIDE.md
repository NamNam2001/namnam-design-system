# Firmware guide: build panel firmware on the NamNam UI (with an AI agent)

This guide is for someone who has just cloned this repository and wants panel firmware running on the NamNam UI.
They may work by hand or have an AI coding agent do the work.
It covers:
- what the repository gives you;
- how to wire it into an ESP-IDF project;
- what the firmware still has to write (one HAL struct);
- how to brief an AI agent so it builds on the UI instead of re-inventing it.

Every section is written so an agent can follow it literally.
Two documents are the source of truth for status:
- [`PRODUCTION.md`](PRODUCTION.md) says what is ported and verified;
- [`PLAYBOOK.md`](PLAYBOOK.md) §13 gives the hardware budget.

> **Status, read first.** The UI is not finished for production yet; see the checklist in `PRODUCTION.md`.
>
> What is on the panel today:
> - **App frame:** AppShell (StatusBar + NavRail), alarm Banner / Toast / Dialog, the offline state and the **Home** screen.
> - **Data model:** everything reads the P1 data model.
>
> What is not there yet:
> - Alarms, Area, Devices and Settings exist on the web only. A rail tap reaches your callback, but there is no LVGL screen to open.
> - The product font and the Material icon font are not chosen yet (PLAYBOOK §18 Q5). Montserrat and LVGL's built-in symbols stand in.
>
> Pull new commits as the ports land (section 10).

---

## 1. What you get

| Piece | Where | What it is |
|---|---|---|
| ESP-IDF component | `ui-embedded/` | LVGL 9 widgets, modules (AlarmCenter, ConnectionState, AppShell), the panel app (`app/`), token tables. Manifest: `ui-embedded/idf_component.yml` (pulls `lvgl/lvgl ^9.6.0`) |
| Token tables | `build/embedded/nn_tokens_{dark,light}_{7in,4in3}.c`, `nn_tokens.h` | Every color, size, radius and timing, generated from `tokens/`. **Committed**: no Node needed to build firmware |
| Data model | `ui-embedded/core/nn_model.h` (generated from `design/contracts/panel-data.schema.json`) | Areas, devices, readings, desired vs reported controls, command lifecycle, availability, alarm events. Spec: `design/contracts/panel-data.spec.md` |
| HAL interface | `ui-embedded/app/nn_hal.h`, `nn_hal_lvgl.h`, `app/README.md` | The one struct the firmware fills in (section 5) |
| Panel app | `ui-embedded/app/nn_panel_app.h` | `nn_panel_app_create()` builds the whole UI on a screen; `nn_panel_app_poll()` drives it |
| Reference host | `ui-embedded/sim/` (`main.c`, `nn_mock_hal.c`, `sim_home.c`) | The PC simulator. It is the working example of every call in this guide; copy from it |
| Design source | `design/screens/panel.html`, `design/specimen/` | What the panel must look like and how it behaves. Open in a browser |

The component reads `../build/embedded` relative to itself. **Clone or submodule the whole repository**, not only `ui-embedded/`.

## 2. Prerequisites

- **ESP-IDF** with support for your chip.
  - The reference target is ESP32-S31 on ESP-IDF 6.1, where it is still a preview target: `idf.py --preview set-target esp32s31`.
  - `ui-embedded` has compiled and linked for it, but it has not run on a board yet (PLAYBOOK §13).
  - The manifest asks for IDF >= 5.3.
- **PSRAM:** the frame buffer lives there (1.2 MB per RGB565 frame at 1024×600, 750 KB at 800×480). Plan for >= 16 MB PSRAM.
- **Optional, only to change the UI:** Node >= 18, CMake, a C compiler and Chrome, for `npm run verify` / `npm run sim` in this repository.

## 3. Get the source into a firmware project

Recommended layout: the firmware is its own repository, and NamNam is a pinned git submodule.

```bash
cd my-panel-firmware
git submodule add https://github.com/NamNam2001/namnam-design-system components-ext/namnam
git -C components-ext/namnam checkout <commit or tag you tested>
```

Top-level `CMakeLists.txt` of the firmware project:

```cmake
cmake_minimum_required(VERSION 3.16)
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/components-ext/namnam/ui-embedded)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(my_panel_firmware)
```

`main/CMakeLists.txt`. The component's name is its folder name, `ui-embedded`:

```cmake
idf_component_register(SRCS "main.c" "board_hal.c" "transport.c"
                       INCLUDE_DIRS "."
                       REQUIRES ui-embedded esp_lcd esp_timer driver)
```

The component manager fetches LVGL from `ui-embedded/idf_component.yml` on the first `idf.py build`.

### 3.1 LVGL configuration (`sdkconfig.defaults`)

On ESP-IDF, LVGL is configured through Kconfig. Set what the simulator's `ui-embedded/sim/lv_conf.h` sets, because the UI was verified with that:
- RGB565;
- the Montserrat sizes the tokens use;
- DPI 170.

Check each name against the Kconfig of the LVGL version that gets fetched (`idf.py menuconfig` → LVGL). The names change between minor releases.

```ini
CONFIG_LV_COLOR_DEPTH_16=y
CONFIG_LV_DPI_DEF=170
CONFIG_LV_FONT_MONTSERRAT_14=y
CONFIG_LV_FONT_MONTSERRAT_16=y
CONFIG_LV_FONT_MONTSERRAT_20=y
CONFIG_LV_FONT_MONTSERRAT_24=y
CONFIG_LV_FONT_MONTSERRAT_28=y
CONFIG_LV_FONT_MONTSERRAT_30=y
CONFIG_LV_FONT_MONTSERRAT_32=y
CONFIG_LV_FONT_MONTSERRAT_38=y
CONFIG_LV_FONT_MONTSERRAT_48=y
CONFIG_LV_USE_CLIB_MALLOC=y           # LVGL allocates through the IDF heap (PSRAM-capable), not a fixed pool
CONFIG_LV_USE_LOG=y
CONFIG_SPIRAM=y
CONFIG_SPIRAM_USE_MALLOC=y
```

Enable LV_USE_TEXTAREA and LV_USE_BUTTONMATRIX for on-device chatbot provisioning. The standalone QR widget still uses LV_USE_QRCODE.

## 4. Boot sequence

This is the order the simulator uses (`ui-embedded/sim/main.c`, `sim_home.c`). Everything UI-related runs on **one task**: LVGL, `nn_panel_app_poll()` and every HAL callback the app makes.

```c
#include "lvgl.h"
#include "nn_ui.h"
#include "nn_tokens.h"
#include "nn_hal_lvgl.h"
#include "nn_panel_app.h"
#include "esp_timer.h"

extern const nn_hal_t board_hal;                 /* section 5 */
static nn_alarm_condition_t alarm_storage[32];   /* alarm sources + 1 slot reserved for the link warning */
static nn_hal_display_binding_t display_binding;

static uint32_t tick_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void open_destination(nn_shell_destination_t destination, void *context)
{
    /* Alarms / Devices / Settings: no LVGL screen yet (PRODUCTION.md P11). Log it for now. */
}

void ui_task(void *arg)
{
    lv_init();
    lv_tick_set_cb(tick_ms);

    lv_display_t *display = lv_display_create(1024, 600);
    /* Draw buffers in PSRAM. Partial mode: pass stride 0 below (packed rectangles). */
    size_t buf_size = 1024 * 60 * 2;
    void *buf = heap_caps_malloc(buf_size, MALLOC_CAP_SPIRAM);
    lv_display_set_buffers(display, buf, NULL, buf_size, LV_DISPLAY_RENDER_MODE_PARTIAL);

    display_binding = (nn_hal_display_binding_t){ .hal = &board_hal, .stride_bytes = 0 };
    nn_hal_bind_display(display, &display_binding);   /* LVGL flush -> board_hal.flush */
    nn_hal_bind_touch(display, &board_hal);            /* board_hal.touch -> LVGL pointer */

    nn_ui_init(&nn_tokens_dark_7in);   /* or nn_tokens_light_7in, nn_tokens_dark_4in3, nn_tokens_light_4in3 */

    const nn_panel_config_t config = {
        .vi = false,                              /* Vietnamese needs the product font (section 8) */
        .alarms = alarm_storage,
        .alarm_capacity = sizeof alarm_storage / sizeof alarm_storage[0],
        .open_destination = open_destination,
    };
    nn_panel_app_t *app = nn_panel_app_create(lv_screen_active(), &board_hal, &config);

    for(;;) {
        if(!nn_panel_app_poll(app, tick_ms())) {
            /* Alarm storage is full: report it and ask the transport for a resync. */
        }
        uint32_t idle = lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(idle < 5 ? 5 : (idle > 30 ? 30 : idle)));
    }
}
```

Rules from the headers that the host must keep:
- Call `nn_ui_init()` once, after `lv_init()` and before any NamNam object exists.
- Switch theme or panel at run time with `nn_ui_set_tokens()`. Every NamNam widget restyles itself.
- The HAL struct, the alarm storage and every model string handed to the app must outlive the screen.

## 5. The HAL: the only board code the UI needs

`nn_hal_t` (`ui-embedded/app/nn_hal.h`) holds a `context` pointer and six functions. Contracts in short (full text: `ui-embedded/app/README.md`):

| Function | Must do | Board notes |
|---|---|---|
| `flush(ctx, update)` | Put an RGB565 rectangle (`x, y, width, height, stride_bytes, rgb565`) on the panel, **synchronously**: copy or consume before returning | Parallel RGB via `esp_lcd_new_rgb_panel()`. Simplest: `esp_lcd_panel_draw_bitmap()` into the panel frame buffer. Faster later: LVGL direct mode on the RGB frame buffers (bypasses this hook; measure first). If colors look wrong, the bus needs byte-swapped RGB565: swap in this function |
| `touch(ctx, sample)` | Return the latest single touch point in **display** coordinates; `false` = released | Capacitive I2C controller. Apply rotation / mirroring / calibration here, not in the UI |
| `backlight(ctx, percent)` | Set 0–100 % | LEDC PWM. Map the percentage to duty with the panel's curve. Idle and night levels come from tokens (`display.backlight.*`) |
| `wall_clock(ctx)` | UTC epoch ms + the UTC offset in minutes at that instant | SNTP / RTC. The app formats local time itself |
| `send(ctx, request)` | Non-blocking. Accept a snapshot request, a device command or an alarm acknowledgment; copy it; return `false` if refused | Hand it to your transport task through a queue. Never block the UI task |
| `receive(ctx, event)` | Non-blocking poll of **one** ordered event: snapshot / snapshot error (matched by `request_id`), device report, availability, command result, alarm | Pop from a queue your transport task fills. Validate records against the contract before delivery |

What the app already does, so the firmware must **not** re-implement it:
- **Configuration:** it requests a snapshot on boot and retries 5 s after a failure. A request with no answer times out after 3 s.
- **Commands:** it shows pending → ack / error / timeout / offline, and restores the reported value on failure.
- **Alarms:** it latches and shows them. An unacknowledged critical alarm stays on screen (ISA-101).
- **Link loss:** it locks controls and shows "offline since".

Your transport only reports facts: snapshot, reports, results, availability, alarms.

### 5.1 Transport and the data contract

- Map your protocol onto `nn_model.h` types, never the other way round. The types are generated from `design/contracts/panel-data.schema.json`; read `panel-data.spec.md` for the meaning of every field and the command lifecycle.
- The domain is provisional (generic building control: HVAC, light, relay, sensor; PLAYBOOK §18 Q4). A device kind or field that is missing is a **contract change** in this repository: schema → regenerate → the sync test `npm run test:contract`. It is not a local edit of `nn_model.h`.
- Lifetimes: arrays in an event only need to live until the next `receive()`. Strings and IDs must stay valid for the whole session, because alarm history keeps pointers to them. Intern them in a pool that lives as long as the app.

### 5.2 ESP32-S31 chatbot review target

Use this separate composition on the 800×480 display. Initialize LVGL, bind the generic HAL display and touch and use `nn_tokens_dark_4in3` or `nn_tokens_light_4in3`. Supply `wall_clock` with UTC epoch milliseconds and the current local offset. No backlight or P1 controller transport is involved.

```c
#include "nn_chat_app.h"

const nn_chat_config_t config = {
    .vi = false,
    .no_saved_wifi = !has_saved_wifi,
    .server_url = saved_url ? saved_url : factory_url,
    .idle_ms = 60000,
    .request_ms = 5000,
    .send = queue_chat_request,
    .context = product_queue,
};
nn_chat_app_t *app = nn_chat_app_create(lv_screen_active(), &board_hal, &config);
if (!app) return;
for (;;) {
    nn_chat_event_t report;
    uint32_t now = tick_ms();
    while (next_chat_report(&report)) nn_chat_app_event(app, &report, now);
    nn_chat_app_poll(app, now);
    lv_timer_handler();
    vTaskDelay(pdMS_TO_TICKS(10));
}
```

The queue callbacks and clock are host functions. Keep the screen and HAL alive through the last poll. Review defaults are a 60-second idle interval and a 5-second preference or stop deadline. T7 owns setup deadlines. The [adapter contract](../ui-embedded/modules/chatbot/README.md) defines session IDs, UTF-8 lifetimes, handling of hardware keys and confirmation. Confirm those bounds with the firmware lead before deployment.

The Assistant device profile uses English chrome with Vietnamese transcript bodies. Set the boot flag and server address before creation. An unconfigured boot sends SCAN immediately. Copy the complete v3 command in the callback. Resize queued reports and commands to their current C types and rebuild both sides. Supply clock validity and HAL time for local lunar computation. Send volume, brightness and mute reports for supported controls. Register the primary touch pointer on this display before polling. See the adapter contract for ownership and acknowledgement rules.

### YouTube and TV

Pass an `nn_media_config_t` as `config.media` to add both apps to the launcher. `load` asks for a catalog, `send` carries player intents, `image` looks up a decoded picture and `left` says that the app released all borrowed data. The table at the top of `nn_media_app.h` says for each call what it borrows and what releases it; a catalog that returns `false` releases nothing, and the TV state must be sent again after each show or adopt. Answer with `nn_media_app_catalog`, `nn_media_app_report` and `nn_media_app_image_ready`, always on the LVGL task. Decode pictures to `nn_media_app_image_size` so LVGL does not scale them. A report repeats the ID of the session and changes only what the engine confirmed.

To draw controls over hardware video, create a second LVGL display with an ARGB8888 buffer, keep its screen transparent and give that screen to `nn_chat_app_set_plane` when video takes the panel. LVGL then renders the plane only when a control changes, and the buffering spinner turns in steps, about five redraws per second. `nn_player_lvgl_blocks` returns the areas to blend, including open quick controls. Call it with NULL before the plane goes away. Bind a pointer device to the plane's display for touch. Set `reduced_motion` when the CPU cannot scale a thumbnail to full screen at the display rate.

For TV, report `nn_model_tv_state_t` with `nn_media_app_set_tv` (favourites, last channel, sleep timer) and answer `NN_MEDIA_SCHEDULE` with `nn_media_app_schedule`. Persist the first two and run the timer in the firmware; the UI keeps no copy. The assistant app feeds clock, network, volume, mute and brightness to the media app and serves those intents through the usual commands, so `send` does not see them. Set `video_brightness` only when the panel can dim video; without it More has no brightness row. Handle `NN_MEDIA_TUNE`, `NN_MEDIA_LAST_CHANNEL` and `NN_MEDIA_CHANNEL_STEP` in every state of a session, the error state included. Offer a fresh TV catalog about once a minute, also while TV plays: the same channels update in place. While `nn_media_app_info().drawer` is set, `first_visible` is the first row of the drawer, so load the logos from there.

For YouTube, set `load_topic` for the topic chips and `watched` for the bar on the cards, and name the topics with `nn_media_app_set_topics`. The host owns the queue, autoplay, resume positions and all timing. When it starts another video, call `nn_media_app_switch` first and report the new id after it. Tell the player about the queue with `nn_media_app_set_video`, answer `NN_MEDIA_NEXT_LIST` with `nn_media_app_next`, and decode row pictures to `nn_media_app_row_image_size` (128 × 72). `nn_media_app_notice` shows one notice; call it once a second to count down. While the next video counts down, report the old one as paused at its end, because ENDED closes the player. `NN_MEDIA_VIDEO_STEP`, `NN_MEDIA_PLAY`, `NN_MEDIA_AUTOPLAY`, `NN_MEDIA_CANCEL_NEXT` and `NN_MEDIA_STILL_WATCHING` are requests; the player shows only what is reported.

Reports may come at any time, also while a finger is down. The UI holds a rebuild of the controls back until the release, for at most 5 seconds. Lists are taken over at once, and the pressed card stays; a tap on a drawer row that got another item meanwhile chooses nothing. The alarm banner and the player repaint by themselves after the release. Call `nn_chat_app_poll` often (every 50 ms or so): the held screen is painted there. Keep the pointer device of a hidden display released, because every pressed pointer counts.

Media text uses faces that ship with the component, so the sizes of Montserrat that the firmware enables no longer change it. They need about 36 KiB more flash than before. A build that only uses the 4.3-inch profile can define `NN_CONTENT_FONT_16=0` and save about 17 KiB.

### Caro

Pass an `nn_caro_config_t` as `config.caro` to add Caro to the launcher. With your own `apps` list, add `NN_CHAT_APP_GAMES` to it. The firmware owns the rules, the opponent, the score and their storage. The UI sends intents and shows the last state it was given. `nn_chat_app_caro` returns the app for `nn_caro_app_set_state`.

`send` runs on the LVGL task, so queue the work for the task that thinks. Answer `NN_CARO_OPENED` with the saved or a new game, and every `NN_CARO_PLACE` with a state, also when the move is refused, because the board takes no other move until then. Send THINKING with the player's piece on the board first and the answer of the machine as the next state. A new game asks for confirmation in the UI when it would throw a running one away. `NN_CARO_CLOSED` also comes when a conversation takes the display: keep the game and stop thinking or finish the move, as you like. States that arrive while the screen is hidden are kept.

The screen exists only while it is visible. The texts follow `nn_caro_config_t.vi`, and Vietnamese needs no fonts from the firmware. The launcher keeps the language of the assistant.

### Game

Pass an `nn_chat_game_config_t` as `config.game` for a game that the firmware runs beside LVGL on an 800 × 480 panel. With your own `apps` list, add `NN_CHAT_APP_GAME` to it. The tile stays hidden until `nn_chat_app_set_game_available(app, true)`. `vi` chooses the language of the keys and messages, also in builds where the launcher is English. The pictures of the keys need `CONFIG_LV_USE_SNAPSHOT=y` and rows without padding (`LV_DRAW_BUF_STRIDE_ALIGN` 1, the default).

All of this runs on the LVGL task:

1. A tap on the tile calls `open`. Check first whether the game can start: memory, file, update or restart in progress, video. If not, call `nn_chat_app_game_failed` with the reason. The display stays as it is and shows one message. A second tap may come while you prepare; ignore it.
2. `nn_chat_app_game_show` covers the display at once. False means that nothing changed: then free your memory and report a reason. It is also false when LVGL has no free block of 16 KB, although the screen takes less.
3. `nn_chat_app_game_keys` gives the draw and touch areas. For each key and look call `nn_chat_app_game_picture`. A picture has width × height × 2 bytes of its draw area. Eight keys released and pressed and the hold hint of EXIT need 237,056 bytes together. The released picture equals what is on the screen.
4. Refresh the display once, for example with `lv_refr_now`, and stop LVGL. Now the draw memory is yours.
5. While the game runs, `nn_chat_app_poll` and `nn_chat_app_event` may go on. They draw nothing and start no idle time.
6. A finger presses every key whose touch area holds it. In a corner of the direction pad these are two. The host holds EXIT: after a short tap it shows `NN_GAME_LOOK_HOLD` for a moment, and after a second it leaves.
7. Give the draw memory back, let LVGL run and call `nn_chat_app_game_hide`. The next poll and refresh redraw Home as a whole. If the game ended by itself, call `nn_chat_app_game_failed` with `NN_CHAT_GAME_STOPPED` instead: it hides the screen too. A finger that is still down, as after holding EXIT, presses nothing until it is lifted.

The user sees nothing but the game while it runs, so the host watches for what else needs the display. After every event that you pass on, and before you raise a video:

- **A conversation or a system operation** (activation, update): `nn_chat_active(nn_chat_app_state(app))` is true, or `nn_chat_app_state(app)->operation` is not zero. Leave the game as in step 7. Hide then shows the conversation or the operation instead of Home.
- **A cast, a video or a Caro session** that starts elsewhere: leave the game first, and raise the session after `nn_chat_app_game_hide`. Hide closes a session that is already up.
- **Another LVGL screen:** leave the game before you load one or delete the assistant screen. Only the host does this, so there is no callback. If it happens anyway, the game screen is gone at once and `nn_chat_app_game_keys` returns NULL. Stop the game then. Hide does nothing any more, but it is safe while the assistant exists.

Native review frames are under ui-embedded/sim/out/4in3 with locale and theme suffixes. Use the [Gate 2 frame index](../design/screens/review/t16/lvgl.md) to compare the two Home pages, controls, Apps, Chat, Settings and setup. The browser preview simulates touch input with local data. Use the native wifi-* frames for keyboard, connection and retry review.

## 6. Run it on the PC first

The simulator runs the same component with a mock HAL. Use it to see what the board should show before debugging hardware:

```bash
npm install          # once; dev dependency only
npm run sim          # build + behaviour tests + renders in ui-embedded/sim/out/ (7in) and out/4in3/
npm run test:parity  # LVGL vs the web specimens and the Home screen
```

`ui-embedded/sim/out/home-*.png` is the reference for the Home screen on the board, in every state: loaded, loading, empty, error, offline, warning, pending and Vietnamese.
The Windows build also has an interactive window: `nn_sim --window`.

## 7. First board bring-up checklist

1. `idf.py --preview set-target esp32s31 && idf.py build`: the component compiles with your `sdkconfig.defaults`.
2. A HAL with `flush` + `touch` only (stubs for the rest: a fixed clock, `send` returning `false`, `receive` returning `false`). Expected: the AppShell and Home show the configuration error state with retry. That proves the display, touch and tokens.
3. Compare with `ui-embedded/sim/out/home-error-dark.png`: layout, colors (RGB565 byte order), and that touch lands where you tap (rotation, mirroring).
4. Add `backlight` and `wall_clock`, then the transport.
5. Measure and write down for PLAYBOOK §13:
   - fps on a Home update;
   - free internal RAM and PSRAM after boot;
   - binary size.

   Budget: 0 frames at rest, no continuous full-screen animation.

## 8. Theme, panel size, fonts and language

- **Panel size:** pick the token table that matches the glass: `nn_tokens_*_7in` for 1024×600, `nn_tokens_*_4in3` for 800×480. Do not scale. Each table has its own touch sizes in millimetres.
- **Theme:** dark is the provisional default (§18 Q3). `nn_ui_set_tokens(&nn_tokens_light_7in)` switches at run time.
- **Fonts:** today `nn_ui_builtin_font()` maps every role to Montserrat. It has one weight, no Vietnamese, and LVGL symbols instead of Material icons. To ship the product font:
  - run `npm run sim` and read `ui-embedded/sim/out/fonts.json`;
  - convert exactly those faces with the glyph list from `node tools/fonts/glyphs.mjs` (PLAYBOOK §13.1);
  - register `nn_ui_set_font_resolver()` with a fallback to `nn_ui_builtin_font()`.
- **Vietnamese:** set `.vi = true` only once the font has the glyphs. Until then, Vietnamese text shows placeholder boxes.

## 9. Working with an AI agent

### 9.1 What the agent must read, in this order

1. This file.
2. `ui-embedded/app/README.md`, `nn_hal.h`, `nn_hal_lvgl.h`, `nn_panel_app.h`.
3. `design/contracts/panel-data.spec.md` and `ui-embedded/core/nn_model.h`.
4. `ui-embedded/sim/main.c`, `nn_mock_hal.c`, `sim_home.c`: the working host to copy from.
5. `docs/PRODUCTION.md`: what is done, what is provisional.
6. `docs/PLAYBOOK.md` §13: hardware budget.
7. The board's own documents: panel datasheet (timing, porches, pixel clock <= 40 MHz at 16 bit), touch controller datasheet, schematic pin map.

### 9.2 Rules to give the agent (put them in the firmware repository's `AGENTS.md` / `CLAUDE.md`)

```markdown
# Panel firmware: agent rules

- The UI comes from the NamNam submodule (components-ext/namnam). Never edit files inside it.
  A UI change (look, copy, layout, new widget or screen) is made upstream in NamNam through its own
  workflow (its AGENTS.md), then the submodule is bumped.
- The firmware's job is the HAL (nn_hal_t), the transport mapped onto nn_model.h, boot, and board drivers.
  It does not draw UI. No lv_obj_* calls outside main.c's boot code. No colors, sizes or fonts of its own.
- Everything UI runs on one task: lv_timer_handler, nn_panel_app_poll and the HAL callbacks. Other tasks talk
  to it through queues only. send()/receive() never block.
- Data: map the protocol onto nn_model.h types. A missing field or device kind is a contract change upstream
  (schema, then regenerate), never a local struct.
- Strings and IDs passed to the app live for the whole session (intern them).
- Verify on the PC simulator first (npm run sim in the submodule), then on the board. Compare board photos
  with ui-embedded/sim/out/*.png. Report fps, free RAM/PSRAM and binary size after each milestone.
- Do not choose fonts, theme default, touch sizes or the device domain: they are open decisions
  (NamNam PLAYBOOK §18). Ask the owner.
```

### 9.3 Prompts that work

Paste one at a time, and review before going on.

**A. Project skeleton**
> Read docs/FIRMWARE-GUIDE.md in components-ext/namnam and the files it lists in 9.1. Create an ESP-IDF project for target esp32s31 that adds components-ext/namnam/ui-embedded through EXTRA_COMPONENT_DIRS. Add the sdkconfig.defaults from section 3.1, checking every LVGL option name against the fetched LVGL Kconfig. Add main.c with the boot sequence from section 4 and a stub HAL where `flush` draws to the RGB panel and every other function is a stub. Build with `idf.py build` and fix only firmware-side errors. If the component itself fails to compile, stop and report the exact error.

**B. Display and touch**
> Implement `flush` and `touch` in board_hal.c.
> - Display: the panel is `<model>`, `<timing and porches from the datasheet>`; pins are in `<schematic file>`. Use `esp_lcd_new_rgb_panel()` with the frame buffer in PSRAM.
> - Touch: the controller is `<chip>` on I2C `<pins>`. Map it to display coordinates (rotation `<n>`).
>
> Acceptance: the board shows the same screen as ui-embedded/sim/out/home-error-dark.png, and a tap on Retry triggers a snapshot request (log it). Report fps and free PSRAM.

**C. Transport**
> Implement `send`/`receive` over `<protocol>` (spec: `<file>`). Map messages onto the nn_model.h types as described in design/contracts/panel-data.spec.md. Use a transport task with two queues. Never block the UI task. Intern strings for the session. Validate records before delivery. List every protocol field you could not map, and every contract field the protocol lacks. Do not invent mappings for those; report them.

**D. Backlight, clock, idle**
> Implement `backlight` with LEDC PWM on `<pin>` and `wall_clock` from SNTP with RTC fallback, timezone `<tz>`. Check that the status bar time matches local time.

**E. A screen that is not ported yet** (Alarms, Area, Devices, Settings)
> Do not build it in the firmware. It is ported upstream in NamNam (docs/PRODUCTION.md P11). Until then, `open_destination` logs the intent.

### 9.4 Reviewing what the agent did

- Ask for evidence, not claims: the commands it ran and their output, `idf.py size`, fps / RAM numbers, and board photos next to the matching simulator PNG.
- Reject any diff inside the submodule, and any hex color or pixel size in firmware code.
- Reject a blocking call in `send`/`receive`, or any LVGL call from a task other than the UI task.

## 10. Updating the UI

```bash
git -C components-ext/namnam fetch
git -C components-ext/namnam checkout <new commit>
idf.py build
```

The component is 0.x, so its API can still change between commits. Read `PRODUCTION.md` and the PLAYBOOK §19 decision log for the range you pull. Then re-run the bring-up checklist (section 7) on the board.

## 11. Troubleshooting

| Symptom | Likely cause |
|---|---|
| `nn_tokens.h` / `nn_tokens_*.c` not found | Only `ui-embedded/` was copied. The component needs `../build/embedded` from the full repository |
| Text is the wrong size, or every label looks the same size | Montserrat sizes missing from `sdkconfig`. Enable every size in section 3.1. `nn_ui_builtin_font()` falls back to the largest enabled size that fits |
| Colors swapped (blue looks orange) | RGB565 byte order on the bus. Swap bytes in `flush` (or use LVGL's RGB565 swap helper) |
| Touch offset or mirrored | Transform in `touch`. The UI expects display coordinates |
| Tearing or low fps on full-screen changes | Draw buffer too small, or the flush copies more than it needs. Try LVGL direct mode on the RGB frame buffers. Keep the PSRAM bus speed high |
| `nn_panel_app_poll()` returns `false` | Alarm storage is full. Give it more slots and resync |
| Vietnamese shows boxes | Expected until the product font ships (section 8) |
| Area icons look unrelated (pencil, folder) | LVGL built-in symbols stand in for Material Symbols until the icon font is converted (section 8) |
