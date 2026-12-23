#ifndef NN_PLAYER_H
#define NN_PLAYER_H

#include "nn_model.h"

typedef enum { NN_PLAYER_CLOSED, NN_PLAYER_ACTIVE, NN_PLAYER_EXITING } nn_player_phase_t;
typedef enum {
    NN_PLAYER_TICK, NN_PLAYER_OPEN, NN_PLAYER_REPORT, NN_PLAYER_TOGGLE_CONTROLS,
    NN_PLAYER_CLOSE, NN_PLAYER_INTERACT, NN_PLAYER_PAUSE, NN_PLAYER_SEEK, NN_PLAYER_SKIP, NN_PLAYER_STEP, NN_PLAYER_RETRY,
    NN_PLAYER_SWIPE,   /* A channel step by gesture: the picture stays free and the banner names the channel. */
    NN_PLAYER_SHOW,    /* Opens event.overlay, or closes it when it is open already. */
    NN_PLAYER_REQUEST, /* Asks the host for event.request with event.id or event.value. */
    NN_PLAYER_NOTICE,  /* The host shows event.notice over a video, or takes it away. */
} nn_player_event_kind_t;
typedef enum {
    NN_MEDIA_NONE, NN_MEDIA_OPEN, NN_MEDIA_CLOSE, NN_MEDIA_TOGGLE_PAUSE,
    NN_MEDIA_SEEK, NN_MEDIA_SEEK_REL, NN_MEDIA_CHANNEL_STEP, NN_MEDIA_RETRY,
    NN_MEDIA_TUNE,         /* id: a channel of the catalog. */
    NN_MEDIA_LAST_CHANNEL, /* id: the channel that was reported as the last one. */
    NN_MEDIA_FAVORITE,     /* id, value: 1 adds and 0 removes. */
    NN_MEDIA_VOLUME, NN_MEDIA_BRIGHTNESS, /* value */
    NN_MEDIA_MUTE,         /* value: 1 mutes. */
    NN_MEDIA_SLEEP,        /* value: minutes, 0 turns the timer off. Also for videos. */
    NN_MEDIA_SCHEDULE,     /* id */
    NN_MEDIA_QUICK_CONTROLS,
    NN_MEDIA_VIDEO_STEP,     /* delta: -1 the video watched before, 1 the first of the next videos. */
    NN_MEDIA_PLAY,           /* id: one of the next videos. */
    NN_MEDIA_NEXT_LIST,      /* id: the open video, whose next videos are wanted. */
    NN_MEDIA_AUTOPLAY,       /* value: 1 turns it on. */
    NN_MEDIA_CANCEL_NEXT,    /* The next video must not start by itself. */
    NN_MEDIA_STILL_WATCHING, /* The viewer is there. */
} nn_player_intent_kind_t;
/* What lies over the picture besides the bars. At most one is open. */
typedef enum {
    NN_PLAYER_OVERLAY_NONE, NN_PLAYER_OVERLAY_CHANNELS, NN_PLAYER_OVERLAY_VOLUME,
    NN_PLAYER_OVERLAY_MORE, NN_PLAYER_OVERLAY_SCHEDULE,
    NN_PLAYER_OVERLAY_NEXT, /* The drawer of a video, as CHANNELS is for TV. */
} nn_player_overlay_t;

typedef struct {
    uint32_t controls, spinner, zoom, fade, label, banner;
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
    nn_player_overlay_t overlay;
    nn_player_intent_kind_t request;
    const char *id;
    int value;
    nn_model_media_notice_kind_t notice;
} nn_player_event_t;

typedef struct {
    nn_player_intent_kind_t kind;
    nn_model_media_kind_t media_kind;
    const char *id;
    nn_model_media_source_rect_t source_rect;
    uint64_t position_ms;
    int delta;
    int value;
} nn_player_intent_t;

typedef struct {
    nn_player_phase_t phase;
    nn_model_player_report_t report;
    nn_model_media_source_rect_t source_rect;
    const char *source_id;
    bool controls_visible, has_frame;
    uint64_t opened_at, frame_at, hide_at, exit_at, label_until;
    int label;
    nn_player_overlay_t overlay;
    uint64_t banner_until;
    nn_model_media_notice_kind_t notice;
} nn_player_t;

/* A drawer covers the right side and takes the place of the bars. */
static inline bool nn_player_drawer(nn_player_overlay_t overlay)
{
    return overlay == NN_PLAYER_OVERLAY_CHANNELS || overlay == NN_PLAYER_OVERLAY_NEXT;
}

nn_player_intent_t nn_player_reduce(nn_player_t *player, nn_player_event_t event,
                                   uint64_t now, nn_player_timing_t times);
bool nn_player_spinner(const nn_player_t *player, uint64_t now, nn_player_timing_t times);
/* The bars are drawn. A drawer takes their place. */
bool nn_player_bars(const nn_player_t *player);
/* The channel is named over the free picture: while it switches and for a moment after. */
bool nn_player_banner(const nn_player_t *player);
/* Back 10 s, play and forward 10 s stand in the middle. A notice with a button takes their room. */
bool nn_player_middle(const nn_player_t *player, uint64_t now, nn_player_timing_t times);
bool nn_player_crossfade(const nn_player_t *player, uint64_t now, nn_player_timing_t times);

#endif
