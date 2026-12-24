/* Shared by the parts of the player renderer. Not for hosts. */
#pragma once
#include "nn_channel_drawer.h"
#include "nn_player_lvgl.h"
#include "nn_press.h"

#define NN_PLAYER_ICON_BACK u8"\ue5c4"

struct nn_player_lvgl {
    nn_player_t model;
    nn_player_lvgl_config_t config;
    lv_obj_t *home, *root, *backdrop, *source, *frame, *zoom, *controls, *slider, *elapsed, *skip;
    const lv_obj_t *cover;
    lv_timer_t *timer;
    lv_point_t down;
    lv_area_t fullscreen, source_rect;
    char report_id[481]; /* 120 UTF-8 code points plus terminator. */
    char source_id[481]; /* The channel or video that was opened. */
    uint32_t zoom_key;   /* Of the handle behind the zoom picture. */
    uint64_t now, tap_at;
    uint32_t tick;
    int tap_side, painted_skip;
    bool started_touch, tap_pending, painted_spinner, painted_middle, adopting;
    /* The controls, or the schedule in its popover, are painted once the finger is up. */
    nn_press_hold_t hold;
    bool late, schedule_late;

    /* Reported by the host. */
    nn_model_media_device_t device;
    nn_model_tv_state_t tv;
    nn_model_tv_schedule_t schedule;
    nn_player_schedule_state_t schedule_state;
    /* TV controls, NULL while they are not painted. */
    lv_obj_t *drawer, *title, *programme, *star, *volume_action, *last_action, *bottom, *popover;
    lv_obj_t *level[2], *readout[2], *mute, *sleep, *sleep_left, *schedule_title; /* level: volume and brightness. */
    nn_player_overlay_t painted_popover;
    int32_t range[2][2]; /* Painted lowest and highest value of each level. */
    nn_channel_drawer_place_t place;

    /* YouTube. The next videos are borrowed, the rest is copied. */
    nn_model_video_state_t video;
    nn_model_video_feed_t next_videos;
    nn_player_list_state_t next_state;
    char notice_title[481];
    uint64_t notice_position_ms;
    int notice_seconds;
    nn_model_media_notice_kind_t painted_notice; /* What notice_line belongs to. */
    lv_obj_t *previous, *next, *autoplay, *notice_line; /* NULL while they are not painted. */
};

static inline bool nn_player_popover(const nn_player_t *model)
{
    return model->overlay != NN_PLAYER_OVERLAY_NONE && !nn_player_drawer(model->overlay);
}

const char *nn_player_copy(const nn_player_lvgl_t *ui, const char *en, const char *vi);
lv_obj_t *nn_player_layer(lv_obj_t *parent);
/* Text on the scrim. A line fills its parent and ends in dots. */
lv_obj_t *nn_player_words(lv_obj_t *parent, const char *text, int32_t size, uint16_t weight);
lv_obj_t *nn_player_line(lv_obj_t *parent, const char *text, int32_t size, uint16_t weight);
lv_obj_t *nn_player_bar(lv_obj_t *parent, lv_align_t align);
/* command: an nn_player_event_kind_t, or -1 for one channel back. */
lv_obj_t *nn_player_action(nn_player_lvgl_t *ui, lv_obj_t *parent, const char *icon, const char *label, int command);
void nn_player_on_button(lv_event_t *event);

/* The picture that covers the panel while the player opens or closes: another list, or with a handle, that picture. */
void nn_player_zoom_refresh(nn_player_lvgl_t *ui, nn_model_image_handle_t handle);
/* How far what stands in the middle moves to the left beside an open panel, and up beside bars of different height. */
int32_t nn_player_side_shift(const nn_player_lvgl_t *ui);
int32_t nn_player_middle_shift(const nn_player_lvgl_t *ui);
/* As much of the text as fits, without half a character. */
void nn_player_copy_text(char *out, size_t size, const char *text);
lv_obj_t *nn_player_live(const nn_player_lvgl_t *ui, lv_obj_t *parent);

void nn_player_tv_top(nn_player_lvgl_t *ui, lv_obj_t *top, lv_obj_t *labels);
void nn_player_tv_paint(nn_player_lvgl_t *ui);
/* The objects of the bars are gone. */
void nn_player_tv_forget(nn_player_lvgl_t *ui);
void nn_player_tv_opened(nn_player_lvgl_t *ui);
/* An action that opens a panel, and the two that every kind ends with: volume and more. */
lv_obj_t *nn_player_panel_action(nn_player_lvgl_t *ui, lv_obj_t *parent, const char *icon, const char *label,
                                 nn_player_overlay_t overlay);
void nn_player_panel_actions(nn_player_lvgl_t *ui, lv_obj_t *parent);
const lv_image_dsc_t *nn_player_drawer_image(void *ctx, nn_model_image_handle_t handle);

/* YouTube, in nn_player_video.c. */
void nn_player_video_paint(nn_player_lvgl_t *ui, bool middle);
/* Last, over the bars and beside an open panel. */
void nn_player_notice_paint(nn_player_lvgl_t *ui);
void nn_player_video_forget(nn_player_lvgl_t *ui);
/* Another video, or none: nothing refers to the next videos of the old one. */
void nn_player_video_changed(nn_player_lvgl_t *ui);
/* changed: the same kind says something else, so it is painted again. */
void nn_player_lvgl_set_notice(nn_player_lvgl_t *ui, nn_model_media_notice_kind_t kind, bool changed);
/* The popovers, in nn_player_popover.c. */
void nn_player_schedule_paint(nn_player_lvgl_t *ui);
void nn_player_popover_paint(nn_player_lvgl_t *ui);
void nn_player_popover_forget(nn_player_lvgl_t *ui);
void nn_player_popover_refresh(nn_player_lvgl_t *ui);
const nn_model_channel_t *nn_player_tv_channel(const nn_player_lvgl_t *ui);
