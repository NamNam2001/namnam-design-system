#include "nn_game_pad.h"
#include "nn_chat_copy.h"
#include "nn_content_font.h"
#include "nn_content_words.h"
#include "nn_parts.h"

LV_FONT_DECLARE(nn_font_game_44);

struct nn_game_pad {
    bool vi;
    lv_obj_t *root;
    lv_obj_t *caps[NN_GAME_KEY_COUNT], *exit_label;
    nn_game_pad_key_t keys[NN_GAME_KEY_COUNT];
};

enum { SIDE, PICTURE, OPENING, CAP, CAP_ROUND, CAP_DOWN, SYMBOL, OK, WORDS, N_STYLES };
enum { BUILD_BYTES = 16 * 1024 }; /* More than all objects of the screen take. */
static lv_style_t *st;

static void styles(const nn_tokens_t *t)
{
    if (!nn_style_array(&st, N_STYLES)) return;
    nn_surface(st + SIDE, t->bg_canvas, 0);
    nn_surface(st + PICTURE, t->bg_scrim, 0);
    nn_type(st + OPENING, t->type_body_size, t->font_weight_regular, t->type_body_line_height, t->on_accent);
    nn_surface(st + CAP, t->bg_surface_2, t->radius_md);
    lv_style_set_border_width(st + CAP, t->stroke_border);
    lv_style_set_border_color(st + CAP, nn_color(t->border_strong));
    lv_style_set_text_color(st + CAP, nn_color(t->text_primary));
    lv_style_set_radius(st + CAP_ROUND, t->radius_pill);
    lv_style_set_bg_color(st + CAP_DOWN, nn_color(t->accent_default));
    lv_style_set_border_color(st + CAP_DOWN, nn_color(t->accent_default));
    lv_style_set_text_color(st + CAP_DOWN, nn_color(t->on_accent));
    lv_style_set_text_font(st + SYMBOL, &nn_font_game_44);
    lv_style_set_text_font(st + OK, nn_content_font(t->type_title_size, t->font_weight_semibold));
    lv_style_set_text_font(st + WORDS, nn_content_font(t->type_caption_size, t->font_weight_medium));
}

/* ---- where the keys are ---- */

static lv_area_t box(int32_t x, int32_t y, int32_t width, int32_t height)
{
    return (lv_area_t){ x, y, x + width - 1, y + height - 1 };
}

static void place(nn_game_pad_t *pad, nn_game_key_t key, lv_area_t draw, lv_area_t touch)
{
    pad->keys[key] = (nn_game_pad_key_t){ key, draw, touch };
}

/* Both sides have the same rows: a bar at the bottom, and the thumb in the middle of the height. The right side has EXIT
 * at the top, away from both thumbs. x and width of every area are even, for hosts that copy two pixels at a time. */
static bool layout(nn_game_pad_t *pad, int32_t width, int32_t height)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const int32_t side = (width - NN_GAME_PICTURE_WIDTH) / 2, right = width - side, middle = side / 2;
    const int32_t cap = t->control_height_sm + t->space_2xs, fire = 2 * cap;
    const int32_t bar = t->space_2xl, soft = t->control_height_lg + t->space_xl, exit = 2 * t->control_height_lg;
    const int32_t edge = t->space_xs, center = height / 2;
    const int32_t thumb_end = center + 3 * cap / 2 + t->space_lg; /* Below this a finger means the bar. */
    const int32_t exit_end = edge + bar + edge;
    if (side < 3 * cap || side % 2 || middle % 2 || height < NN_GAME_PICTURE_HEIGHT) return false;

    const int32_t x = middle - cap / 2, y = center - cap / 2, bar_y = height - edge - bar;
    place(pad, NN_GAME_KEY_UP, box(x, y - cap, cap, cap), box(0, 0, side, y));
    place(pad, NN_GAME_KEY_DOWN, box(x, y + cap, cap, cap), box(0, y + cap, side, thumb_end - y - cap));
    place(pad, NN_GAME_KEY_LEFT, box(x - cap, y, cap, cap), box(0, 0, x, thumb_end));
    place(pad, NN_GAME_KEY_RIGHT, box(x + cap, y, cap, cap), box(x + cap, 0, side - x - cap, thumb_end));
    place(pad, NN_GAME_KEY_SOFT_LEFT, box(middle - soft / 2, bar_y, soft, bar), box(0, thumb_end, side, height - thumb_end));

    const int32_t fire_y = exit_end + t->space_sm;
    place(pad, NN_GAME_KEY_FIRE, box(right + middle - fire / 2, center - fire / 2, fire, fire),
          box(right, fire_y, side, thumb_end - fire_y));
    place(pad, NN_GAME_KEY_SOFT_RIGHT, box(right + middle - soft / 2, bar_y, soft, bar),
          box(right, thumb_end, side, height - thumb_end));
    place(pad, NN_GAME_KEY_EXIT, box(right + middle - exit / 2, edge, exit, bar), box(right, 0, side, exit_end));
    return true;
}

