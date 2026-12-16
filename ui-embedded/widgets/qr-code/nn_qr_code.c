#include "nn_qr_code.h"
#include "nn_parts.h"

#include "nn_button.h"
#include "nn_spinner.h"
#include <string.h>

enum { ROOT, PLATE, CAPTION, META, COUNT };
static lv_style_t st[COUNT];
static bool ready;
static void styles(const nn_tokens_t *t)
{
    nn_styles(st, COUNT, &ready);
    lv_style_set_pad_row(st + ROOT, t->qr_code_gap);
    lv_style_set_text_align(st + ROOT, LV_TEXT_ALIGN_CENTER);
    lv_style_set_width(st + PLATE, nn_square_width(t, t->qr_code_size));
    lv_style_set_height(st + PLATE, t->qr_code_size);
    nn_surface(st + PLATE, t->qr_code_plate_bg, t->qr_code_plate_radius);
    lv_style_set_border_width(st + PLATE, t->stroke_border);
    lv_style_set_border_color(st + PLATE, nn_color(t->qr_code_plate_border));
    nn_type(st + CAPTION, t->qr_code_caption_size, t->font_weight_regular, t->qr_code_caption_line,
            t->qr_code_caption_fg);
    nn_type(st + META, t->qr_code_meta_size, t->font_weight_regular, t->qr_code_meta_line, t->qr_code_meta_fg);
}
#if LV_USE_QRCODE
/* Byte capacities at level M, versions 1..40. Reserve four modules on every side
 * ourselves. LVGL's automatic margin can change the selected version. */
static int32_t edge(const nn_tokens_t *t, size_t bytes)
{
    static const uint16_t capacity[] = {14,   26,   42,   62,   84,   106,  122,  152,  180,  213,
                                        251,  287,  331,  362,  412,  450,  504,  560,  624,  666,
                                        711,  779,  857,  911,  997,  1059, 1125, 1190, 1264, 1370,
                                        1452, 1538, 1628, 1722, 1809, 1911, 1989, 2099, 2213, 2331};
    int32_t width = nn_square_width(t, t->qr_code_size) - 2 * t->stroke_border;
    for (int32_t i = 0; i < 40; i++)
        if (bytes <= capacity[i]) {
            int32_t cells = 21 + 4 * i;
            return width / (cells + 8) * cells;
        }
    return 0;
}
#endif
lv_obj_t *nn_qr_code_create(lv_obj_t *parent, const char *data, const char *caption, const char *meta,
                            nn_qr_code_state_t state, const char *refresh, lv_event_cb_t click, void *ctx)
{
    const nn_tokens_t *t = nn_ui_tokens();
    nn_ui_register_styles(styles);
    lv_obj_t *o = nn_stack(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_style(o, st + ROOT, LV_PART_MAIN);
    lv_obj_t *plate = lv_obj_create(o);
    lv_obj_remove_style_all(plate);
    lv_obj_set_scrollable(plate, false);
    lv_obj_set_clickable(plate, false);
    lv_obj_add_style(plate, st + PLATE, LV_PART_MAIN);
    if (state == NN_QR_CODE_LOADING)
        lv_obj_center(nn_spinner_create_sized(plate, NN_SPINNER_SIZE_MD));
    else {
#if LV_USE_QRCODE
        size_t len = data ? strlen(data) : 0;
        int32_t size = edge(t, len);
        if (len && size > 0) {
            lv_obj_t *qr = lv_qrcode_create(plate);
            lv_qrcode_set_quiet_zone(qr, false);
            lv_qrcode_set_size(qr, size);
            lv_qrcode_set_light_color(qr, nn_color(t->qr_code_plate_bg));
            lv_qrcode_set_dark_color(qr, nn_color(t->qr_code_module));
            if (lv_qrcode_update(qr, data, (uint32_t)len) != LV_RESULT_OK) {
                lv_obj_delete(o);
                return NULL;
            }
            lv_obj_center(qr);
            if (state == NN_QR_CODE_EXPIRED) lv_obj_set_style_opa(qr, t->qr_code_disabled_opacity, LV_PART_MAIN);
        } else {
            lv_obj_delete(o);
            return NULL;
        }
#else
        (void)data;
        lv_obj_delete(o);
        return NULL;
#endif
    }
    lv_obj_t *text = nn_stack(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(text, t->space_2xs, LV_PART_MAIN);
    if (caption) nn_words(text, caption, st + CAPTION);
    if (meta && state == NN_QR_CODE_READY) nn_words(text, meta, st + META);
    if (state == NN_QR_CODE_EXPIRED && refresh) {
        lv_obj_t *b = nn_button_create(o);
        nn_button_set_size(b, NN_BUTTON_SIZE_SM);
        nn_button_set_variant(b, NN_BUTTON_VARIANT_SECONDARY);
        nn_button_set_text(b, refresh);
        if (click) lv_obj_add_event_cb(b, click, LV_EVENT_CLICKED, ctx);
    }
    return o;
}
