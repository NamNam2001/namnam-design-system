# RFC 028 • VideoCard

Draft for Gate 2. Type E. YouTube feed and search need a single touch target for a 16:9 image, badge, two-line title and one-line channel. DeviceCard is designed around device readings and independent controls. The `nn-video-card` widget takes text and an image handle resolved by the host. The thumbnail supplies the source rectangle for playback animation.

T32 adds two parts. A bar on the lower edge of the picture shows how much was watched, in the accent colour like the progress of a ChannelTile, and is absent at 0. `nn-video-card--row` is a flat row for the drawer of the next videos: a picture of exactly 128 × 72, the title on two lines and the duration. A row shows a plain plate until its picture arrives, which may never happen. LVGL: `nn_media_card_set_progress` and `nn_video_card_row_create`.

Support default, pressure, focus, disabled and pointer hover. Use button semantics and keep the image decorative when the adjacent title identifies it. Use semantic surface and text tokens, with component aliases for card geometry. Typography follows the same hierarchy on web and LVGL. This is additive and follows Material 3 card anatomy and the NamNam flat surface guidance.
