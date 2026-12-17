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
    'home-clock': 'Home', 'home-calendar': 'Calendar', launcher: 'Apps',
    'controls-home': 'Controls', 'controls-chat': 'Chat controls',
    chat: 'Speaking', 'chatbot-settings': 'Settings',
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
          if (scene === 'Chat controls') chatDemo.scene('Speaking');
          else if (['Calendar', 'Apps', 'Controls'].includes(scene)) chatDemo.scene('Home');
          else chatDemo.scene(scene);
          if (scene === 'Calendar') chatStudy.send('page', true);
          if (scene === 'Apps') chatStudy.send('apps');
          if (scene === 'Controls' || scene === 'Chat controls') chatStudy.send('controls');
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
          const points = [];
          if (scene === 'Apps') {
            for (const tile of root.querySelectorAll('.nn-desk__grid > button')) {
              const b = tile.getBoundingClientRect();
              const x = Math.round(b.left - frame.left), y = Math.round(b.top - frame.top + b.height / 2);
              points.push([x - 2, y], [x + 4, y], [x + b.width - 4, y]);
            }
          } else if (scene === 'Controls' || scene === 'Chat controls') {
            const panel = bounds('.nn-desk__panel');
            const slider = bounds('.nn-desk__range .nn-slider');
            points.push([2, 2], [panel.w - 2, panel.h - 12], [2, panel.h + 12],
              [slider.x + 2, slider.y + 2], [slider.x + slider.w - 2, slider.y + 2]);
          } else {
            const main = bounds(scene === 'Home' ? '.nn-desk__clock' :
              scene === 'Calendar' ? '.nn-desk__days' : '.bot-page');
            // The route spans both edges. Sample where the former rail and separator would be.
            for (const x of [1, main.w - 2]) points.push([x, main.y + 1], [x, main.y + (main.h >> 1)]);
            points.push([main.x + 2, main.y - 1]);
            if (root.querySelector('.nn-desk__footer')) {
              const f = bounds('.nn-desk__footer');
              points.push([2, f.y], [f.w - 2, f.y], [2, f.y + 2]);
              const apps = bounds('.nn-desk__footer .nn-button--secondary');
              points.push([apps.x + apps.w - 6, apps.y + (apps.h >> 1)]);
            }
            if (scene === 'Home' || scene === 'Calendar') {
              for (const mark of root.querySelectorAll('.nn-desk__mark')) {
                const b = mark.getBoundingClientRect();
                points.push([Math.round(b.left - frame.left + b.width / 2), Math.round(b.top - frame.top + b.height / 2)]);
              }
            }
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
