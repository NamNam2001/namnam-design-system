import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';

// LVGL exposes the matrix as one object. Measure individual keys in the RGB565
// render, crossing clear of the rounded corners and glyphs.
function checkKeys(pixel, id, sizes, rows, differences) {
  const { w, h, pad, gap, height, min, radius } = sizes;
  const bg = pixel(0, h - 1);
  const isKey = (x, y) => pixel(x, y).some((v, i) => v !== bg[i]);
  for (let row = 0; row < rows.length; row++) {
    const top = h - pad - (rows.length - row) * (height + gap) + gap;
    let count = 0;
    for (let x = 0; x < w; x++) {
      if (!isKey(x, top + radius)) continue;
      const start = x;
      while (x < w && isKey(x, top + radius)) x++;
      let bottom = top;
      while (bottom < h && isKey(start + radius, bottom)) bottom++;
      if (x - start < min || bottom - top < min)
        differences.push(id + ' undersized key at ' + start + ',' + top);
      count++;
    }
    if (count !== rows[row]) differences.push(id + ' row ' + row + ' has ' + count + ' keys');
  }
}

// Compare the native frame with the actual web composition. Text widths are font-dependent.
export async function compareChatbot(browser, root, differences, decodePng) {
  const cases = {
    'home-clock': 'Home', chat: 'Speaking', 'chatbot-settings': 'Settings',
    'wifi-setup': 'Networks', 'wifi-joining': 'Joining', 'wifi-saving': 'Saving network',
    'wifi-password-error': 'Password', 'wifi-timeout': 'Timeout', 'wifi-success': 'Success',
  };
  const page = await browser.newPage({ viewport: { width: 1400, height: 950 } });
  let count = 0;
  for (const theme of ['dark', 'light'])
    for (const locale of ['en', 'vi']) {
      const url = pathToFileURL(join(root, 'design/screens/chatbot.html'));
      url.search = new URLSearchParams({ theme, locale, platform: 'embedded-4in3' });
      await page.goto(url.href, { timeout: 180000 });
      await page.evaluate(() => document.fonts.ready);
      const sizes = await page.evaluate(() => {
        const panel = document.querySelector('#panel');
        const token = (name) => parseFloat(getComputedStyle(panel).getPropertyValue('--nn-' + name));
        return {
          w: panel.offsetWidth, h: panel.offsetHeight, pad: token('space-md'), gap: token('keyboard-gap'),
          height: token('keyboard-key-height'), min: token('hit-area-min'), radius: token('keyboard-key-radius'),
        };
      });
      for (const mode of ['password', 'uppercase', 'numbers', 'symbols']) {
        const id = 'wifi-' + mode + '-' + locale + '-' + theme;
        const pixel = decodePng(readFileSync(join(root, 'ui-embedded/sim/out/4in3', id + '.png')));
        const letters = mode === 'password' || mode === 'uppercase';
        checkKeys(pixel, id, sizes, letters ? [10, 9, 9, 8] : [10, 10, 10, 8], differences);
        count++;
      }
      for (const [name, scene] of Object.entries(cases)) {
        const id = name + '-' + locale + '-' + theme;
        const pixel = decodePng(readFileSync(join(root, 'ui-embedded/sim/out/4in3', id + '.png')));
        const data = await page.evaluate(async (scene) => {
          // The T3 demo has no native scan event. Compose the list with the same web widgets.
          chatDemo.scene(scene === 'Networks' ? 'Timeout' : scene);
          if (scene === 'Networks') {
            const page = document.querySelector('#panel .bot-page');
            page.className = 'bot-page';
            page.style.paddingBlock = 'var(--nn-space-xs)';
            const refresh = NN.button({ size: 'sm', variant: 'secondary', label: 'Refresh', icon: 'refresh' });
            const items = ['Studio', 'Guest', 'Nube Lab', 'Long-network-name-on-floor-00001'].map(
              (title, i) => NN.listItem({ title, trailing: i === 1 ? 'Open' : 'Secured', interactive: true }),
            );
            page.replaceChildren(
              DS.el('div', { class: 'bot-row bot-between' }, DS.el('div', { text: 'Wi-Fi' }), refresh),
              DS.el('div', { class: 'bot-scroll' }, NN.list({ items })),
              DS.el('div', { class: 'bot-row' }, NN.button({ size: 'sm', label: 'Cancel', variant: 'ghost' })),
            );
          }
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
          if (scene === 'Speaking') {
            const b = bounds('.nn-bubble');
            points.push([b.x + 3, b.y + Math.floor(b.h / 2)]);
          }
          if (scene === 'Settings' || scene === 'Networks') {
            const b = bounds('.nn-list-item');
            for (let i = 0; i < (scene === 'Networks' ? 3 : 1); i++) {
              points.push([(b.x + b.w / 2) | 0, b.y + i * b.h + 8]);
              if (scene === 'Networks') points.push([b.x - 2, b.y + i * b.h + 8]);
            }
          }
          return { points };
        }, scene);
        const web = decodePng(await page.locator('#panel').screenshot({ animations: 'disabled' }));
        const matches = (a, b) =>
          a.every((v, i) => Math.abs((v >> (i === 1 ? 2 : 3)) - (b[i] >> (i === 1 ? 2 : 3))) <= 1);
        for (const [x, y] of data.points)
          if (!matches(pixel(x, y), web(x, y)))
            differences.push(
              id + ' shell or surface at ' + x + ',' + y + ' LVGL ' + pixel(x, y) + ' web ' + web(x, y),
            );
        count++;
      }
    }
  await page.close();
  return count;
}
