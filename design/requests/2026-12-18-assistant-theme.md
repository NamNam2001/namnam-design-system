# Assistant theme (F19, T18a)

**Classification:** H, feature. Scope and the single LVGL review gate were approved on December 18, 2026.

People using the panel in daylight or at night can choose Dark, Light, or Auto.
Dark is the default. Auto uses local time: dark from 18:00 through 05:59,
light from 06:00 through 17:59.

- In Settings → Display, tapping a segment requests that mode. In Quick
  controls, tapping Theme requests the next mode in Dark → Light → Auto order.
- The current selection remains the mode reported by the device. Auto names
  the current appearance. During save the control shows Saving. On failure
  or timeout the reported selection stays visible and the control can retry.
- Changing appearance restyles the live LVGL objects. Review both appearances
  on all assistant routes at 800 × 480, the selected and pending states,
  dimming, and Vietnamese chat text. Check that 20 switches preserve objects
  and return the LVGL heap to the same live usage.

[Settings](../screens/chatbot-settings.spec.md) ·
[Quick controls](../screens/quick-controls.spec.md) ·
[Additive v4 device UI contract](../../ui-embedded/modules/chatbot/README.md)
