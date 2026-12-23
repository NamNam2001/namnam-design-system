/* The Caro screen: board on the left, everything else beside it. The host owns the game. */
#include "nn_caro_app.h"
#include "nn_app_header.h"
#include "nn_button.h"
#include "nn_caro_aim.h"
#include "nn_caro_board.h"
#include "nn_content_font.h"
#include "nn_dialog.h"
#include "nn_parts.h"
#include "nn_segmented.h"
#include "nn_spinner.h"

enum { SECONDS_PER_MINUTE = 60, MINUTES_PER_HOUR = 60, HOURS_PER_DAY = 24 };
enum { PAGE, HEADER, TITLE, CAPTION, MARK_X, MARK_O, N_STYLES };
static lv_style_t *st;

struct nn_caro_app {
    nn_caro_config_t config;
    nn_caro_state_t state;
    nn_caro_aim_t aim;
    nn_model_media_device_t device;
    bool waiting; /* A move was sent and no state has come since. */
    /* All of these are gone while the screen is hidden, except the root. */
    lv_obj_t *root, *board, *title, *hint, *spinner, *play, *undo, *fresh, *levels, *wins, *losses, *time, *network;
    lv_obj_t *dialog;
};

static const char *copy(const nn_caro_app_t *app, const char *en, const char *vi) { return app->config.vi ? vi : en; }

/* Vietnamese words come from the bundled faces when the product font lacks the letters. */
static void words_style(lv_style_t *style, int32_t size, uint16_t weight, int32_t line, uint32_t color)
{
    const lv_font_t *font = nn_content_font(size, weight);
    int32_t top, bottom;
    nn_line_box(font, line, &top, &bottom);
    lv_style_set_text_font(style, font);
    lv_style_set_text_color(style, nn_color(color));
    lv_style_set_pad_top(style, top);
    lv_style_set_pad_bottom(style, bottom);
}

static void styles(const nn_tokens_t *t)
{
    if (!nn_style_array(&st, N_STYLES)) return;
    /* A disabled button has the colour of the canvas in the light theme, so the page is one step up. */
    nn_surface(st + PAGE, t->bg_surface_1, 0);
    nn_surface(st + HEADER, t->bg_canvas, 0);
    words_style(st + TITLE, t->type_title_size, t->font_weight_semibold, t->type_title_line_height, t->text_primary);
    words_style(st + CAPTION, t->type_caption_size, t->font_weight_regular, t->type_caption_line_height, t->text_secondary);
    const int marks[] = { MARK_X, MARK_O };
    for (int i = 0; i < 2; i++) {
        words_style(st + marks[i], t->type_body_size, t->font_weight_semibold, t->type_body_line_height,
                    i ? t->caro_board_o : t->caro_board_x);
    }
}

static void send(nn_caro_app_t *app, nn_caro_intent_kind_t kind, int16_t cell, nn_caro_level_t level)
{
    const nn_caro_intent_t intent = { .kind = kind, .cell = cell, .level = level };
    if (app->config.send) app->config.send(app->config.ctx, app, &intent);
}

static void request(nn_caro_app_t *app, nn_caro_intent_kind_t kind) { send(app, kind, NN_CARO_NONE, app->state.level); }

/* ---- painting: every function changes only what is new ---- */

static void count(lv_obj_t *label, const char *who, uint32_t value)
{
    char text[48];
    lv_snprintf(text, sizeof(text), "%s %" LV_PRIu32, who, value);
    nn_text_set(label, text);
}

