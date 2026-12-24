# Feature F21 • YouTube and TV

The panel user can browse videos and live channels from Apps and return to the item they opened. The primary panel is 800 × 480, with the same interaction model at 1024 × 600.

| Given | When | Then |
| --- | --- | --- |
| YouTube is available | Open the app or submit a query | Show the feed or matching results in three columns. Press Enter in the header search field to submit. Clearing restores the feed. |
| A video is visible | Open it, then seek | Animate its thumbnail into the video viewport and pass the new position to the transport. |
| TV is available | Open the app | Show channels in three columns with the programme on air, below filters for all, favourites and the groups in the data. Outline the last watched channel. |
| TV plays | Step, swipe, or press Last | Retain the last frame during switching and name the new channel. |
| TV plays | Open Channels and choose one | Switch and keep the drawer open. A tap on the picture closes it. |
| TV plays | Tap the star | Add or remove the channel from the favourites, which the panel keeps. |
| TV plays | Open Volume or More | Set volume, the sleep timer and, where the panel can dim video, brightness, or read the schedule of the channel. |
| YouTube is open | Choose a topic | Load it. Suggested and Recent are always there, the other topics come from the host. Recent without videos says what will appear there. |
| A video was partly watched | See its card, then open it | Show a bar on the picture. The host starts at that position and a notice names it for a moment. |
| A video plays | Press back 10, play or pause, forward 10, Previous or Next | Send the step. Previous and Next are disabled at the ends of the queue. |
| A video plays | Open Up next and choose one | Play it and close the drawer. |
| A video ends with Autoplay on | Wait or press Cancel | Count down to the next video and play it, or stay on the last frame. |
| Nobody has touched the panel for long | See "Still watching?" | Continue on a tap. The host stops playback otherwise. |
| A request fails | Retry | Repeat the catalog request or player open. |
| A stream ends | The transport reports END | Return to the source screen, animating toward the original thumbnail when visible. |

Apps → YouTube or TV → Player → source screen → Apps. The [panel contract](../contracts/panel-data.spec.md#f21-media) defines the catalog records, reports and intents. The coordinator owns the frozen media stream v1.1 contract. Catalog state is loading, ready, empty, offline or error. Playback transitions are specified in the [Player RFC](../rfcs/030-player.md).

Gate 1 is approved for T26 and, on 2026-12-23, for the TV part of T32. The YouTube part follows the design that was approved with it. Gate 2 is pending coordinator review. Decoder latency and composition over decoded frames require firmware integration and board verification.
