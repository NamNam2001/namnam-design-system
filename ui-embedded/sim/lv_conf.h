/**
 * lv_conf.h for the NamNam PC simulator. Only what differs from LVGL's defaults (lv_conf_internal.h).
 * Kept close to the board: RGB565 like the panel, software rendering, no OS.
 */
#ifndef LV_CONF_H /* LVGL checks this exact name to confirm the file was included */
#define LV_CONF_H

/* The 7" parallel-RGB panel is RGB565 (PLAYBOOK §13): render the same bit depth to see the same banding. */
#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565

/* Use a monitored pool so the simulator can measure live LVGL allocations. */
#define LV_USE_STDLIB_MALLOC LV_STDLIB_BUILTIN
#define LV_MEM_SIZE (16U * 1024U * 1024U)
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

/* Common 7" 1024x600 glass is about 169 x 177 ppi (PLAYBOOK §5). */
#define LV_DPI_DEF 170

#define LV_USE_QRCODE 1
#define LV_USE_SNAPSHOT 1 /* The key pictures of the game screen. */
#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1

/* Strict checks: the simulator is where misuse should fail loudly. */
#define LV_USE_ASSERT_NULL 1
#define LV_USE_ASSERT_MALLOC 1
#define LV_USE_ASSERT_STYLE 1
#define LV_USE_ASSERT_OBJ 1

/* Placeholder fonts until the product font is chosen (PLAYBOOK §18 Q5): the sizes the 7in tokens use. */
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_30 1
#define LV_FONT_MONTSERRAT_32 1
#define LV_FONT_MONTSERRAT_38 1
#define LV_FONT_MONTSERRAT_48 1

/* On, so the specimens prove that NamNam widgets drop the LVGL theme's styles. */
#define LV_USE_THEME_DEFAULT 1

#ifdef _WIN32
/* `nn_sim --window`: an interactive window, mouse as touch, Tab for keypad focus. LVGL's Windows driver
 * needs its OS layer; headless renders stay deterministic because lv_refr_now() waits for the frame. */
#define LV_USE_OS LV_OS_WINDOWS
#define LV_USE_WINDOWS 1
#endif

#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0

#endif /* LV_CONF_H */
