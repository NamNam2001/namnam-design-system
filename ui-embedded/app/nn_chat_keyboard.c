#include "nn_chat_keyboard.h"
#include "nn_content_font.h"
#include "nn_parts.h"
#include <string.h>

enum { FIELD, TEXT, CURSOR, BOARD, KEY, PRESS, FOCUS, DISABLED, STYLES };
static lv_style_t st[STYLES];
static bool ready;

/* Centers one line of this font in the field. */
static int32_t field_inset(const nn_tokens_t *t, const lv_font_t *font)
{
    return (t->input_height - lv_font_get_line_height(font)) / 2 - t->stroke_border;
}

static void styles(const nn_tokens_t *t)
{
    nn_styles(st, STYLES, &ready);
    nn_surface(st + FIELD, t->input_bg, t->input_radius);
    lv_style_set_border_width(st + FIELD, t->stroke_border);
    lv_style_set_border_color(st + FIELD, nn_color(t->input_border));
    const lv_font_t *font = nn_ui_font(NN_FONT_TEXT, t->input_font_size, t->font_weight_regular);
    lv_style_set_text_color(st + TEXT, nn_color(t->input_fg));
    lv_style_set_text_font(st + TEXT, font);
    lv_style_set_pad_hor(st + FIELD, t->input_padding_x);
    lv_style_set_pad_ver(st + TEXT, field_inset(t, font));
    lv_style_set_pad_right(st + TEXT, t->stroke_focus);
    lv_style_set_border_side(st + CURSOR, LV_BORDER_SIDE_LEFT);
    lv_style_set_border_width(st + CURSOR, t->stroke_focus);
    lv_style_set_border_color(st + CURSOR, nn_color(t->focus_ring));

    nn_surface(st + BOARD, t->keyboard_bg, 0);
    lv_style_set_pad_gap(st + BOARD, t->keyboard_gap);
    nn_surface(st + KEY, t->keyboard_key_bg, t->keyboard_key_radius);
    lv_style_set_border_width(st + KEY, t->stroke_border);
    lv_style_set_border_color(st + KEY, nn_color(t->keyboard_key_border));
    lv_style_set_text_color(st + KEY, nn_color(t->keyboard_key_fg));
    lv_style_set_text_font(st + KEY, nn_ui_font(NN_FONT_TEXT, t->keyboard_key_size, t->keyboard_label_weight));
    lv_style_set_bg_color(st + PRESS, nn_color_over(t->keyboard_state_layer, t->keyboard_key_bg,
                                                   t->opacity_state_pressed));
    lv_style_set_border_width(st + FOCUS, t->stroke_focus);
    lv_style_set_border_color(st + FOCUS, nn_color(t->focus_ring));
    lv_style_set_text_opa(st + DISABLED, t->keyboard_disabled_opacity);
}

lv_obj_t *nn_chat_keyboard_field(lv_obj_t *parent, const char *initial, unsigned limit, bool secret)
{
    nn_ui_register_styles(styles);
    /* Clip the moving label inside a fixed inset even at the end of a long URL. */
    lv_obj_t *frame = nn_stack(parent, LV_FLEX_FLOW_ROW);
    lv_obj_add_style(frame, st + FIELD, LV_PART_MAIN);
    lv_obj_set_flex_grow(frame, 1);
    lv_obj_set_height(frame, nn_ui_tokens()->input_height);
    lv_obj_t *field = lv_textarea_create(frame);
    lv_obj_remove_style_all(field);
    lv_obj_add_style(field, st + TEXT, LV_PART_MAIN);
    lv_obj_add_style(field, st + CURSOR, LV_PART_CURSOR);
    lv_obj_add_style(field, st + FOCUS, LV_STATE_FOCUS_KEY);
    lv_obj_add_style(field, st + DISABLED, LV_STATE_DISABLED);
    lv_textarea_set_one_line(field, true);
    lv_obj_set_size(field, lv_pct(100), lv_pct(100));
    lv_obj_set_scroll_dir(field, LV_DIR_HOR);
    lv_textarea_set_max_length(field, limit);
    lv_textarea_set_password_bullet(field, "*");
    lv_textarea_set_password_show_time(field, 0);
    lv_textarea_set_password_mode(field, secret);
    lv_textarea_set_text(field, initial);
    lv_obj_set_scrollbar_mode(field, LV_SCROLLBAR_MODE_OFF);
    return field;
}

void nn_chat_keyboard_field_content(lv_obj_t *field)
{
    const nn_tokens_t *t = nn_ui_tokens();
    const lv_font_t *font = nn_content_font(t->input_font_size, t->font_weight_regular);
    lv_obj_set_style_text_font(field, font, 0);
    lv_obj_set_style_pad_ver(field, field_inset(t, font), 0);
}

