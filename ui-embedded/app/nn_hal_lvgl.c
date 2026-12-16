#include "nn_hal_lvgl.h"

void nn_hal_set_backlight(const nn_hal_t *hal, uint8_t percent)
{
    if(hal->backlight) hal->backlight(hal->context, percent > 100 ? 100 : percent);
}

static void display_flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    const nn_hal_display_binding_t *binding = lv_display_get_user_data(display);
    const int32_t width = lv_area_get_width(area);
    const size_t stride = binding->stride_bytes ? binding->stride_bytes :
                          lv_draw_buf_width_to_stride((uint32_t)width, LV_COLOR_FORMAT_RGB565);
    const nn_hal_flush_t update = { area->x1, area->y1, width, lv_area_get_height(area), stride, pixels };
    binding->hal->flush(binding->hal->context, &update);
    lv_display_flush_ready(display);
}

void nn_hal_bind_display(lv_display_t *display, nn_hal_display_binding_t *binding)
{
    lv_display_set_user_data(display, binding);
    lv_display_set_flush_cb(display, display_flush);
}

static void read_pointer(lv_indev_t *input, lv_indev_data_t *data)
{
    const nn_hal_t *hal = lv_indev_get_user_data(input);
    nn_hal_touch_t sample;
    if(!hal->touch(hal->context, &sample)) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }
    const lv_display_t *display = lv_indev_get_display(input);
    const int32_t width = lv_display_get_horizontal_resolution(display);
    const int32_t height = lv_display_get_vertical_resolution(display);
    data->point.x = LV_CLAMP(0, sample.x, width - 1);
    data->point.y = LV_CLAMP(0, sample.y, height - 1);
    data->state = sample.pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

lv_indev_t *nn_hal_bind_touch(lv_display_t *display, const nn_hal_t *hal)
{
    if(!hal->touch) return NULL;
    lv_indev_t *input = lv_indev_create();
    if(!input) return NULL;
    lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(input, display);
    lv_indev_set_user_data(input, (void *)hal);
    lv_indev_set_read_cb(input, read_pointer);
    return input;
}
