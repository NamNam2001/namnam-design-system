#include "nn_spinner.h"
#include "nn_parts.h"

enum { ARC = 3 };
static lv_style_t st[4];
static bool ready;
static void styles(const nn_tokens_t *t)
{
    nn_styles(st, 4, &ready);
    int32_t sizes[] = {t->spinner_size_sm, t->spinner_size_md, t->spinner_size_lg};
    for (int i = 0; i < 3; i++) {
        lv_style_set_width(st + i, nn_square_width(t, sizes[i]));
        lv_style_set_height(st + i, sizes[i]);
        lv_style_set_arc_opa(st + i, LV_OPA_TRANSP);
    }
    lv_style_set_arc_width(st + ARC, t->spinner_stroke);
    lv_style_set_arc_color(st + ARC, nn_color(t->spinner_fg));
    lv_style_set_arc_opa(st + ARC, LV_OPA_COVER);
}
lv_obj_t *nn_spinner_create_sized(lv_obj_t *parent, nn_spinner_size_t size)
{
    nn_ui_register_styles(styles);
    lv_obj_t *o = nn_spinner_create(parent);
    lv_obj_add_style(o, st + size, LV_PART_MAIN);
    lv_obj_add_style(o, st + ARC, LV_PART_INDICATOR);
    nn_spinner_set_spinning(o, true);
    return o;
}
