#ifndef NN_HAL_LVGL_H
#define NN_HAL_LVGL_H

#include "nn_hal.h"
#include "lvgl.h"

/* Use RGB565 buffers and display coordinates with zero display offset. Binding storage outlives
 * the display. Pass 0 for LVGL's automatic packed/stride-aligned partial rectangles, or the actual
 * buffer stride for a full-width buffer. The adapters own the LVGL display/input user data. */
typedef struct {
    const nn_hal_t *hal;
    size_t stride_bytes;
} nn_hal_display_binding_t;

void nn_hal_bind_display(lv_display_t *display, nn_hal_display_binding_t *binding);
lv_indev_t *nn_hal_bind_touch(lv_display_t *display, const nn_hal_t *hal);
#endif