#define END_ROW "\n"
#define DEL LV_SYMBOL_BACKSPACE
#define SPACE " "
static const char *const lower[] = {
    "q","w","e","r","t","y","u","i","o","p",END_ROW,
    "a","s","d","f","g","h","j","k","l",END_ROW,
    LV_SYMBOL_UP,"z","x","c","v","b","n","m",DEL,END_ROW,
    "123","@",".",SPACE,"/","-",LV_SYMBOL_LEFT,LV_SYMBOL_RIGHT,""
};
static const char *const upper[] = {
    "Q","W","E","R","T","Y","U","I","O","P",END_ROW,
    "A","S","D","F","G","H","J","K","L",END_ROW,
    LV_SYMBOL_DOWN,"Z","X","C","V","B","N","M",DEL,END_ROW,
    "123","@",".",SPACE,"/","-",LV_SYMBOL_LEFT,LV_SYMBOL_RIGHT,""
};
static const char *const numbers[] = {
    "1","2","3","4","5","6","7","8","9","0",END_ROW,
    "!","@","#","$","%","^","&","*","(",")",END_ROW,
    "-","_","+", "=",":",";","?","/","\\",DEL,END_ROW,
    "abc","#+=",",",SPACE,".","~",LV_SYMBOL_LEFT,LV_SYMBOL_RIGHT,""
};
static const char *const symbols[] = {
    "1","2","3","4","5","6","7","8","9","0",END_ROW,
    "[","]","{","}","<",">","|","~","'","\"",END_ROW,
    "\x60","_","+", "=",":",";","?","/","\\",DEL,END_ROW,
    "abc","123",",",SPACE,".","@",LV_SYMBOL_LEFT,LV_SYMBOL_RIGHT,""
};

typedef struct {
    lv_obj_t *field;
    const char *space;
    bool enter;
    const char *map[sizeof numbers / sizeof *numbers + 1];
} keys_t;

static void layout(lv_obj_t *board, keys_t *k, const char *const *map)
{
    unsigned i = 0, id = 0, space = 0;
    for (; *map[i]; i++) {
        k->map[i] = map[i];
        if (!strcmp(map[i], END_ROW)) continue;
        if (!strcmp(map[i], SPACE)) {
            k->map[i] = k->space;
            space = id;
        }
        id++;
    }
    if (k->enter) k->map[i++] = "Enter";
    k->map[i] = "";
    lv_buttonmatrix_set_map(board, k->map);
    lv_buttonmatrix_set_button_width(board, space, 3);
    lv_buttonmatrix_set_button_ctrl_all(board, LV_BUTTONMATRIX_CTRL_CLICK_TRIG | LV_BUTTONMATRIX_CTRL_NO_REPEAT);
}

static void key(lv_event_t *event)
{
    keys_t *k = lv_event_get_user_data(event);
    if (lv_event_get_code(event) == LV_EVENT_DELETE) {
        lv_free(k);
        return;
    }
    lv_obj_t *board = lv_event_get_target_obj(event);
    uint32_t id = lv_buttonmatrix_get_selected_button(board);
    if (id == LV_BUTTONMATRIX_BUTTON_NONE) return;
    const char *ch = lv_buttonmatrix_get_button_text(board, id);
    if (!ch) return;
    if (!strcmp(ch, LV_SYMBOL_UP)) layout(board, k, upper);
    else if (!strcmp(ch, LV_SYMBOL_DOWN) || !strcmp(ch, "abc")) layout(board, k, lower);
    else if (!strcmp(ch, "123")) layout(board, k, numbers);
    else if (!strcmp(ch, "#+=")) layout(board, k, symbols);
    else if (!strcmp(ch, DEL)) lv_textarea_delete_char(k->field);
    else if (!strcmp(ch, LV_SYMBOL_LEFT)) lv_textarea_cursor_left(k->field);
    else if (!strcmp(ch, LV_SYMBOL_RIGHT)) lv_textarea_cursor_right(k->field);
    else if (!strcmp(ch, "Enter")) lv_obj_send_event(k->field, LV_EVENT_READY, NULL);
    else lv_textarea_add_text(k->field, !strcmp(ch, k->space) ? SPACE : ch);
}

static lv_obj_t *create(lv_obj_t *parent, lv_obj_t *field, const char *space, bool enter)
{
    nn_ui_register_styles(styles);
    keys_t *k = lv_malloc_zeroed(sizeof *k);
    if (!k) return NULL;
    k->field = field;
    k->space = space;
    k->enter = enter;
    lv_obj_t *board = lv_buttonmatrix_create(parent);
    lv_obj_remove_style_all(board);
    lv_obj_add_style(board, st + BOARD, LV_PART_MAIN);
    lv_obj_add_style(board, st + KEY, LV_PART_ITEMS);
    lv_obj_add_style(board, st + PRESS, (lv_style_selector_t)LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_add_style(board, st + FOCUS, (lv_style_selector_t)LV_PART_ITEMS | LV_STATE_FOCUS_KEY);
    lv_obj_add_style(board, st + DISABLED, (lv_style_selector_t)LV_PART_ITEMS | LV_STATE_DISABLED);
    lv_obj_set_width(board, lv_pct(100));
    const nn_tokens_t *t = nn_ui_tokens();
    int32_t rows = 4;
    lv_obj_set_height(board, rows * t->keyboard_key_height + (rows - 1) * t->keyboard_gap);
    layout(board, k, lower);
    lv_obj_add_event_cb(board, key, LV_EVENT_VALUE_CHANGED, k);
    lv_obj_add_event_cb(board, key, LV_EVENT_DELETE, k);
    return board;
}

lv_obj_t *nn_chat_keyboard_create(lv_obj_t *parent, lv_obj_t *field, const char *space)
{
    return create(parent, field, space, false);
}

lv_obj_t *nn_chat_keyboard_create_with_enter(lv_obj_t *parent, lv_obj_t *field, const char *space)
{
    return create(parent, field, space, true);
}
