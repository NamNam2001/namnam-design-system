#include "nn_bubble.h"
#include "nn_empty_state.h"
#include "nn_parts.h"
#include "nn_progress.h"
#include "nn_qr_code.h"
#include "nn_segmented.h"
#include "nn_specimen.h"
#include "nn_spinner.h"

void nn_specimen_chat_parts(lv_obj_t *screen, const nn_specimen_config_t *config)
{
    (void)config;
    const nn_tokens_t *t = nn_ui_tokens();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_color(screen, nn_color(t->bg_canvas), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, t->space_md, 0);
    lv_obj_set_style_pad_column(screen, t->space_md, 0);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_ROW);
    lv_obj_t *column = nn_stack(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(column, t->space_sm, 0);
    lv_obj_set_flex_grow(column, 1);
    nn_bubble_create(column, "You", "Will it rain today?");
    nn_bubble_create(column, "Assistant", "Clear until the evening.");
    nn_progress_create(column, "Saving", 60, NULL, false);
    lv_obj_t *group = nn_segmented_create(column, NN_SEGMENTED_WIDTH_FILL);
    nn_segmented_add(group, "First", NULL);
    nn_segmented_add(group, "Second", NULL);
    nn_segmented_select(group, 1, true);
    lv_obj_t *side = nn_stack(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_width(side, t->qr_code_size + t->space_2xl);
    nn_qr_code_create(side, "WIFI:T:nopass;S:NamNam;;", "Scan to join", NULL, NN_QR_CODE_READY, NULL, NULL, NULL);
    nn_spinner_create_sized(side, NN_SPINNER_SIZE_SM);
}
