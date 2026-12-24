# Assistant launcher

Gate 1 approved · ISA-101 level 1 · embedded-4in3 · [Contract, flow and gestures](../features/assistant-navigation.spec.md) · [Preview](assistant-nav.html?scene=Apps)

Find installed apps from either Home page, Chat or Settings. Tap Apps in the shared bottom bar or swipe up from the bottom edge. Back, Escape or an interior swipe down restores the source page, scroll position and month. Top-edge down opens quick controls above the grid. The launcher itself issues no preference or radio commands.

Use a Back Button, Apps heading and time/status line. Lay out two rows of four large icon-and-label Buttons at 800×480. Center a single occupied row vertically. Filter hidden and unavailable registrations before paginating in registration order. Use stable route IDs. No blank button or coming-soon slot. With more than eight, swipe horizontally or use page arrows. Show the page position and stop at the ends. When the set shrinks, clamp the page. An empty registry shows EmptyState and Back. The initial local registry is synchronous and has no remote loading state.

| English | Vietnamese review | Destination |
|---|---|---|
| Chat | Trò chuyện | Existing conversation with retained messages |
| Settings | Cài đặt | Existing preferences |
| Wi-Fi | Wi-Fi | T5d confirmation, then network scan |
| Calendar | Lịch | Home page 2, current month |
| Caro | Cờ caro | [Caro](caro.spec.md), directly |
| Game | Game | [The game screen](game.spec.md), directly. Hidden until the host has a game |

Network loss still permits local navigation. Operation locks prevent launch. An accepted voice turn leaves for Chat. Keep the connection interruption confirmation and cancellation behavior. The preview uses extra local shortcuts only in the paging stress case.

Review both themes, four initial targets, nine-entry paging, empty registry, Vietnamese labels and every destination. No new app runtime or firmware registry API is required.