static void paint_words(nn_caro_app_t *app)
{
    static const struct {
        const char *title[2], *hint[2];
    } texts[] = {
        [NN_CARO_LOADING] = { { "Opening the game", u8"\u0110ang m\u1edf v\u00e1n c\u1edd" }, { "", "" } },
        [NN_CARO_YOUR_TURN] = { { "Your turn", u8"\u0110\u1ebfn l\u01b0\u1ee3t b\u1ea1n" },
                                { "Tap a cell to choose it", u8"Ch\u1ea1m m\u1ed9t \u00f4 \u0111\u1ec3 ch\u1ecdn" } },
        [NN_CARO_THINKING] = { { "Machine is thinking", u8"M\u00e1y \u0111ang ngh\u0129" }, { "", "" } },
        [NN_CARO_WON] = { { "You won", u8"B\u1ea1n th\u1eafng" },
                          { "New game to play again", u8"B\u1ea5m V\u00e1n m\u1edbi \u0111\u1ec3 ch\u01a1i ti\u1ebfp" } },
        [NN_CARO_LOST] = { { "The machine won", u8"M\u00e1y th\u1eafng" },
                           { "New game to play again", u8"B\u1ea5m V\u00e1n m\u1edbi \u0111\u1ec3 ch\u01a1i ti\u1ebfp" } },
        [NN_CARO_DRAW] = { { "Draw", u8"H\u00f2a" },
                           { "New game to play again", u8"B\u1ea5m V\u00e1n m\u1edbi \u0111\u1ec3 ch\u01a1i ti\u1ebfp" } },
        [NN_CARO_FAILED] = { { "Machine cannot play", u8"M\u00e1y kh\u00f4ng ch\u01a1i \u0111\u01b0\u1ee3c" },
                             { "New game to try again", u8"B\u1ea5m V\u00e1n m\u1edbi \u0111\u1ec3 th\u1eed l\u1ea1i" } },
    };
    const nn_caro_state_t *s = &app->state;
    const bool busy = s->phase == NN_CARO_THINKING || s->phase == NN_CARO_LOADING;
    nn_text_set(app->title, texts[s->phase].title[app->config.vi]);
    nn_text_set(app->hint, app->waiting ? "" : app->aim.cell == NN_CARO_NONE ? texts[s->phase].hint[app->config.vi] :
        copy(app, "Tap it again or press Play", u8"Ch\u1ea1m l\u1ea7n n\u1eefa ho\u1eb7c b\u1ea5m \u0110\u00e1nh"));
    if (busy == lv_obj_is_hidden(app->spinner)) {
        if (busy) nn_spinner_set_stepping(app->spinner);
        else nn_spinner_set_spinning(app->spinner, false);
    }
    count(app->wins, copy(app, "You won", u8"B\u1ea1n th\u1eafng"), s->wins);
    count(app->losses, copy(app, "Machine won", u8"M\u00e1y th\u1eafng"), s->losses);
}

static void paint_controls(nn_caro_app_t *app)
{
    const nn_caro_state_t *s = &app->state;
    const bool loading = s->phase == NN_CARO_LOADING;
    lv_obj_set_state(app->play, LV_STATE_DISABLED, app->aim.cell == NN_CARO_NONE || app->waiting);
    lv_obj_set_state(app->undo, LV_STATE_DISABLED, loading || !s->can_undo);
    lv_obj_set_state(app->fresh, LV_STATE_DISABLED, loading);
    const nn_button_variant_t next = nn_caro_over(s) || s->phase == NN_CARO_FAILED ? NN_BUTTON_VARIANT_PRIMARY :
                                                                                  NN_BUTTON_VARIANT_SECONDARY;
    if (nn_button_get_variant(app->fresh) != next) nn_button_set_variant(app->fresh, next);
    for (int i = 0; i < NN_CARO_LEVEL_COUNT; i++) lv_obj_set_state(lv_obj_get_child(app->levels, i), LV_STATE_DISABLED, loading);
    /* No level is known before the first state. */
    const int32_t level = loading ? -1 : (int32_t)s->level;
    bool stale = false;
    for (int32_t i = 0; i < NN_CARO_LEVEL_COUNT; i++)
        stale |= lv_obj_has_state(lv_obj_get_child(app->levels, i), LV_STATE_CHECKED) != (i == level);
    if (stale) nn_segmented_select(app->levels, level, false);
}

static void paint(nn_caro_app_t *app)
{
    if (!app->board) return;
    nn_caro_board_set(app->board, &app->state);
    nn_caro_board_aim(app->board, app->aim.cell);
    paint_words(app);
    paint_controls(app);
}