/* ---- building ---- */

static lv_obj_t *plain(lv_obj_t *parent, lv_area_t area, int style)
{
    lv_obj_t *obj = lv_obj_create(parent);
    if (!obj) return NULL;
    lv_obj_remove_style_all(obj);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_pos(obj, area.x1, area.y1);
    lv_obj_set_size(obj, lv_area_get_width(&area), lv_area_get_height(&area));
    lv_obj_add_style(obj, st + style, 0);
    return obj;
}

static lv_obj_t *face(lv_obj_t *cap, const char *text, int style)
{
    lv_obj_t *label = lv_label_create(cap);
    if (!label) return NULL;
    lv_obj_remove_style_all(label);
    lv_obj_add_style(label, st + style, 0);
    lv_label_set_text_static(label, text);
    lv_obj_center(label);
    if (style != SYMBOL)
        lv_obj_set_style_translate_y(label, nn_content_font_center_shift(lv_obj_get_style_text_font(label, 0)), 0);
    return label;
}

static bool build_key(nn_game_pad_t *pad, nn_game_key_t key)
{
    static const char *const symbols[NN_GAME_KEY_COUNT] = {
        [NN_GAME_KEY_UP] = u8"\ue316", [NN_GAME_KEY_DOWN] = u8"\ue313",
        [NN_GAME_KEY_LEFT] = u8"\ue314", [NN_GAME_KEY_RIGHT] = u8"\ue315",
        [NN_GAME_KEY_SOFT_LEFT] = u8"\uf108", [NN_GAME_KEY_SOFT_RIGHT] = u8"\uf108",
    };
    const lv_area_t draw = pad->keys[key].draw;
    /* The background of the side is part of the key, so that its picture has opaque corners. */
    lv_obj_t *base = plain(pad->root, draw, SIDE);
    lv_obj_t *cap = base ? plain(base, box(0, 0, lv_area_get_width(&draw), lv_area_get_height(&draw)), CAP) : NULL;
    if (!cap) return false;
    if (key == NN_GAME_KEY_FIRE) lv_obj_add_style(cap, st + CAP_ROUND, 0);
    lv_obj_add_style(cap, st + CAP_DOWN, LV_STATE_PRESSED);
    pad->caps[key] = cap;
    if (symbols[key]) return face(cap, symbols[key], SYMBOL);
    if (key == NN_GAME_KEY_FIRE) return face(cap, "OK", OK);
    pad->exit_label = face(cap, bot_copy[DESK_GAMEEXIT][pad->vi], WORDS);
    return pad->exit_label;
}

static bool build(nn_game_pad_t *pad, int32_t width, int32_t height)
{
    lv_obj_t *picture = plain(pad->root, box((width - NN_GAME_PICTURE_WIDTH) / 2, 0, NN_GAME_PICTURE_WIDTH, height), PICTURE);
    if (!picture || !face(picture, bot_copy[DESK_GAMEOPENING][pad->vi], OPENING)) return false;
    for (int key = 0; key < NN_GAME_KEY_COUNT; key++)
        if (!build_key(pad, (nn_game_key_t)key)) return false;
    return true;
}

/* LVGL stops or fails inside when it has no memory for a style of an object, so the memory must be there before. */
static bool has_memory(void)
{
    void *room = lv_malloc(BUILD_BYTES);
    lv_free(room);
    return room != NULL;
}

static void release(lv_event_t *event) { lv_free(lv_event_get_user_data(event)); }

