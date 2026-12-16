import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';

// Compare the native frame with the actual web composition. Text widths are font-dependent.
// QR symbols are binary. Check every cell, including the four-module quiet zone.
export async function compareChatbot(browser, root, differences, decodePng) {
  const cases = { 'home-clock': 'Home', chat: 'Speaking', 'chatbot-settings': 'Settings', 'wifi-setup': 'QR' };
  const page = await browser.newPage({ viewport: { width: 1400, height: 950 } });
  let count = 0;
  for (const theme of ['dark', 'light'])
    for (const locale of ['en', 'vi']) {
      const url = pathToFileURL(join(root, 'design/screens/chatbot.html'));
      url.search = new URLSearchParams({ theme, locale, platform: 'embedded-4in3' });
      await page.goto(url.href, { timeout: 180000 });
      await page.evaluate(() => document.fonts.ready);
      for (const [name, scene] of Object.entries(cases)) {
        const id = name + '-' + locale + '-' + theme;
        const pixel = decodePng(readFileSync(join(root, 'ui-embedded/sim/out/4in3', id + '.png')));
        const data = await page.evaluate(async (scene) => {
          chatDemo.scene(scene);
          await document.fonts.ready;
          await new Promise((done) => requestAnimationFrame(() => requestAnimationFrame(done)));
          const root = document.querySelector('#panel'),
            frame = root.getBoundingClientRect();
          function bounds(selector) {
            const b = root.querySelector(selector).getBoundingClientRect();
            return {
              x: Math.round(b.left - frame.left),
              y: Math.round(b.top - frame.top),
              w: Math.round(b.width),
              h: Math.round(b.height),
            };
          }
          const main = bounds('.bot-page');
          const points = [
            [main.x - 1, main.y + 1],
            [main.x, main.y + 1],
            [main.x - 2, main.y + 1],
            [main.x + 2, main.y - 1],
          ];
          for (const item of root.querySelectorAll('.nn-nav-rail__indicator')) {
            const b = item.getBoundingClientRect();
            points.push([
              Math.round(b.left - frame.left + b.width / 5),
              Math.round(b.top - frame.top + b.height / 2),
            ]);
          }
          const qr = scene === 'QR' ? NN.qrEncode(chatDemo.state.setup.data) : null;
          if (scene === 'Speaking') {
            const b = bounds('.nn-bubble');
            points.push([b.x + 3, b.y + Math.floor(b.h / 2)]);
          }
          if (scene === 'Settings') {
            const b = bounds('.nn-list-item');
            points.push([(b.x + b.w / 2) | 0, b.y + 8]);
          }
          return {
            points,
            plate: qr ? bounds('.nn-qr-code__code') : null,
            modules: qr ? qr.size : 0,
          };
        }, scene);
        const web = decodePng(await page.locator('#panel').screenshot({ animations: 'disabled' }));
        const matches = (a, b) =>
          a.every((v, i) => Math.abs((v >> (i === 1 ? 2 : 3)) - (b[i] >> (i === 1 ? 2 : 3))) <= 1);
        for (const [x, y] of data.points)
          if (!matches(pixel(x, y), web(x, y)))
            differences.push(
              id + ' shell or surface at ' + x + ',' + y + ' LVGL ' + pixel(x, y) + ' web ' + web(x, y),
            );
        if (data.plate) {
          const { x, y, w, h } = data.plate,
            n = data.modules + 8;
          const step = w / n;
          if (!Number.isInteger(step) || step < 1 || w !== h)
            differences.push(id + ' QR requires square whole-pixel modules');
          let wrong = 0;
          for (let j = 0; j < n; j++)
            for (let i = 0; i < n; i++) {
              const cx = Math.floor(x + w / 2 + (i - n / 2 + 0.5) * step),
                cy = Math.floor(y + h / 2 + (j - n / 2 + 0.5) * step);
              const quiet = i < 4 || j < 4 || i >= n - 4 || j >= n - 4;
              if (!matches(pixel(cx, cy), web(cx, cy)) || (quiet && pixel(cx, cy)[0] < 240)) wrong++;
            }
          if (wrong) differences.push(id + ' QR: ' + wrong + ' mismatched module centers');
        }
        count++;
      }
    }
  await page.close();
  return count;
}
