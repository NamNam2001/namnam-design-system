#pragma once
#include "nn_player_lvgl.h"

typedef struct nn_media_app nn_media_app_t;
typedef enum {
    NN_MEDIA_CATALOG_LOADING, NN_MEDIA_CATALOG_READY, NN_MEDIA_CATALOG_EMPTY,
    NN_MEDIA_CATALOG_OFFLINE, NN_MEDIA_CATALOG_ERROR
} nn_media_catalog_state_t;

/* What load_topic gets for the two chips that are always there. Any other value is an id from nn_media_app_set_topics. */
#define NN_MEDIA_TOPIC_SUGGESTED ""
#define NN_MEDIA_TOPIC_RECENT "@recent"

typedef struct {
    void *ctx;
    bool vi, still_frame, reduced_motion; /* See nn_player_lvgl_config_t. */
    bool video_brightness; /* The host can dim the panel while video has it. Without it More has no brightness row. */
    /* Query text is borrowed for this callback. Copy it before returning to queue work. */
    void (*load)(void *ctx, nn_media_app_t *app, nn_model_media_kind_t kind, const char *query);
    /* YouTube by topic. Answer with nn_media_app_catalog, like load, also when there is nothing or it failed. Answer only
     * the newest request of load and load_topic, and drop older answers. A search goes to load, and clearing it comes back here.
     * After a video closes, the recent videos are asked for again while the old list is still on screen. The topic is
     * borrowed for this callback. NULL: no chips, and load is called with an empty query instead. */
    void (*load_topic)(void *ctx, nn_media_app_t *app, const char *topic);
    /* How much of a video was watched, 0 to 100. 0 shows no bar. Asked while cards are painted and when the player has
     * closed, so answer from memory. NULL: no bars. */
    int (*watched)(void *ctx, const char *id);
    void (*send)(void *ctx, nn_media_app_t *app, const nn_player_intent_t *intent);
    /* Sees every intent first. True: it is done and does not reach send. The assistant app sets this by itself to
     * serve volume, mute, brightness and the quick controls. */
    void *control_ctx;
    bool (*control)(void *control_ctx, const nn_player_intent_t *intent);
    /* NULL while the image is not here yet. Announce it with nn_media_app_image_ready. */
    const lv_image_dsc_t *(*image)(void *ctx, nn_model_image_handle_t handle);
    /* The app was hidden and holds no catalog or image reference any more. */
    void (*left)(void *ctx, nn_media_app_t *app);
} nn_media_config_t;

/* All methods run on the LVGL task.
 *
 * Who owns what. Borrowed means: keep the records and every text they point to unchanged until the release. The release
 * happens before the named call returns, so the old data may be freed right after it.
 *
 * Video feed                  Borrowed when nn_media_app_catalog returns true for YouTube, whatever the state. Released
 *                             by the next call that returns true for YouTube, by nn_media_app_show of either kind, and
 *                             by hide or destroy.
 * TV channels                 The same for TV, and on its own: both can be borrowed at once. An accepted feed does not
 *                             release the channels, and accepted channels do not release the feed. This happens when a
 *                             TV session plays over the YouTube screen.
 *                             After false the app keeps the data it had: free the refused data, not the older.
 * Image descriptors, pixels   Borrowed when the image callback returns them, and released together with the feed or
 *                             channels or next videos that name the handle. To change one earlier, put the new picture in place and
 *                             call nn_media_app_image_ready in the same turn of the LVGL task, also when the descriptor
 *                             is the same. A new list alone paints a picture again only if its handle or descriptor
 *                             differs. The handle passed to nn_media_app_image_ready may be of any list, old or new.
 * TV state                    Borrowed by every nn_media_app_set_tv, even while the app is hidden. Released by the next
 *                             nn_media_app_set_tv, and by hide while the app is visible. So send it again after each
 *                             show or adopt.
 * Schedule                    Borrowed only if it answers the schedule that is open now. Released by the next
 *                             nn_media_app_schedule for that channel, when the schedule or the player closes, when
 *                             the channel changes, and by hide. Holding it until the next schedule or hide is safe.
 * Next videos                 Borrowed when nn_media_app_next returns true. Released by the next call that returns true, by
 *                             nn_media_app_switch and any other report that changes the video, when the player closes,
 *                             and by show, hide or destroy. Holding it until the next accepted list or hide is safe.
 * Topics                      Copied. They stay through show and hide until the next nn_media_app_set_topics.
 * Video of a switch           Copied: id, title and channel. The picture is not used.
 * Notice, video state         Copied.
 * Watched percent             Asked for, never kept.
 * Device record               Copied.
 * Player report               Copied. The error code is not kept.
 * Title and id of adopt       Copied.
 * Intents and queries         Borrowed by the host for the callback only. The id of an intent is a copy that lives until
 *                             the callback returns, so the callback may replace or free the list it was chosen from, for
 *                             example with nn_media_app_switch for NN_MEDIA_PLAY.
 *
 * Hide also happens inside the app: on Back, when an adopted session closes, and when the assistant needs the screen.
 * The left callback reports each one, after the release. Hiding an app that is hidden already does nothing and releases nothing: a TV state
 * that was sent while hidden stays borrowed.
 *
 * Refused catalogs. Video feeds: while the player is active or exiting (the next videos have a call of their own). TV lists: while the player exits or plays a video,
 * and while TV plays also every state other than READY, if there is a list already. All: while the app is hidden, or for
 * the kind that is not on screen. The one exception: while TV plays over the YouTube screen, TV lists are accepted by the
 * rules for TV above. A TV list with the same channels updates in place, and so
 * does a feed with the same videos. */