nn_game_pad_t *nn_game_pad_create(lv_obj_t *parent, bool vi)
{
    lv_display_t *display = lv_obj_get_display(parent);
    const int32_t width = lv_display_get_horizontal_resolution(display), height = lv_display_get_vertical_resolution(display);
    nn_game_pad_t *pad = lv_malloc_zeroed(sizeof(*pad));
    if (!pad) return NULL;
    nn_ui_register_styles(styles);
    if (nn_style_table_blank(st) || !layout(pad, width, height) || !has_memory()) {
        lv_free(pad);
        return NULL;
    }
    pad->vi = vi;
    pad->root = plain(parent, box(0, 0, width, height), SIDE);
    if (!pad->root || !lv_obj_add_event_cb(pad->root, release, LV_EVENT_DELETE, pad)) {
        if (pad->root) lv_obj_delete(pad->root);
        lv_free(pad);
        return NULL;
    }
    lv_obj_add_flag(pad->root, LV_OBJ_FLAG_FLOATING | LV_OBJ_FLAG_CLICKABLE); /* Takes what LVGL still sees of the touch. */
    if (build(pad, width, height)) return pad;
    lv_obj_delete(pad->root); /* This releases the pad. */
    return NULL;
}

lv_obj_t *nn_game_pad_root(const nn_game_pad_t *pad) { return pad->root; }
const nn_game_pad_key_t *nn_game_pad_keys(const nn_game_pad_t *pad) { return pad->keys; }

/* ---- pictures ---- */

#if LV_USE_SNAPSHOT
static void set_look(nn_game_pad_t *pad, nn_game_key_t key, nn_game_look_t look)
{
    lv_obj_set_state(pad->caps[key], LV_STATE_PRESSED, look != NN_GAME_LOOK_RELEASED);
    if (key == NN_GAME_KEY_EXIT)
        lv_label_set_text_static(pad->exit_label, bot_copy[look == NN_GAME_LOOK_HOLD ? DESK_GAMEHOLD : DESK_GAMEEXIT][pad->vi]);
}

bool nn_game_pad_picture(nn_game_pad_t *pad, nn_game_key_t key, nn_game_look_t look, uint16_t *pixels, size_t bytes)
{
    if (!pixels || (unsigned)key >= NN_GAME_KEY_COUNT || (unsigned)look >= NN_GAME_LOOK_COUNT) return false;
    if (look == NN_GAME_LOOK_HOLD && key != NN_GAME_KEY_EXIT) return false;
    const lv_area_t *draw = &pad->keys[key].draw;
    const uint32_t width = (uint32_t)lv_area_get_width(draw), height = (uint32_t)lv_area_get_height(draw);
    const uint32_t stride = width * sizeof(*pixels);
    if (bytes < (size_t)stride * height) return false;
    /* LVGL picks the stride of a snapshot. A build that pads its rows cannot make these pictures. */
    if (lv_draw_buf_width_to_stride(width, LV_COLOR_FORMAT_RGB565) != stride) return false;
    lv_draw_buf_t buffer;
    if (lv_draw_buf_init(&buffer, width, height, LV_COLOR_FORMAT_RGB565, stride, pixels, stride * height) != LV_RESULT_OK)
        return false;
    /* The screen keeps the released look, so it must not redraw for a picture. */
    lv_display_t *display = lv_obj_get_display(pad->root);
    lv_display_enable_invalidation(display, false);
    set_look(pad, key, look);
    const lv_result_t result =
        lv_snapshot_take_to_draw_buf(lv_obj_get_parent(pad->caps[key]), LV_COLOR_FORMAT_RGB565, &buffer);
    set_look(pad, key, NN_GAME_LOOK_RELEASED);
    lv_obj_update_layout(pad->root);
    lv_display_enable_invalidation(display, true);
    return result == LV_RESULT_OK;
}
#else
bool nn_game_pad_picture(nn_game_pad_t *pad, nn_game_key_t key, nn_game_look_t look, uint16_t *pixels, size_t bytes)
{
    LV_UNUSED(pad); LV_UNUSED(key); LV_UNUSED(look); LV_UNUSED(pixels); LV_UNUSED(bytes);
    LV_LOG_ERROR("the game keys need LV_USE_SNAPSHOT");
    return false;
}
#endif