static void paint_header(nn_caro_app_t *app)
{
    if (!app->time) return;
    char time[8] = "--:--";
    if (app->device.has_now_s) {
        const int64_t minutes = (int64_t)(app->device.now_s / SECONDS_PER_MINUTE) + app->device.utc_offset_minutes;
        lv_snprintf(time, sizeof(time), "%02d:%02d", (int)(minutes / MINUTES_PER_HOUR % HOURS_PER_DAY),
                    (int)(minutes % MINUTES_PER_HOUR));
    }
    nn_text_set(app->time, time);
    nn_app_header_set_network(app->network, app->device.online ? NULL : copy(app, "Offline", u8"Ngo\u1ea1i tuy\u1ebfn"), NULL);
}

/* ---- input ---- */

static void play(nn_caro_app_t *app)
{
    const int16_t cell = app->aim.cell;
    if (cell == NN_CARO_NONE || app->waiting || app->state.phase != NN_CARO_YOUR_TURN) return;
    app->waiting = true; /* Before the call, which may answer at once. */
    paint(app);
    send(app, NN_CARO_PLACE, cell, app->state.level);
}

static void touch(lv_event_t *event)
{
    nn_caro_app_t *app = lv_event_get_user_data(event);
    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_PRESS_LOST) nn_caro_aim_cancel(&app->aim);
    else if (code == LV_EVENT_RELEASED) {
        if (nn_caro_aim_release(&app->aim)) {
            play(app);
            return;
        }
    } else if (code == LV_EVENT_PRESSED || code == LV_EVENT_PRESSING) {
        lv_indev_t *input = lv_event_get_indev(event);
        if (!input || app->state.phase != NN_CARO_YOUR_TURN || app->waiting) return;
        lv_point_t point;
        lv_indev_get_point(input, &point);
        const int16_t cell = nn_caro_board_pick(app->board, &point);
        if (code == LV_EVENT_PRESSED) nn_caro_aim_press(&app->aim, cell);
        else nn_caro_aim_move(&app->aim, cell);
        nn_caro_aim_under(&app->aim, nn_caro_board_cell_at(app->board, &point));
    } else return;
    paint(app);
}

/* Undo and New game: the aim belongs to the position that goes away. */
static void change_game(nn_caro_app_t *app, nn_caro_intent_kind_t kind)
{
    nn_caro_aim_clear(&app->aim);
    paint(app);
    request(app, kind);
}

static void close_dialog(nn_caro_app_t *app)
{
    lv_obj_t *dialog = app->dialog;
    app->dialog = NULL;
    if (dialog) nn_dialog_close(dialog);
}

static void answered(nn_dialog_result_t result, void *context)
{
    nn_caro_app_t *app = context;
    app->dialog = NULL;
    if (result == NN_DIALOG_RESULT_CONFIRMED) change_game(app, NN_CARO_NEW_GAME);
}

static lv_obj_t *label_of(lv_obj_t *button)
{
    for (int32_t i = 0; i < (int32_t)lv_obj_get_child_count(button); i++) {
        lv_obj_t *child = lv_obj_get_child(button, i);
        if (lv_obj_check_type(child, &lv_label_class) && *lv_label_get_text(child)) return child;
    }
    return NULL;
}

/* The words of a control, in the faces that have every Vietnamese letter. */
static void content_words(lv_obj_t *label, int32_t size, uint16_t weight)
{
    if (!label) return;
    const lv_font_t *font = nn_content_font(size, weight);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_translate_y(label, nn_content_font_center_shift(font), 0);
}

static void button_words(const nn_caro_app_t *app, lv_obj_t *button)
{
    const nn_tokens_t *t = nn_ui_tokens();
    if (app->config.vi) content_words(label_of(button), t->button_font_size, t->button_font_weight);
}

