# RFC 027 · Wi-Fi setup

Status: Approved (2026-12-17) Type: F; additive

First boot and confirmed re-provisioning share [setup](../screens/wifi-setup.spec.md). A QR widget alone cannot determine whether an access point is still live.

Start → reported QR or BluFi ready → joining → saving → confirmed saved join → Continue. Switch or retry starts a fresh attempt. Discard obsolete outcomes and retire access details when leaving ready. Failed switch → reported surviving method or failure. T7 reports timeout and phase-specific errors. Only a permitted re-provision wait or failure allows cancellation → teardown confirmed → origin. First-run success returns Home, replacement success returns Settings. Internet loss alone has no effect. Operation locks outrank all setup actions.

Use the same light QR plate in both themes with visible manual SSID and portal URL. Bluetooth uses text instructions and device name. Label progress, failures and next actions. Allow long instructions to scroll independently. No new tokens. T7 must confirm payload bounds, protected network fallback, companion identity and teardown behavior. Review on both renderers, then scan on glass at Gate 3.
