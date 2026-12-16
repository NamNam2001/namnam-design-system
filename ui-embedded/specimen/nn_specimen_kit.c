/**
 * Shared specimen scaffolding (see nn_specimen_kit.h). Styles follow the theme: they are rebuilt in place by
 * nn_ui_set_tokens(), like the widgets' own.
 */
#include "nn_specimen_kit.h"
#include "nn_button.h"

/* Simulated device latency, as in the web's NN.command(); a timeout takes three times as long. */
#define COMMAND_LATENCY_MS 900
#define TIMEOUT_FACTOR 3

/* ---------------------------------------------------------------- styles */

static struct {
    lv_style_t screen;
    lv_style_t title;
    lv_style_t caption;
    lv_style_t section;
    lv_style_t icon;
    bool ready;
} st;

static void style_begin(lv_style_t * style)
{
    if(st.ready) lv_style_reset(style);
    else lv_style_init(style);
}

static void build_styles(const nn_tokens_t * t)
{
    style_begin(&st.screen);
    lv_style_set_bg_color(&st.screen, nn_color(t->bg_canvas));
    lv_style_set_bg_opa(&st.screen, LV_OPA_COVER);
    lv_style_set_text_color(&st.screen, nn_color(t->text_primary));
    lv_style_set_text_font(&st.screen, nn_ui_font(NN_FONT_TEXT, t->type_body_size, t->font_weight_regular));
    lv_style_set_pad_all(&st.screen, t->space_lg);
    lv_style_set_pad_row(&st.screen, t->space_lg);

    style_begin(&st.title);
    lv_style_set_text_font(&st.title, nn_ui_font(NN_FONT_TEXT, t->type_title_size, t->font_weight_semibold));

    style_begin(&st.caption);
    lv_style_set_text_font(&st.caption, nn_ui_font(NN_FONT_TEXT, t->type_caption_size, t->font_weight_medium));
    lv_style_set_text_color(&st.caption, nn_color(t->text_secondary));

    style_begin(&st.section);
    /* Room for a focused control's ring at the edge: a box that does not scroll clips it (nn_audit: overflow). */
    lv_style_set_pad_all(&st.section, t->stroke_focus + t->stroke_focus_offset);
    lv_style_set_pad_row(&st.section, t->space_sm);
    lv_style_set_pad_column(&st.section, t->space_md);

    style_begin(&st.icon);
    lv_style_set_text_font(&st.icon, nn_ui_font(NN_FONT_ICON, t->icon_size_md, (uint16_t)t->icon_weight));
    lv_style_set_text_color(&st.icon, nn_color(t->text_secondary));
    lv_style_set_width(&st.icon, t->icon_size_md); /* glyphs differ in width: a fixed box keeps columns aligned */
    lv_style_set_text_align(&st.icon, LV_TEXT_ALIGN_CENTER);

    st.ready = true;
}

/* ---------------------------------------------------------------- boxes and text */

lv_obj_t * nn_specimen_box(lv_obj_t * parent)
{
    lv_obj_t * obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj); /* no look of its own: the LVGL theme's card styles are dropped */
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    return obj;
}

lv_obj_t * nn_specimen_section(lv_obj_t * parent)
{
    nn_ui_register_styles(build_styles);
    lv_obj_t * obj = nn_specimen_box(parent);
    lv_obj_add_style(obj, &st.section, LV_PART_MAIN);
    return obj;
}

lv_obj_t * nn_specimen_text(lv_obj_t * parent, nn_specimen_text_t kind, const char * value)
{
    nn_ui_register_styles(build_styles);
    lv_obj_t * label = lv_label_create(parent);
    if(kind == NN_SPECIMEN_TEXT_TITLE) lv_obj_add_style(label, &st.title, LV_PART_MAIN);
    else if(kind == NN_SPECIMEN_TEXT_CAPTION) lv_obj_add_style(label, &st.caption, LV_PART_MAIN);
    else if(kind == NN_SPECIMEN_TEXT_ICON) lv_obj_add_style(label, &st.icon, LV_PART_MAIN);
    /* NN_SPECIMEN_TEXT_BODY: the page's own font and color */
    lv_label_set_text(label, value);
    return label;
}

void nn_specimen_force(lv_obj_t * control, nn_specimen_force_t force)
{
    switch(force) {
        case NN_SPECIMEN_FORCE_PRESSED:
            lv_obj_add_state(control, LV_STATE_PRESSED);
            lv_obj_set_clickable(control, false);
            break;
        case NN_SPECIMEN_FORCE_FOCUSED:
            lv_obj_add_state(control, LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY);
            lv_obj_set_clickable(control, false);
            break;
        case NN_SPECIMEN_FORCE_DISABLED:
        default:
            lv_obj_add_state(control, LV_STATE_DISABLED);
            break;
    }
    lv_group_remove_obj(control);
}

