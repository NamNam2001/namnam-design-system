# RFC 026 · Local preferences

Status: Approved (2026-12-17) Type: F; additive

[Settings](../screens/chatbot-settings.spec.md) and the shell share a reported panel locale. Volume also changes by hardware keys. P1 device commands would wrongly depend on the network.

Loading → reported → desired on completed drag or segment selection → matching result. On success apply the report. On refusal or timeout restore the latest report and label the error. An independent key update revises the rollback value. Reject duplicates and stale replies. Network loss leaves both controls usable. Operations block changes.

Use one Slider, one SegmentedControl with autonyms, a single Wi-Fi row and a Cancel-first Dialog. Show model and version as literal text. Keep all controls labeled and wrap long identifiers in the scrolling column. Both renderers use existing tokens. Review language persistence with firmware. Speech locale is outside this adapter.