static void ask_new(nn_caro_app_t *app)
{
    const nn_dialog_config_t config = {
        .title = copy(app, "Leave this game?", u8"B\u1ecf v\u00e1n \u0111ang ch\u01a1i?"),
        .body = copy(app, "The board is cleared. The score stays.",
                     u8"B\u00e0n c\u1edd s\u1ebd \u0111\u01b0\u1ee3c x\u00f3a. T\u1ec9 s\u1ed1 gi\u1eef nguy\u00ean."),
        .dismiss = copy(app, "Keep playing", u8"Ch\u01a1i ti\u1ebfp"),
        .confirm = copy(app, "New game", u8"V\u00e1n m\u1edbi"),
        .on_done = answered, .context = app,
    };
    app->dialog = nn_dialog_create(app->root, app->fresh, &config);
    if (!app->dialog) return;
    lv_obj_null_on_delete(&app->dialog);
    if (!app->config.vi) return;
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *panel = lv_obj_get_child(app->dialog, 0), *actions = lv_obj_get_child(panel, -1);
    lv_obj_t *title = lv_obj_get_child(lv_obj_get_child(panel, 0), 1), *body = lv_obj_get_child(panel, 1);
    lv_obj_set_style_text_font(title, nn_content_font(t->dialog_title_size, t->font_weight_semibold), 0);
    lv_obj_set_style_text_font(body, nn_content_font(t->dialog_body_size, t->font_weight_regular), 0);
    for (int i = 0; i < 2; i++) button_words(app, lv_obj_get_child(actions, i));
}

static void clicked(lv_event_t *event)
{
    nn_caro_app_t *app = lv_event_get_user_data(event);
    const lv_obj_t *target = lv_event_get_current_target(event);
    if (target == app->play) play(app);
    else if (target == app->undo) change_game(app, NN_CARO_UNDO);
    else if (target != app->fresh) return;
    else if (nn_caro_running(&app->state)) ask_new(app);
    else change_game(app, NN_CARO_NEW_GAME);
}

static void choose_level(lv_event_t *event)
{
    nn_caro_app_t *app = lv_event_get_user_data(event);
    const nn_caro_level_t level = (nn_caro_level_t)lv_obj_get_index(lv_event_get_current_target(event));
    if (level != app->state.level) send(app, NN_CARO_SET_LEVEL, NN_CARO_NONE, level);
}

static void go_back(lv_event_t *event) { nn_caro_app_hide(lv_event_get_user_data(event)); }

static void open_controls(lv_event_t *event)
{
    nn_caro_app_t *app = lv_event_get_user_data(event);
    app->config.controls(app->config.control_ctx);
}

/* ---- building ---- */

static lv_obj_t *words(lv_obj_t *parent, const char *text, int style)
{
    lv_obj_t *label = nn_words(parent, text, st + style);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_max_lines(label, 1);
    return label;
}

static lv_obj_t *control(nn_caro_app_t *app, lv_obj_t *parent, const char *text, nn_button_size_t size,
                         nn_button_variant_t variant)
{
    lv_obj_t *button = nn_button_create(parent);
    nn_button_set_variant(button, variant);
    nn_button_set_size(button, size);
    nn_button_set_text(button, text);
    lv_obj_set_flex_grow(button, 1);
    button_words(app, button);
    lv_obj_add_event_cb(button, clicked, LV_EVENT_CLICKED, app);
    return button;
}

