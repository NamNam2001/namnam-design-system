/**
 * Web <-> LVGL parity cases (PLAYBOOK §15.2): renders each widget's cases with the real LVGL code, measures them
 * from the RGB565 frame and writes DIR/parity-<widget>-<theme>.json and .png for tools/sim/parity.mjs, which renders
 * the same cases on the web specimen and compares.
 *
 * A case lists its parts (box, radius, border, focus ring) and color samples: absolute pixel positions chosen
 * from the LVGL geometry, read back from the web screenshot at the same positions. Text color ("inks") is compared
 * as composited from color and opacity, because the two platforms rasterize glyphs differently.
 */
#ifndef SIM_PARITY_H
#define SIM_PARITY_H

#include <stdint.h>

#include "lvgl.h"

typedef struct {
    lv_display_t * display;
    const uint16_t * frame; /* RGB565, width x height, filled by the display's flush */
    int32_t width;
    int32_t height;
    void (*render)(void); /* lets simulated time pass and redraws the active screen into frame */
} sim_parity_target_t;

/** Writes every widget's cases for the active token table. Returns the number of files that failed. */
int sim_parity_run(const sim_parity_target_t * target, const char * out_dir, const char * theme);

#endif /* SIM_PARITY_H */
