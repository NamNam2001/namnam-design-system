/**
 * Button specimen for LVGL: the embedded twin of design/specimen/button.html.
 *   Rows:     primary, secondary, ghost, danger
 *   Columns:  default, pressed, focused, disabled, loading (forced, like the web's data-state)
 *   Below:    sizes sm / md / lg, with label and icon-only
 * Values come from tokens only (AGENTS.md rule 1).
 */
#include "nn_specimen.h"
#include "nn_button.h"

typedef enum {
    STATE_DEFAULT,
    STATE_PRESSED,
    STATE_FOCUSED,
    STATE_DISABLED,
    STATE_LOADING,
    STATE_COUNT,
} specimen_state_t;

static const char * const state_names[STATE_COUNT] = { "Default", "Pressed", "Focused", "Disabled", "Loading" };

typedef struct {
    nn_button_variant_t variant;
    const char * name;
    const char * label;
    const char * icon;
} specimen_row_t;

/* Same copy and icons as the web specimen; LV_SYMBOL_* stand in until the icon font exists. */
static const specimen_row_t rows[] = {
    { NN_BUTTON_VARIANT_PRIMARY, "--primary", "Turn on", LV_SYMBOL_POWER },
    { NN_BUTTON_VARIANT_SECONDARY, "--secondary", "Settings", LV_SYMBOL_SETTINGS },
    { NN_BUTTON_VARIANT_GHOST, "--ghost", "Cancel", NULL },
    { NN_BUTTON_VARIANT_DANGER, "--danger", "Shut down system", LV_SYMBOL_POWER },
};

/* ---------------------------------------------------------------- specimen styles (follow the theme) */

static struct {
    lv_style_t screen;
    lv_style_t title;
    lv_style_t caption;
    lv_style_t section;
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

    st.ready = true;
}

/* ---------------------------------------------------------------- building blocks */

/** A layout box with no look of its own (the LVGL theme's card styles are dropped). */
static lv_obj_t * box(lv_obj_t * parent)
{
    lv_obj_t * obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    return obj;
}

static lv_obj_t * text(lv_obj_t * parent, lv_style_t * style, const char * value)
{
    lv_obj_t * label = lv_label_create(parent);
    if(style != NULL) lv_obj_add_style(label, style, LV_PART_MAIN);
    lv_label_set_text(label, value);
    return label;
}

static lv_obj_t * button(lv_obj_t * parent, nn_button_variant_t variant, nn_button_size_t size, const char * label,
                         const char * icon)
{
    lv_obj_t * b = nn_button_create(parent);
    nn_button_set_variant(b, variant);
    nn_button_set_size(b, size);
    nn_button_set_icon(b, icon);
    nn_button_set_text(b, label);
    return b;
}

/** Forces a state for the review, like data-state on the web: forced buttons take no input. */
static void force_state(lv_obj_t * b, specimen_state_t state)
{
    switch(state) {
        case STATE_PRESSED:
            lv_obj_add_state(b, LV_STATE_PRESSED);
            lv_obj_set_clickable(b, false);
            break;
        case STATE_FOCUSED:
            lv_obj_add_state(b, LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY);
            lv_obj_set_clickable(b, false);
            break;
        case STATE_DISABLED:
            lv_obj_add_state(b, LV_STATE_DISABLED);
            break;
        case STATE_LOADING:
            nn_button_set_loading(b, true);
            break;
        case STATE_DEFAULT:
        default:
            break;
    }
    if(state != STATE_DEFAULT) lv_group_remove_obj(b);
}

/* ---------------------------------------------------------------- header with the theme switch */

static struct {
    const nn_specimen_config_t * config;
    lv_obj_t * caption;
    lv_obj_t * toggle;
} header;

static bool dark_active(void)
{
    return header.config == NULL || nn_ui_tokens() != header.config->light;
}

static void header_refresh(void)
{
    lv_label_set_text_fmt(header.caption, "LVGL %d.%d  |  %s  |  %s", LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR,
                          header.config != NULL && header.config->panel != NULL ? header.config->panel : "",
                          dark_active() ? "Dark" : "Light");
    if(header.toggle != NULL) nn_button_set_text(header.toggle, dark_active() ? "Light theme" : "Dark theme");
}

