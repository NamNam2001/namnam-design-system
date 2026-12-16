/**
 * Building blocks shared by the embedded specimens (PLAYBOOK §14): the page frame with its theme switch, text
 * styles, layout boxes, forced states and a simulated device command for statechart demos.
 *
 * Specimens are screens (PLAYBOOK §3.2): they compose widgets and lay them out. This kit is the specimens' own
 * scaffolding, like design/specimen/specimen.js on the web; product code does not use it. Values come from tokens.
 */
#ifndef NN_SPECIMEN_KIT_H
#define NN_SPECIMEN_KIT_H

#include "nn_specimen.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NN_SPECIMEN_TEXT_TITLE,   /* page title: type.title, semibold */
    NN_SPECIMEN_TEXT_CAPTION, /* column heads, notes: type.caption, medium, text.secondary */
    NN_SPECIMEN_TEXT_BODY,    /* sample copy: type.body, regular */
    NN_SPECIMEN_TEXT_ICON,    /* a glyph of the icon font: icon.size.md, text.secondary */
} nn_specimen_text_t;

/**
 * Makes `screen` a specimen page: canvas color, a column of sections, and a header with `title`, the panel and
 * theme, and a button that switches theme at run time (nn_ui_set_tokens). A NULL title omits the header
 * for specimens that supply their own. `config` must outlive the screen.
 */
void nn_specimen_page(lv_obj_t * screen, const nn_specimen_config_t * config, const char * title);

/** A layout box with no look of its own: content-sized, not scrollable. */
lv_obj_t * nn_specimen_box(lv_obj_t * parent);

/**
 * A box with the section spacing: rows and columns apart, and padding equal to the focus ring's reach, so a
 * focused control at its edge is not clipped (nn_audit: overflow).
 */
lv_obj_t * nn_specimen_section(lv_obj_t * parent);

lv_obj_t * nn_specimen_text(lv_obj_t * parent, nn_specimen_text_t kind, const char * value);

/** Forced states, like data-state on the web: a forced control takes no input and leaves the focus order. */
typedef enum {
    NN_SPECIMEN_FORCE_PRESSED,
    NN_SPECIMEN_FORCE_FOCUSED,
    NN_SPECIMEN_FORCE_DISABLED,
} nn_specimen_force_t;

void nn_specimen_force(lv_obj_t * control, nn_specimen_force_t force);

/* ---------------------------------------------------------------- simulated device command */

typedef enum {
    NN_SPECIMEN_OUTCOME_ACK,     /* the device reports the desired state */
    NN_SPECIMEN_OUTCOME_ERROR,   /* the device rejects the command */
    NN_SPECIMEN_OUTCOME_TIMEOUT, /* no answer within the timeout */
} nn_specimen_outcome_t;

typedef void (*nn_specimen_done_t)(nn_specimen_outcome_t outcome, void * user_data);

/**
 * A simulated device round trip (the web's NN.command()): calls `done` with `outcome` after the usual latency
 * (three times as long for a timeout). Deleting `owner` first cancels it, so `done` never sees a deleted screen.
 */
void nn_specimen_command(lv_obj_t * owner, nn_specimen_outcome_t outcome, nn_specimen_done_t done, void * user_data);

#ifdef __cplusplus
}
#endif

#endif /* NN_SPECIMEN_KIT_H */
