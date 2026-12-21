# Screen: Chat

Status: Gate 1 approved by the owner on 2026-12-16

Brief: [T3 chatbot screens and shared navigation](../requests/2026-12-16-chatbot-screens.md)

ISA-101 level: 3 detail · Platform: embedded-4in3

**Purpose.** Make it clear when the assistant is listening, preparing a reply or speaking, show the current conversation, and allow the user to stop a turn.

**Structure.** Chatbot shell › StatusBar › assistant status › scrolling transcript › shared bottom bar. The transcript extends to the bar with no extra scroll padding. During Listening, Thinking and Speaking, put a standard small Button at the right of the voice status row, centered vertically with the status. Use the filled Material Symbols Rounded Stop icon and the label “Interrupt” / “Ngắt”. The row uses the button height plus token padding. When interrupt is unavailable the row contains only the status. The bar offers Home, Settings, Calendar and Apps. The top edge opens quick controls. Transcript bubbles are read-only, in chronological order, with “You” or “Assistant” visible and associated with their text. Use neutral surfaces and role labels.

**Navigation.** Enter from a bottom bar or Apps, or when the firmware accepts “Hi ESP” or PLAY and starts a session. The launcher opens Chat in the current reported phase. In Idle, return to Home-clock after the configured inactivity interval, measured with a monotonic clock. Arm it on entry to Idle and refresh it on local interaction in Chat, including scrolling. Suspend it during active turns, interrupt pending, activation, upgrade, and while an error/offline result needs attention. Restart it when a new Idle phase is reported. Home and Settings are available after the turn settles, or after interruption. Coming back from a visit to another page within the same session retains the available transcript.

**Data.**

| Field | Source | Presentation |
|---|---|---|
| Assistant phase and reachability | Firmware assistant and service status (T6) | Firmware is authoritative for microphone and audio state. |
| Request sent / reply pending | Firmware turn boundary (T6) | Drives “Thinking” between accepted input and the first reported playback. Thinking is a UI phase derived from an event, not an extra Assistant state. |
| Session, turn and message identity, role, text update and terminal outcome | Firmware display adapter from voice/STT and reply events (T6) | Update the matching bubble in place. Firmware lead confirms incremental availability for both roles and event ordering. Render a final-only message if that is the source's only event. |
| Interrupt intent and matching result or state report | Firmware audio/session control | Pending renders the requested stop. Firmware acknowledgment or a matching terminal report settles it. |
| Idle deadline and transcript bounds | Product policy, confirmed with T6 | Session-only display buffer. Agree the timeout and memory bounds before composition. |

**Screen states.**

| UI | Source and behavior |
|---|---|
| Ready / empty | Idle with the service available. Show “Say Hi ESP” and “No messages yet” if the session has no transcript. |
| Connecting | Assistant Connecting. Show “Connecting…”. Keep previous bubbles available to read. |
| Listening | Assistant Listening with active capture. Show “Listening…” and update the current user bubble as recognized text arrives. |
| Thinking | Input has been accepted and firmware reports a reply pending. Show “Thinking…” and retain the final or last partial user text. |
| Speaking | Assistant Speaking. Show “Speaking…” and update the assistant bubble as reply text arrives. The Interrupt Button stays visible. |
| Interrupt in flight | Show “Stopping…” in the busy Button with its spinner in the icon slot. Block repeat requests and keep the reported activity visible until the stop settles. |
| Error | On a recoverable turn error, show “Try saying Hi ESP again” once firmware permits retry. On FatalError show “Assistant unavailable”. Preserve final bubbles and label interrupted partials “Incomplete”. |
| Offline | When Wi-Fi or the assistant service is unavailable, show “Assistant offline” and keep the transcript readable. New turns require service recovery. Wi-Fi details remain in StatusBar. |
| Setup / activation / upgrade | WifiConfiguring routes to Wi-Fi setup. Activating and Upgrading show shell operation feedback and suspend turn controls. |

**Long-flow statechart.**

```text
Idle → Connecting (if needed) → Listening → Thinking → Speaking → Idle
Listening / Thinking / Speaking → Interrupt requested → confirmed stop → Idle
Interrupt requested → refused or timed out → latest reported phase + stop error
Active turn → session or link failure → Error / Offline → reported phase on recovery
Idle + inactivity deadline → Home-clock
```

Stop requests apply only to the active turn. If a stop is refused or times out, show “Could not stop” in a transient error Toast. Keep the Interrupt Button available for retry while the activity continues. Close partial messages on termination and ignore late updates for closed turns. Append or replace text in the matching role's bubble as defined by the adapter. Follow the latest bubble only while the view is at the tail. Preserve the scroll position when the reader scrolls up.

**Safety rules.** Selecting Chat opens the current view. The microphone indication follows firmware capture state. Guard navigation during active or pending turn transitions and keep Interrupt reachable during listening, thinking and speaking. A dropped link leaves the transcript readable and local navigation available once the affected turn has terminated. Render received text as plain text, normalize to NFC and use a readable replacement for unsupported glyphs under the agreed font policy.

**Widgets used.** StatusBar, bottom navigation Buttons, StatusDot, Button, Banner and scrollable List behavior (have). Transcript bubbles (new E), Chat session model (new F), and embedded voice/action icons (C) are listed in the brief.

**Content.**

| English | Vietnamese |
|---|---|
| You / Assistant | Bạn / Trợ lý |
| Say Hi ESP / No messages yet | Nói Hi ESP / Chưa có tin nhắn |
| Connecting… / Listening… / Thinking… / Speaking… | Đang kết nối… / Đang nghe… / Đang suy nghĩ… / Đang nói… |
| Interrupt / Stopping… / Could not stop | Ngắt / Đang dừng… / Không thể dừng |
| Incomplete / Assistant offline | Chưa hoàn tất / Trợ lý ngoại tuyến |
| Assistant unavailable / Try saying Hi ESP again | Trợ lý không khả dụng / Hãy thử nói Hi ESP lần nữa |

Preserve transcript language, including accents, as received. Use locale formatting for any UI-generated numbers. Stress-test the Vietnamese retry label alongside a long, mixed-language bubble, an unbroken word and unsupported characters.

**Platform notes.** At native 800×480, only the transcript scrolls. Wrap body text and unusually long words inside the bubble. Cap buffered history and coalesce bursts of text updates without losing final text. Measure the limits with T6 on the board. Update the affected status or bubble region and avoid continuous animation.

**Done criteria.** Gate 1 reviews the phase mapping, navigation lock, stop semantics, streaming data needs and idle policy. Later verify accepted wake and PLAY, partial-to-final updates in both roles, interrupted and failed-stop paths, reconnect and fatal error, stable scroll, and idle return after a settled turn.
