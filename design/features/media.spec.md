# Feature F21 • YouTube and TV

The panel user can browse videos and live channels from Apps and return to the item they opened. The primary panel is 800 × 480, with the same interaction model at 1024 × 600.

| Given | When | Then |
| --- | --- | --- |
| YouTube is available | Open the app or submit a query | Show the feed or matching results in three columns. Press Enter in the header search field to submit. Clearing restores the feed. |
| A video is visible | Open it, then seek | Animate its thumbnail into the video viewport and pass the new position to the transport. |
| TV is available | Open the app and step to another channel | Show four columns, highlight the last watched channel and retain the last frame during switching. |
| A request fails | Retry | Repeat the catalog request or player open. |
| A stream ends | The transport reports END | Return to the source screen, animating toward the original thumbnail when visible. |

Apps → YouTube or TV → Player → source screen → Apps. The [panel contract](../contracts/panel-data.spec.md#f21-media) defines the catalog records, reports and intents. The coordinator owns the frozen media stream v1.1 contract. Catalog state is loading, ready, empty, offline or error. Playback transitions are specified in the [Player RFC](../rfcs/030-player.md).

Gate 1 is approved for T26. Gate 2 is pending coordinator review. Decoder latency and composition over decoded frames require firmware integration and board verification.