/* ---------------------------------------------------------------- page header with the theme switch */

typedef struct {
    const nn_specimen_config_t * config;
    lv_obj_t * caption;
    lv_obj_t * toggle;
} header_t;

static bool dark_active(const header_t * h)
{
    return h->config == NULL || nn_ui_tokens() != h->config->light;
}

static void header_refresh(const header_t * h)
{
    lv_label_set_text_fmt(h->caption, "LVGL %d.%d  |  %s  |  %s", LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR,
                          h->config != NULL && h->config->panel != NULL ? h->config->panel : "",
                          dark_active(h) ? "Dark" : "Light");
    if(h->toggle != NULL) nn_button_set_text(h->toggle, dark_active(h) ? "Light theme" : "Dark theme");
}

/* On the caption: it lives exactly as long as the header, so the header's memory goes with it. */
static void header_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) == LV_EVENT_DELETE) lv_free(lv_event_get_user_data(e));
}

static void theme_toggle_cb(lv_event_t * e)
{
    header_t * h = lv_event_get_user_data(e);
    nn_ui_set_tokens(dark_active(h) ? h->config->light : h->config->dark);
    header_refresh(h);
}

void nn_specimen_page(lv_obj_t * screen, const nn_specimen_config_t * config, const char * title)
{
    nn_ui_register_styles(build_styles);
    lv_obj_remove_style_all(screen);
    lv_obj_add_style(screen, &st.screen, LV_PART_MAIN);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    if(title == NULL) return;

    header_t * h = lv_malloc_zeroed(sizeof(*h));
    LV_ASSERT_MALLOC(h);
    if(h == NULL) return;
    h->config = config;

    lv_obj_t * bar = nn_specimen_section(screen);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    nn_specimen_text(bar, NN_SPECIMEN_TEXT_TITLE, title);

    lv_obj_t * right = nn_specimen_section(bar);
    lv_obj_set_flex_flow(right, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(right, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    h->caption = nn_specimen_text(right, NN_SPECIMEN_TEXT_CAPTION, "");
    lv_obj_add_event_cb(h->caption, header_event_cb, LV_EVENT_DELETE, h);
    if(config != NULL && config->dark != NULL && config->light != NULL) {
        h->toggle = nn_button_create(right);
        nn_button_set_variant(h->toggle, NN_BUTTON_VARIANT_SECONDARY);
        nn_button_set_size(h->toggle, NN_BUTTON_SIZE_SM);
        nn_button_set_icon(h->toggle, LV_SYMBOL_REFRESH);
        lv_obj_add_event_cb(h->toggle, theme_toggle_cb, LV_EVENT_CLICKED, h);
    }
    header_refresh(h);
}

/* ---------------------------------------------------------------- simulated device command */

typedef struct {
    lv_timer_t * timer;
    lv_obj_t * owner;
    nn_specimen_outcome_t outcome;
    nn_specimen_done_t done;
    void * user_data;
} command_t;

static void command_owner_deleted_cb(lv_event_t * e)
{
    command_t * c = lv_event_get_user_data(e);
    lv_timer_delete(c->timer);
    lv_free(c);
}

static void command_timer_cb(lv_timer_t * timer)
{
    command_t * c = lv_timer_get_user_data(timer);
    lv_obj_remove_event_cb_with_user_data(c->owner, command_owner_deleted_cb, c);
    lv_timer_delete(timer); /* LVGL allows a timer to delete itself in its callback */
    c->done(c->outcome, c->user_data);
    lv_free(c);
}

void nn_specimen_command(lv_obj_t * owner, nn_specimen_outcome_t outcome, nn_specimen_done_t done, void * user_data)
{
    command_t * c = lv_malloc_zeroed(sizeof(*c));
    LV_ASSERT_MALLOC(c);
    if(c == NULL) return;
    uint32_t latency = COMMAND_LATENCY_MS * (outcome == NN_SPECIMEN_OUTCOME_TIMEOUT ? TIMEOUT_FACTOR : 1);
    c->owner = owner;
    c->outcome = outcome;
    c->done = done;
    c->user_data = user_data;
    c->timer = lv_timer_create(command_timer_cb, latency, c);
    lv_obj_add_event_cb(owner, command_owner_deleted_cb, LV_EVENT_DELETE, c);
}
