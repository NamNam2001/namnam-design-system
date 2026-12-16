# RFC 024 · Chatbot shell and Home projection

Status: Approved (2026-12-17) Type: F; additive

The four [T3 screens](../requests/2026-12-16-chatbot-screens.md) need local navigation during a service outage. Building AppShell locks controller actions and owns alarms. IdleFace takes over the entire screen. Neither lifecycle fits.

## Shell

Boot → Home or required setup. Unlocked rail → Home / Chat / Settings. Accepted session → Chat. SET → confirmation → cancel to origin or start setup. Setup owns exit until confirmed cancellation or success. A live turn locks navigation. Activation or upgrade takes priority over local requests and suspends idle return. Ordinary Wi-Fi loss changes its icon and label independently of service reachability.

Use StatusBar, NavRail and Dialog. Show a labeled StatusDot for assistant state on Home and Chat. Do not signal microphone activity without a capture report. Keep operation feedback visible in the bar or active setup area. The shell never starts an audio session.

## Home projection

Waiting → valid or unavailable separately for time and weather. Fresh → stale on expiry or refresh fault → fresh on recovery. Display the last observation and update time while stale. Compare forecast and lunar keys with the current local day on every date or offset change. Suppress mismatches. Firmware supplies local facts and freshness, the UI formats them. Home is read only.

Both renderers use existing type and layout roles, one prominent tabular clock and a separate weather column. No new tokens. Review the [Home stress strings](../screens/home-clock.spec.md), all eight condition glyphs and independent network and service loss at native size.
