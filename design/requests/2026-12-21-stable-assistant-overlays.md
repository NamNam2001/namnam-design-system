# Stable assistant overlays (T22a)

**Classification:** A, design bug. On the 800 × 480 board, the Settings
Wi-Fi confirmation blinked as the signal changed between three and four bars.
Network reports rebuilt the page and replayed the modal's enter animation.

Update visible network controls in place. Keep the confirmation and Quick
controls on the top layer when the page underneath needs a rebuild. Verify
object identity and unchanged dialog opacity across repeated network reports.
Review Settings and the Wi-Fi confirmation in both themes.