static lv_obj_t *score(lv_obj_t *parent, const char *mark, int style)
{
    lv_obj_t *half = nn_stack(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_grow(half, 1);
    lv_obj_set_style_pad_column(half, nn_ui_tokens()->space_xs, 0);
    lv_obj_set_width(nn_words(half, mark, st + style), LV_SIZE_CONTENT);
    lv_obj_t *label = words(half, "", CAPTION);
    lv_obj_set_flex_grow(label, 1);
    return label;
}

static void build_header(nn_caro_app_t *app)
{
    lv_obj_t *header = nn_app_header_create(app->root);
    lv_obj_add_style(header, st + HEADER, 0);
    lv_obj_add_event_cb(nn_app_header_button(header, NN_APP_ICON_BACK), go_back, LV_EVENT_CLICKED, app);
    nn_app_header_title(header, copy(app, "Caro", u8"C\u1edd caro"));
    nn_app_header_space(header);
    app->time = nn_app_header_time(header, "--:--");
    app->network = nn_app_header_network(header);
    if (app->config.controls)
        lv_obj_add_event_cb(nn_app_header_button(header, NN_APP_ICON_CONTROLS), open_controls, LV_EVENT_CLICKED, app);
    paint_header(app);
}

static void build_status(nn_caro_app_t *app, lv_obj_t *side)
{
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_t *status = nn_stack(side, LV_FLEX_FLOW_COLUMN);
    lv_obj_t *line = nn_stack(status, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(line, t->space_xs, 0);
    app->spinner = nn_spinner_create_sized(line, NN_SPINNER_SIZE_SM);
    nn_spinner_set_spinning(app->spinner, false);
    app->title = words(line, "", TITLE);
    lv_obj_set_flex_grow(app->title, 1);
    app->hint = words(status, "", CAPTION);
}

static void build_levels(nn_caro_app_t *app, lv_obj_t *side)
{
    const nn_tokens_t *t = nn_ui_tokens();
    static const char *const names[][2] = { { "Easy", u8"D\u1ec5" }, { "Medium", u8"V\u1eeba" }, { "Hard", u8"Kh\u00f3" } };
    lv_obj_t *group = nn_stack(side, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(group, t->space_2xs, 0);
    words(group, copy(app, "Level", u8"M\u1ee9c \u0111\u1ed9"), CAPTION);
    app->levels = nn_segmented_create(group, NN_SEGMENTED_WIDTH_FILL);
    for (int i = 0; i < NN_CARO_LEVEL_COUNT; i++) {
        lv_obj_t *option = nn_segmented_add(app->levels, names[i][app->config.vi], NULL);
        lv_obj_set_style_pad_hor(option, t->space_2xs, 0);
        if (app->config.vi) content_words(label_of(option), t->segmented_font_size, t->segmented_font_weight);
        lv_obj_add_event_cb(option, choose_level, LV_EVENT_CLICKED, app);
    }
}

static bool build(nn_caro_app_t *app)
{
    const nn_tokens_t *t = nn_ui_tokens();
    build_header(app);
    lv_obj_t *page = nn_stack(app->root, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_grow(page, 1);
    lv_obj_set_style_pad_hor(page, t->space_md, 0);
    lv_obj_set_style_pad_column(page, t->space_lg, 0);
    app->board = nn_caro_board_create(page);
    if (!app->board) return false;
    static const lv_event_code_t events[] = { LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST };
    for (size_t i = 0; i < sizeof(events) / sizeof(*events); i++) lv_obj_add_event_cb(app->board, touch, events[i], app);

    lv_obj_t *side = nn_stack(page, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_grow(side, 1);
    lv_obj_set_height(side, lv_pct(100));
    lv_obj_set_style_pad_ver(side, t->space_sm, 0);
    lv_obj_set_flex_align(side, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    build_status(app, side);
    lv_obj_t *row = nn_stack(side, LV_FLEX_FLOW_ROW);
    app->play = control(app, row, copy(app, "Play", u8"\u0110\u00e1nh"), NN_BUTTON_SIZE_MD, NN_BUTTON_VARIANT_PRIMARY);
    build_levels(app, side);
    row = nn_stack(side, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, t->space_sm, 0);
    app->undo = control(app, row, copy(app, "Undo", u8"\u0110i l\u1ea1i"), NN_BUTTON_SIZE_SM, NN_BUTTON_VARIANT_SECONDARY);
    app->fresh = control(app, row, copy(app, "New game", u8"V\u00e1n m\u1edbi"), NN_BUTTON_SIZE_SM, NN_BUTTON_VARIANT_SECONDARY);
    row = nn_stack(side, LV_FLEX_FLOW_ROW);
    app->wins = score(row, "X", MARK_X);
    app->losses = score(row, "O", MARK_O);
    return true;
}

static void clear(nn_caro_app_t *app)
{
    close_dialog(app);
    lv_obj_clean(app->root);
    app->board = app->title = app->hint = app->spinner = app->play = app->undo = app->fresh = app->levels = NULL;
    app->wins = app->losses = app->time = app->network = NULL;
    nn_caro_aim_clear(&app->aim);
    app->waiting = false;
}

static void release(lv_event_t *event)
{
    nn_caro_app_t *app = lv_event_get_user_data(event);
    app->root = NULL;
    if (app->dialog) nn_dialog_close(app->dialog);
    lv_free(app);
}

/* ---- the API ---- */

nn_caro_app_t *nn_caro_app_create(lv_obj_t *parent, const nn_caro_config_t *config)
{
    nn_caro_app_t *app = lv_malloc_zeroed(sizeof(*app));
    if (!app) return NULL;
    nn_ui_register_styles(styles);
    app->config = *config;
    app->state.last = NN_CARO_NONE;
    nn_caro_aim_clear(&app->aim);
    app->root = nn_stack(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_add_style(app->root, st + PAGE, 0);
    lv_obj_set_height(app->root, lv_pct(100));
    lv_obj_add_flag(app->root, LV_OBJ_FLAG_FLOATING | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(app->root, release, LV_EVENT_DELETE, app);
    return app;
}

bool nn_caro_app_visible(const nn_caro_app_t *app) { return app && !lv_obj_has_flag(app->root, LV_OBJ_FLAG_HIDDEN); }

void nn_caro_app_show(nn_caro_app_t *app)
{
    lv_obj_move_foreground(app->root);
    if (nn_caro_app_visible(app)) return;
    if (!build(app)) {
        LV_LOG_ERROR("no memory for the Caro board");
        clear(app);
        return;
    }
    lv_obj_remove_flag(app->root, LV_OBJ_FLAG_HIDDEN);
    paint(app);
    request(app, NN_CARO_OPENED);
}

void nn_caro_app_hide(nn_caro_app_t *app)
{
    if (!nn_caro_app_visible(app)) return;
    lv_obj_add_flag(app->root, LV_OBJ_FLAG_HIDDEN);
    clear(app);
    request(app, NN_CARO_CLOSED);
}

void nn_caro_app_destroy(nn_caro_app_t *app)
{
    if (app) lv_obj_delete(app->root);
}

bool nn_caro_app_set_state(nn_caro_app_t *app, const nn_caro_state_t *state)
{
    if (!nn_caro_valid(state)) return false;
    app->state = *state;
    app->waiting = false;
    if (!nn_caro_over(state)) app->state.line_count = 0;
    if (!nn_caro_running(state)) close_dialog(app); /* Its question is about a running game. */
    /* An aim that can still be played stays, for example when only the level is new. */
    if (state->phase != NN_CARO_YOUR_TURN || (app->aim.cell != NN_CARO_NONE && state->cells[app->aim.cell]))
        nn_caro_aim_clear(&app->aim);
    if (app->aim.before != NN_CARO_NONE && state->cells[app->aim.before]) app->aim.before = NN_CARO_NONE;
    paint(app);
    return true;
}

bool nn_caro_app_aim(nn_caro_app_t *app, int16_t cell)
{
    if (!app->board || app->waiting || app->state.phase != NN_CARO_YOUR_TURN) return false;
    if (cell != NN_CARO_NONE && (cell < 0 || cell >= NN_CARO_CELLS || app->state.cells[cell])) return false;
    nn_caro_aim_clear(&app->aim);
    app->aim.cell = cell;
    paint(app);
    return true;
}

void nn_caro_app_set_device(nn_caro_app_t *app, const nn_model_media_device_t *device)
{
    const nn_model_media_device_t before = app->device;
    app->device = *device;
    if (before.online != device->online || before.has_now_s != device->has_now_s ||
        before.utc_offset_minutes != device->utc_offset_minutes ||
        before.now_s / SECONDS_PER_MINUTE != device->now_s / SECONDS_PER_MINUTE) paint_header(app);
}

lv_obj_t *nn_caro_app_root(nn_caro_app_t *app) { return app->root; }
