# RFC 023 · TranscriptBubble

Status: Approved (2026-12-17) Type: E; additive

User recognition and assistant playback both need a labeled, wrapping paragraph that can change as words arrive. ListItem has row actions and truncated text. Neither belongs in a transcript. Follow the HIG reading order and ISA-101 neutral surfaces.

- Anatomy uses nn-bubble with __role and __text. No modifiers. The caller supplies the speaker, plain text and localized partial or incomplete suffix.
- Partial (busy, ellipsis) → final (complete) or interrupted (Incomplete). Empty text reserves the speaker line. The widget has no timers, scrolling, identity or device state.
- Group each message as an article, always show the author and allow long words to break. No focus or hit area. The transcript owns chronological order and tail following.
- bubble.* aliases cover surface, radius, spacing and foreground. Use caption and body type. LVGL wraps two labels in a content-height column and replaces them in place.
- Review both roles, all three outcomes, empty and mixed-language long text in both themes. See [Chat](../screens/chat.spec.md).