static void theme_toggle_cb(lv_event_t * e)
{
    LV_UNUSED(e);
    nn_ui_set_tokens(dark_active() ? header.config->light : header.config->dark);
    header_refresh();
}

static void build_header(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    lv_obj_t * bar = box(screen);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(bar, &st.section, LV_PART_MAIN);
    text(bar, &st.title, "Button");

    lv_obj_t * right = box(bar);
    lv_obj_set_flex_flow(right, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(right, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_style(right, &st.section, LV_PART_MAIN);

    header.config = config;
    header.caption = text(right, &st.caption, "");
    header.toggle = NULL;
    if(config != NULL && config->dark != NULL && config->light != NULL) {
        header.toggle = button(right, NN_BUTTON_VARIANT_SECONDARY, NN_BUTTON_SIZE_SM, "", LV_SYMBOL_REFRESH);
        lv_obj_add_event_cb(header.toggle, theme_toggle_cb, LV_EVENT_CLICKED, NULL);
    }
    header_refresh();
}

/* ---------------------------------------------------------------- page */

static void build_state_grid(lv_obj_t * screen)
{
    /* LVGL keeps pointers to the track descriptors: they must be static. */
    static const int32_t columns[] = { LV_GRID_CONTENT, LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
                                       LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST };
    static const int32_t grid_rows[] = { LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_CONTENT, LV_GRID_CONTENT,
                                         LV_GRID_CONTENT, LV_GRID_TEMPLATE_LAST };

    lv_obj_t * grid = box(screen);
    lv_obj_set_width(grid, lv_pct(100));
    lv_obj_set_grid_dsc_array(grid, columns, grid_rows);
    lv_obj_add_style(grid, &st.section, LV_PART_MAIN);

    for(int c = 0; c < STATE_COUNT; c++) {
        lv_obj_t * head = text(grid, &st.caption, state_names[c]);
        lv_obj_set_grid_cell(head, LV_GRID_ALIGN_START, c + 1, 1, LV_GRID_ALIGN_END, 0, 1);
    }
    for(int r = 0; r < (int)(sizeof(rows) / sizeof(rows[0])); r++) {
        lv_obj_t * name = text(grid, &st.caption, rows[r].name);
        lv_obj_set_grid_cell(name, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_CENTER, r + 1, 1);
        for(int c = 0; c < STATE_COUNT; c++) {
            lv_obj_t * b = button(grid, rows[r].variant, NN_BUTTON_SIZE_MD, rows[r].label, rows[r].icon);
            /* Stretched to the cell: a label longer than the cell ends in dots (the web's ellipsis). */
            lv_obj_set_grid_cell(b, LV_GRID_ALIGN_STRETCH, c + 1, 1, LV_GRID_ALIGN_CENTER, r + 1, 1);
            force_state(b, (specimen_state_t)c);
        }
    }
}

static void build_sizes(lv_obj_t * screen)
{
    lv_obj_t * section = box(screen);
    lv_obj_set_flex_flow(section, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(section, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_add_style(section, &st.section, LV_PART_MAIN);

    static const nn_button_size_t sizes[] = { NN_BUTTON_SIZE_SM, NN_BUTTON_SIZE_MD, NN_BUTTON_SIZE_LG };
    static const char * const size_names[] = { "--sm", "--md (default)", "--lg" };
    for(int i = 0; i < 3; i++) {
        lv_obj_t * column = box(section);
        lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
        lv_obj_add_style(column, &st.section, LV_PART_MAIN);
        text(column, &st.caption, size_names[i]);
        lv_obj_t * pair = box(column);
        lv_obj_set_flex_flow(pair, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(pair, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_add_style(pair, &st.section, LV_PART_MAIN);
        button(pair, NN_BUTTON_VARIANT_PRIMARY, sizes[i], "Turn on", LV_SYMBOL_POWER);
        button(pair, NN_BUTTON_VARIANT_SECONDARY, sizes[i], NULL, LV_SYMBOL_SETTINGS);
    }
}

void nn_specimen_button(lv_obj_t * screen, const nn_specimen_config_t * config)
{
    nn_ui_register_styles(build_styles);

    lv_obj_remove_style_all(screen);
    lv_obj_add_style(screen, &st.screen, LV_PART_MAIN);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);

    build_header(screen, config);
    build_state_grid(screen);
    build_sizes(screen);
}
