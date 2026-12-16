# RFC 025 · Chat session

Status: Approved (2026-12-17) Type: F; additive

[Chat](../screens/chat.spec.md) and the shell need one authoritative turn guard. A generic scrolling List cannot settle audio requests or correlate transcript updates.

Idle → connecting → listening → reply pending (Thinking) → speaking → idle. Active → interrupt pending → matching stop or terminal report → idle. Refusal or timeout restores the current activity with an error and retry. Failure, offline and fatal results close partials. An idle monotonic deadline runs only in reachable, unobstructed Chat and restarts on interaction or fresh Idle.

Accept ordered session and turn identifiers and increasing message revisions. Each revision replaces a complete plain UTF-8 snapshot. Final messages freeze. Ignore closed turns. Bound retained lines and bytes. Batch updates per UI poll. Follow the tail only while at the bottom. T6 must confirm bounds, timing and delivery order.

Use TranscriptBubble, EmptyState, an explicit phase label, StatusDot and Interrupt Button outside the scroll area. No new tokens. Both renderers preserve readable history on link loss. Review mixed EN/VI, replacement characters, stop races and long turns.
