#include "nn_content_words.h"
#include "nn_content_font.h"

lv_obj_t *nn_content_label(lv_obj_t *widget)
{
    for (int32_t i = 0; i < (int32_t)lv_obj_get_child_count(widget); i++) {
        lv_obj_t *child = lv_obj_get_child(widget, i);
        if (lv_obj_check_type(child, &lv_label_class) && *lv_label_get_text(child)) return child;
    }
    return NULL;
}

void nn_content_words(lv_obj_t *label, int32_t size, uint16_t weight)
{
    if (!label) return;
    const lv_font_t *font = nn_content_font(size, weight);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_translate_y(label, nn_content_font_center_shift(font), 0);
}

void nn_content_button(lv_obj_t *button)
{
    const nn_tokens_t *t = nn_ui_tokens();
    nn_content_words(nn_content_label(button), t->button_font_size, t->button_font_weight);
}

void nn_content_dialog(lv_obj_t *dialog)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *panel = lv_obj_get_child(dialog, 0), *actions = lv_obj_get_child(panel, -1);
    lv_obj_t *title = lv_obj_get_child(lv_obj_get_child(panel, 0), 1), *body = lv_obj_get_child(panel, 1);
    lv_obj_set_style_text_font(title, nn_content_font(t->dialog_title_size, t->font_weight_semibold), 0);
    lv_obj_set_style_text_font(body, nn_content_font(t->dialog_body_size, t->font_weight_regular), 0);
    for (int i = 0; i < 2; i++) nn_content_button(lv_obj_get_child(actions, i));
}