nn_media_app_t *nn_media_app_create(lv_obj_t *parent, const nn_media_config_t *config);
void nn_media_app_show(nn_media_app_t *app, nn_model_media_kind_t kind);
void nn_media_app_hide(nn_media_app_t *app);
void nn_media_app_destroy(nn_media_app_t *app);
/* False when refused, see above. Offer a refused list again once the player has closed. */
bool nn_media_app_catalog(nn_media_app_t *app, nn_model_media_kind_t kind, nn_media_catalog_state_t state,
                          const nn_model_video_feed_t *feed, const nn_model_channel_catalog_t *channels);
/* What the panel reports. Values are painted in place, so call these whenever something changes. NULL clears the TV state. */
void nn_media_app_set_device(nn_media_app_t *app, const nn_model_media_device_t *device);
void nn_media_app_set_tv(nn_media_app_t *app, const nn_model_tv_state_t *state);
/* The answer to NN_MEDIA_SCHEDULE. Ignored unless that schedule is still open. */
void nn_media_app_schedule(nn_media_app_t *app, const char *id, nn_media_catalog_state_t state,
                           const nn_model_tv_schedule_t *schedule);

/* ---- YouTube ---- */

/* The chips after the two that are always there, at most 8. NULL or none: only those two. Call it at any time. When the
 * topic on screen is gone, the suggestions are loaded. */
void nn_media_app_set_topics(nn_media_app_t *app, const nn_model_video_topics_t *topics);
/* Whether autoplay is on, and whether there is a video before and after this one. Painted in place. */
void nn_media_app_set_video(nn_media_app_t *app, const nn_model_video_state_t *state);
/* The host starts another video in the open player: after NN_MEDIA_VIDEO_STEP or NN_MEDIA_PLAY, or by autoplay. Names the
 * video and reports it as SWITCHING. The reports of this video follow, and those of the old one are ignored from here on.
 * False if no video is open. */
bool nn_media_app_switch(nn_media_app_t *app, const nn_model_video_item_t *video);
/* The videos after the one with this id, for the drawer. Send them when a video starts, or as the answer to
 * NN_MEDIA_NEXT_LIST, which comes when the drawer opens, from its Retry, and when the video changes while it is open. A host whose list is here already may
 * ignore it. False when refused: that video is not the open one. The drawer shows LOADING until the first answer. */
bool nn_media_app_next(nn_media_app_t *app, const char *id, nn_media_catalog_state_t state, const nn_model_video_feed_t *feed);
/* One notice at a time over the open video. The host decides how long: call it again with other seconds, and with NULL or
 * kind NONE to take it away. It also goes with its button, with another video and with the player. Ignored without an open video.
 *   RESUMED         "Continues from m:ss" of position_ms.
 *   NEXT            title and seconds until it plays, and a button: NN_MEDIA_CANCEL_NEXT. Report the video as PAUSED at its end
 *                   meanwhile, because ENDED closes the player. Then switch, or report ENDED.
 *   STILL_WATCHING  a button: NN_MEDIA_STILL_WATCHING, and the seconds that are left unless 0. */
void nn_media_app_notice(nn_media_app_t *app, const nn_model_media_notice_t *notice);
/* Panel pixels of the picture in a row of the next videos: 128 x 72 in both panel profiles, exactly 16:9. Larger ones are
 * scaled down once for each row in view. A row shows a plain plate until nn_media_app_image_ready names its handle. */
void nn_media_app_row_image_size(int32_t *width, int32_t *height);

/* Updates the cards and drawer rows of this handle in place. */
void nn_media_app_image_ready(nn_media_app_t *app, nn_model_image_handle_t handle);
/* Panel pixels of a card's picture. An image of this size is drawn without scaling. False before show. */
bool nn_media_app_image_size(const nn_media_app_t *app, int32_t *width, int32_t *height);
/* The same path as the field and Enter, or a tap on a card. False when not possible now. */
bool nn_media_app_search(nn_media_app_t *app, const char *query);
bool nn_media_app_open(nn_media_app_t *app, size_t index);
/* The same as a tap on a chip. TV: 0 shows all channels, 1 the favourites, 2 and up the groups. YouTube: 0 loads the
 * suggestions, 1 the recent videos, 2 and up the topics of the host. */
bool nn_media_app_filter(nn_media_app_t *app, size_t index);
/* True while the search keyboard is open. */
bool nn_media_app_editing(const nn_media_app_t *app);
/* Shows the player for a session that was started elsewhere. Closing it returns to what was visible before.
 * The title is copied. False while another player is open. */
bool nn_media_app_adopt(nn_media_app_t *app, nn_model_media_kind_t kind, const char *id, const char *title);

typedef struct {
    bool visible;
    nn_model_media_kind_t kind;
    nn_media_catalog_state_t catalog;
    const char *query; /* Borrowed. Empty without a search field. */
    size_t count;
    int32_t scroll_y;
    size_t first_visible; /* The first card in view, or row of the open drawer: a hint for loading pictures. */
    bool drawer;
} nn_media_app_info_t;
nn_media_app_info_t nn_media_app_info(const nn_media_app_t *app);
/* The layer that covers the screen, for a snapshot. It is opaque while visible and off the plane. */
lv_obj_t *nn_media_app_root(nn_media_app_t *app);
void nn_media_app_report(nn_media_app_t *app, const nn_model_player_report_t *report);
lv_obj_t *nn_media_app_results(nn_media_app_t *app);
nn_player_lvgl_t *nn_media_app_player(nn_media_app_t *app);
