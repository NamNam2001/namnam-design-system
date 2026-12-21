#ifndef NN_PLAYER_H
#define NN_PLAYER_H

#include "nn_model.h"

typedef enum { NN_PLAYER_CLOSED, NN_PLAYER_ACTIVE, NN_PLAYER_EXITING } nn_player_phase_t;
typedef enum {
    NN_PLAYER_TICK, NN_PLAYER_OPEN, NN_PLAYER_REPORT, NN_PLAYER_TOGGLE_CONTROLS,
    NN_PLAYER_CLOSE, NN_PLAYER_INTERACT, NN_PLAYER_PAUSE, NN_PLAYER_SEEK, NN_PLAYER_SKIP, NN_PLAYER_STEP, NN_PLAYER_RETRY
} nn_player_event_kind_t;
typedef enum {
    NN_MEDIA_NONE, NN_MEDIA_OPEN, NN_MEDIA_CLOSE, NN_MEDIA_TOGGLE_PAUSE,
    NN_MEDIA_SEEK, NN_MEDIA_SEEK_REL, NN_MEDIA_CHANNEL_STEP, NN_MEDIA_RETRY
} nn_player_intent_kind_t;

typedef struct {
    uint32_t controls, spinner, zoom, fade, label;
} nn_player_timing_t;

/* The opened ID is borrowed for the session. Each accepted report is borrowed
 * until replacement or close. The source rectangle is display-relative. */
typedef struct {
    nn_player_event_kind_t kind;
    nn_model_player_report_t report;
    nn_model_media_source_rect_t source_rect;
    bool source_hidden;
    uint64_t position_ms;
    int direction;
} nn_player_event_t;

typedef struct {
    nn_player_intent_kind_t kind;
    nn_model_media_kind_t media_kind;
    const char *id;
    nn_model_media_source_rect_t source_rect;
    uint64_t position_ms;
    int delta;
} nn_player_intent_t;

typedef struct {
    nn_player_phase_t phase;
    nn_model_player_report_t report;
    nn_model_media_source_rect_t source_rect;
    const char *source_id;
    bool controls_visible, has_frame;
    uint64_t opened_at, frame_at, hide_at, exit_at, label_until;
    int label;
} nn_player_t;

nn_player_intent_t nn_player_reduce(nn_player_t *player, nn_player_event_t event,
                                   uint64_t now, nn_player_timing_t times);
bool nn_player_spinner(const nn_player_t *player, uint64_t now, nn_player_timing_t times);
bool nn_player_crossfade(const nn_player_t *player, uint64_t now, nn_player_timing_t times);

#endif
