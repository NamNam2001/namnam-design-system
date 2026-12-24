/* The Game tile and the screen of the running game. The host runs the game: it opens the screen, takes the pictures of the
 * keys, stops LVGL, and hides the screen when the user has left. The twin of design/screens/game.js. */
#include "nn_chat_internal.h"
#include "nn_content_words.h"
#include "nn_toast.h"

static bool active(const app_t *a) { return lv_display_get_screen_active(lv_obj_get_display(a->screen)) == a->screen; }

static void show_failure(app_t *a)
{
    static const bot_key_t reasons[NN_CHAT_GAME_FAILURE_COUNT] = {
        [NN_CHAT_GAME_NO_MEMORY] = DESK_GAMEMEMORY, [NN_CHAT_GAME_BUSY] = DESK_GAMEBUSY,
        [NN_CHAT_GAME_NO_FILE] = DESK_GAMEFILE, [NN_CHAT_GAME_STOPPED] = DESK_GAMESTOPPED,
    };
    const char *text = bot_copy[reasons[a->game.failure]][a->game.config.vi];
    a->game.failed = false;
    a->toast = nn_toast_show(a->screen, &(nn_toast_config_t){NN_TOAST_STATUS_ERROR, LV_SYMBOL_WARNING, text,
                                                           NN_TOAST_DEFAULT_DURATION});
    if (!a->toast) return;
    lv_obj_null_on_delete(&a->toast);
    if (a->game.config.vi)
        nn_content_words(lv_obj_get_child(a->toast, 1), nn_ui_tokens()->toast_text_size, nn_ui_tokens()->font_weight_regular);
    a->place_toast = true;
}

void nn_chat_game_launch(app_t *a)
{
    if (a->game.available && !a->game.pad) a->game.config.open(a->game.config.ctx);
}

/* EXIT is held to leave, so a finger is often still down. It must not press what comes into view under it. */
static void ignore_held_fingers(const lv_display_t *display)
{
    for (lv_indev_t *input = lv_indev_get_next(NULL); input; input = lv_indev_get_next(input))
        if (lv_indev_get_type(input) == LV_INDEV_TYPE_POINTER && lv_indev_get_display(input) == display)
            lv_indev_wait_release(input);
}

void nn_chat_game_release(app_t *a)
{
    if (!a->game.pad) return;
    lv_obj_t *root = nn_game_pad_root(a->game.pad);
    const lv_display_t *display = lv_obj_get_display(root);
    lv_obj_delete(root);
    a->game.pad = NULL;
    ignore_held_fingers(display);
}

void nn_chat_game_poll(app_t *a)
{
    if (a->game.failed) show_failure(a);
}

void nn_chat_app_set_game_available(app_t *a, bool available)
{
    if (!a->game.config.open || a->game.available == available) return;
    a->game.available = available;
    const unsigned pages = (nn_chat_app_count(a) + NN_CHAT_APPS_PER_PAGE - 1) / NN_CHAT_APPS_PER_PAGE;
    if (a->model.app_page && a->model.app_page >= pages) a->model.app_page = pages ? pages - 1 : 0;
    if (a->model.launcher) a->dirty = true;
}

void nn_chat_app_game_failed(app_t *a, nn_chat_game_failure_t reason)
{
    if (!a->game.config.open || (unsigned)reason >= NN_CHAT_GAME_FAILURE_COUNT) return;
    nn_chat_app_game_hide(a);
    a->game.failure = reason;
    if (active(a)) show_failure(a);
    else a->game.failed = true;
}

bool nn_chat_app_game_show(app_t *a)
{
    if (a->game.pad) return true;
    if (!a->game.config.open || !active(a) || nn_chat_locked(&a->model)) return false;
    a->game.pad = nn_game_pad_create(lv_display_get_layer_top(lv_obj_get_display(a->screen)), a->game.config.vi);
    if (!a->game.pad) return false;
    a->game.failed = false;
    nn_chat_uncover(a);
    nn_chat_panel_close(a);
    lv_obj_move_foreground(nn_game_pad_root(a->game.pad));
    return true;
}

const nn_game_pad_key_t *nn_chat_app_game_keys(const app_t *a, size_t *count)
{
    if (count) *count = a->game.pad ? NN_GAME_KEY_COUNT : 0;
    return a->game.pad ? nn_game_pad_keys(a->game.pad) : NULL;
}

bool nn_chat_app_game_picture(app_t *a, nn_game_key_t key, nn_game_look_t look, uint16_t *pixels, size_t bytes)
{
    return a->game.pad && nn_game_pad_picture(a->game.pad, key, look, pixels, bytes);
}

void nn_chat_app_game_hide(app_t *a)
{
    if (!a->game.pad) return;
    nn_chat_game_release(a);
    nn_chat_uncover(a); /* Media or Caro may have come up behind the game, also over Home. */
    /* Playing counts as use, so the idle time starts now. A conversation that began meanwhile keeps the display. */
    a->model.panel = false;
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_ACTIVITY}, a->now);
    nn_chat_app_event(a, &(nn_chat_event_t){.kind = NN_CHAT_NAV, .data.route = NN_CHAT_HOME}, a->now);
    a->dirty = true;
    /* The frames still hold the game, also where no object changed. */
    lv_obj_invalidate(a->screen);
}
