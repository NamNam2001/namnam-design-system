# Assistant navigation · Gate 2

[Open the interactive preview](../../assistant-nav.html) · [Feature and v3 contract](../../../features/assistant-navigation.spec.md) · [Quick controls](../../quick-controls.spec.md) · [Home](../../assistant-home.spec.md) · [Launcher](../../assistant-launcher.spec.md)

Each image opens at 800×480. These are browser captures of local fixtures with the 4.3-inch tokens. Use the first four pairs to review the main layouts. The remaining pairs exercise retained context, connection and mute status, density and translation. The device uses English controls. The last two pairs stress the alternative design locale.

Pull down from the top to open controls and swipe up to dismiss. On Home, swipe up from the bottom to open Apps. Swipe left on the clock to open the calendar. Swipe the table to browse months or swipe right on the footer to return to the clock. The preview covers three illustrative months, November 2026 through January 2027. The [native LVGL gallery](lvgl.md) uses locally computed lunar dates. Brightness availability and touch thresholds still need review on the device.

### Home 1 · Clock and forecast

| Dark | Light |
|---|---|
| [![Home 1 · Clock and forecast, dark](home-dark-en.png)](home-dark-en.png) | [![Home 1 · Clock and forecast, light](home-light-en.png)](home-light-en.png) |

### Home 2 · Lunar calendar

| Dark | Light |
|---|---|
| [![Home 2 · Lunar calendar, dark](calendar-dark-en.png)](calendar-dark-en.png) | [![Home 2 · Lunar calendar, light](calendar-light-en.png)](calendar-light-en.png) |

### Controls over Home

| Dark | Light |
|---|---|
| [![Controls over Home, dark](controls-dark-en.png)](controls-dark-en.png) | [![Controls over Home, light](controls-light-en.png)](controls-light-en.png) |

### Apps

| Dark | Light |
|---|---|
| [![Apps, dark](apps-dark-en.png)](apps-dark-en.png) | [![Apps, light](apps-light-en.png)](apps-light-en.png) |

### Full-width Chat and Settings

| Screen | Dark | Light |
|---|---|---|
| Chat | [Dark](chat-dark-en.png) | [Light](chat-light-en.png) |
| Settings | [Dark](settings-dark-en.png) | [Light](settings-light-en.png) |

### Controls over Chat

| Dark | Light |
|---|---|
| [![Controls over Chat, dark](chat-controls-dark-en.png)](chat-controls-dark-en.png) | [![Controls over Chat, light](chat-controls-light-en.png)](chat-controls-light-en.png) |

### Muted output

| Dark | Light |
|---|---|
| [![Muted output, dark](muted-dark-en.png)](muted-dark-en.png) | [![Muted output, light](muted-light-en.png)](muted-light-en.png) |

### Wi-Fi disconnected

| Dark | Light |
|---|---|
| [![Wi-Fi disconnected, dark](offline-dark-en.png)](offline-dark-en.png) | [![Wi-Fi disconnected, light](offline-light-en.png)](offline-light-en.png) |

### Vietnamese conversation with English controls

| Dark | Light |
|---|---|
| [![Vietnamese conversation with English controls, dark](vietnamese-content-dark-en.png)](vietnamese-content-dark-en.png) | [![Vietnamese conversation with English controls, light](vietnamese-content-light-en.png)](vietnamese-content-light-en.png) |

### Six-week calendar

| Dark | Light |
|---|---|
| [![Six-week calendar, dark](six-weeks-dark-en.png)](six-weeks-dark-en.png) | [![Six-week calendar, light](six-weeks-light-en.png)](six-weeks-light-en.png) |

### Paging study · Eight of nine local shortcuts

| Dark | Light |
|---|---|
| [![Paging study · Eight of nine local shortcuts, dark](nine-apps-dark-en.png)](nine-apps-dark-en.png) | [![Paging study · Eight of nine local shortcuts, light](nine-apps-light-en.png)](nine-apps-light-en.png) |

### Clock · Vietnamese design copy

| Dark | Light |
|---|---|
| [![Clock · Vietnamese design copy, dark](home-dark-vi.png)](home-dark-vi.png) | [![Clock · Vietnamese design copy, light](home-light-vi.png)](home-light-vi.png) |

### Calendar · Vietnamese design copy

| Dark | Light |
|---|---|
| [![Calendar · Vietnamese design copy, dark](calendar-dark-vi.png)](calendar-dark-vi.png) | [![Calendar · Vietnamese design copy, light](calendar-light-vi.png)](calendar-light-vi.png) |

## Reproduce

Run `node tools/patterns/assistant-nav.test.mjs --capture` after installing the repository dependencies. Capture requires Chrome and the Inter and Material Symbols Rounded web fonts. The same check runs without rewriting images in `npm run verify`. Hardware, firmware and live data remain outside this review.
