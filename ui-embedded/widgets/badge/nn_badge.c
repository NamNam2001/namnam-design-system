#include "nn_badge.h"
#include "nn_ui.h"

static lv_style_t base;
static lv_style_t tones[NN_BADGE_TONE_COUNT];
static bool ready;

static void build_styles(const nn_tokens_t * t)
{
    if(ready) lv_style_reset(&base); else lv_style_init(&base);
    const lv_font_t * font = nn_ui_font(NN_FONT_TEXT, t->badge_font_size, t->badge_font_weight);
    int32_t top;
    nn_line_box(font, t->badge_height, &top, NULL);
    lv_style_set_height(&base, t->badge_height);
    lv_style_set_min_width(&base, nn_square_width(t, t->badge_height));
    lv_style_set_pad_left(&base, t->badge_padding_x);
    lv_style_set_pad_right(&base, t->badge_padding_x);
    lv_style_set_pad_top(&base, top);
    lv_style_set_radius(&base, t->badge_radius);
    lv_style_set_text_font(&base, font);
    lv_style_set_text_align(&base, LV_TEXT_ALIGN_CENTER);
    lv_style_set_bg_opa(&base, LV_OPA_COVER);

    const uint32_t bg[] = { t->badge_neutral_bg, t->badge_accent_bg, t->badge_critical_bg };
    const uint32_t fg[] = { t->badge_neutral_fg, t->badge_accent_fg, t->badge_critical_fg };
    for(size_t i = 0; i < NN_BADGE_TONE_COUNT; i++) {
        if(ready) lv_style_reset(&tones[i]); else lv_style_init(&tones[i]);
        lv_style_set_bg_color(&tones[i], nn_color(bg[i]));
        lv_style_set_text_color(&tones[i], nn_color(fg[i]));
    }
    ready = true;
}

lv_obj_t * nn_badge_create(lv_obj_t * parent)
{
    nn_ui_register_styles(build_styles);
    lv_obj_t * badge = lv_label_create(parent);
    lv_obj_remove_style_all(badge);
    lv_obj_set_clickable(badge, false);
    lv_obj_add_style(badge, &base, LV_PART_MAIN);
    lv_obj_add_style(badge, &tones[NN_BADGE_TONE_NEUTRAL], LV_PART_MAIN);
    nn_badge_set_text(badge, NULL);
    return badge;
}

void nn_badge_set_tone(lv_obj_t * badge, nn_badge_tone_t tone)
{
    if((unsigned)tone >= NN_BADGE_TONE_COUNT) tone = NN_BADGE_TONE_NEUTRAL;
    for(size_t i = 0; i < NN_BADGE_TONE_COUNT; i++) lv_obj_remove_style(badge, &tones[i], LV_PART_MAIN);
    lv_obj_add_style(badge, &tones[tone], LV_PART_MAIN);
}

void nn_badge_set_text(lv_obj_t * badge, const char * text)
{
    lv_label_set_text(badge, text == NULL ? "" : text);
    lv_obj_set_hidden(badge, text == NULL || *text == '\0');
}

void nn_badge_set_count(lv_obj_t * badge, int32_t count, int32_t max)
{
    if(count <= 0) {
        nn_badge_set_text(badge, NULL);
        return;
    }
    char text[sizeof("-2147483648+")];
    if(max <= 0) max = NN_BADGE_DEFAULT_MAX;
    int32_t length = nn_format_number(text, sizeof(text), LV_MIN(count, max), 0);
    if(count > max && length >= 0 && (size_t)length + 1 < sizeof(text)) {
        text[length] = '+';
        text[length + 1] = '\0';
    }
    nn_badge_set_text(badge, text);
}
