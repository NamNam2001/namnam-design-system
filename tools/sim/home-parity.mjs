import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';

const scenes = ['home', 'home-loading', 'home-empty', 'home-error', 'home-offline', 'home-warning', 'home-pending', 'home-vi'];
const normalize = (s) => s.replaceAll(' · ', ' | ').replaceAll('\u2026', '...').replace(/\s+/g, ' ').trim();

async function drive(page, scene) {
  const sim = page.locator('#sim');
  if (['home-loading', 'home-empty', 'home-error'].includes(scene)) {
    const label = { 'home-loading': 'Loading', 'home-empty': 'Empty', 'home-error': 'Error' }[scene];
    await sim.getByRole('radiogroup', { name: 'home' }).getByRole('radio', { name: label }).click();
  } else if (scene === 'home-offline' || scene === 'home-vi') {
    // The specimen controls are English in both locales.
    await sim.getByRole('button', { name: 'Link down', exact: true }).click();
    await sim.getByRole('button', { name: '+30 s', exact: true }).click();
  } else if (scene === 'home-warning') {
    await sim.getByRole('button', { name: 'Raise humidity', exact: true }).click();
  } else if (scene === 'home-pending') {
    // Drive the real Area toggle and return to Home within the same event loop turn.
    const pending = await page.evaluate(() => {
      const card = [...document.querySelectorAll('#frame [data-view=home] .nn-device-card')]
        .find((node) => node.querySelector('.nn-device-card__title').textContent === 'Warehouse');
      card.click();
      const fan = document.querySelector('#frame [data-view=area] .nn-device-card [role=switch]');
      fan.click();
      const busy = fan.closest('.nn-device-card').getAttribute('aria-busy') === 'true';
      document.querySelector('#frame .nn-nav-rail__item[data-id=home]').click();
      return busy;
    });
    if (!pending) throw new Error('the web fixture did not enter pending before returning to Home');
  }
}

function measure() {
  const frame = document.querySelector('#frame');
  const origin = frame.getBoundingClientRect();
  const q = (selector, root = frame) => root.querySelector(selector);
  const text = (selector, root) => q(selector, root)?.textContent ?? '';
  const rect = (el) => {
    if (!el) return null;
    const bounds = el.getBoundingClientRect();
    return [bounds.x - origin.x, bounds.y - origin.y, bounds.width, bounds.height];
  };
  const cards = [...frame.querySelectorAll('[data-view=home] .nn-device-card')].map((el) => {
    const style = getComputedStyle(el);
    const val = q('.nn-device-card__value', el);
    const unit = q('.nn-device-card__unit', el);
    // The value node includes its unit. Remove only that element, preserving the actual reading text.
    const reading = [...val.childNodes].filter((child) => child !== unit).map((child) => child.textContent).join('');
    const [x, y, w] = rect(el);
    const status = q('.nn-device-card__status', el);
    return {
      rect: rect(el), title: text('.nn-device-card__title', el), reading, unit: unit?.textContent ?? '',
      status: el.dataset.status, words: text('.nn-device-card__status', el),
      statusHeight: status.getBoundingClientRect().height, statusLine: parseFloat(getComputedStyle(status).lineHeight),
      interactive: !!q('.nn-device-card__chevron', el) && !q('[role=switch]', el),
      pending: el.getAttribute('aria-busy') === 'true',
      radius: parseFloat(style.borderTopLeftRadius), border: parseFloat(style.borderTopWidth),
      sample: [Math.floor(x + w / 2), Math.ceil(y + parseFloat(style.borderTopWidth))],
    };
  });
  return {
    width: origin.width, height: origin.height,
    bar: rect(q('.nn-status-bar')), rail: rect(q('.nn-nav-rail')), banner: rect(q('#banner-slot .nn-banner')),
    bannerText: text('#banner-slot .nn-banner__title'), message: rect(q('[data-view=home] .nn-empty-state')),
    title: text('[data-view=home] .nn-empty-state__title'), body: text('[data-view=home] .nn-empty-state__body'),
    retry: rect(q('[data-view=home] .nn-empty-state__action button')), clock: text('.nn-status-bar__time'),
    cards, placeholders: [...frame.querySelectorAll('[data-view=home] .loading-card')].map(rect),
  };
}

export async function compareHome(browser, runs, root, differences, decodePng) {
  const context = await browser.newContext({ viewport: { width: 1450, height: 1024 }, timezoneId: 'UTC' });
  try {
    const page = await context.newPage();
    await page.addInitScript(() => sessionStorage.removeItem('ds.panel'));
    let count = 0;
    for (const { dir, platform } of runs) {
      for (const theme of ['dark', 'light']) {
        for (const scene of scenes) {
          const id = `[${platform} ${theme}] ${scene}`;
          const path = join(dir, `${scene}-${theme}.json`);
          if (!existsSync(path)) { differences.push(`${id}: missing simulator measurements`); continue; }
          const c = JSON.parse(readFileSync(path, 'utf8'));
          const url = pathToFileURL(join(root, 'design', 'screens', 'panel.html'));
          url.search = new URLSearchParams({ platform, theme, locale: scene === 'home-vi' ? 'vi' : 'en' });
          await page.goto(url.href, { waitUntil: 'load', timeout: 180000 });
          // The outer frame is browser specimen chrome. Compare the content at native size.
          await page.addStyleTag({ content: '#frame{border:none;border-radius:0}.app__content{scrollbar-width:none}#frame *{animation:none!important;transition:none!important}' });
          await drive(page, scene);
          const web = await page.evaluate(measure);
          const pixel = decodePng(await page.locator('#frame').screenshot({ animations: 'disabled' }));
          count++;

          const fail = (part, a, b) => differences.push(`${id} ${part}: LVGL ${JSON.stringify(a)}, web ${JSON.stringify(b)}`);
          const equivalent = (a, b) => {
            if (typeof a !== 'string') return a === b;
            const expected = normalize(a), actual = normalize(b);
            return expected === actual || (expected.endsWith('...') && actual.startsWith(expected.slice(0, -3)));
          };
          const equal = (part, a, b) => { if (!equivalent(a, b)) fail(part, a, b); };
          const geometry = (part, a, b, tolerance = 1) => {
            if (a === null || b === null) { equal(part, a, b); return; }
            if (a.some((n, i) => Math.abs(n - b[i]) > tolerance)) fail(part, a, b);
          };
          equal('width', c.width, web.width);
          equal('height', c.height, web.height);
          for (const key of ['bar', 'rail', 'banner', 'message']) geometry(key, c[key], web[key]);
          for (const key of ['bannerText', 'title', 'body']) equal(key, c[key], web[key]);
          equal('clock', scene === 'home-vi' ? c.clock.slice(0, 5) : c.clock,
            scene === 'home-vi' ? web.clock.slice(0, 5) : web.clock);
          // Retry's width follows the web/LVGL font metrics. Compare its center, top and touch target height.
          const action = (r) => r && [r[0] + r[2] / 2, r[1], r[3]];
          geometry('Retry action', action(c.retry), action(web.retry));

          equal('loading card count', c.placeholders.length, web.placeholders.length);
          c.placeholders.forEach((r, i) => { if (web.placeholders[i]) geometry(`loading card ${i + 1}`, r, web.placeholders[i]); });
          equal('area count', c.cards.length, web.cards.length);
          // The placeholder fonts may wrap the same status differently. Subtract only whole
          // status lines, then compare the base card geometry and the spacing between rows.
          function baseRows(cards, line) {
            const rects = [];
            let previousLines = 0;
            for (let i = 0; i < cards.length; i += 3) {
              const row = cards.slice(i, i + 3);
              const extra = Math.max(...row.map(card => card.statusHeight - line));
              if (row.some(card => card.statusHeight < line || card.statusHeight % line !== 0)) {
                fail(`row ${i / 3 + 1} status line boxes`, row.map(card => card.statusHeight), `multiples of ${line}`);
              }
              row.forEach(({ rect: [x, y, w, h] }) => rects.push([x, y - previousLines, w, h - extra]));
              previousLines += extra;
            }
            return rects;
          }
          const line = web.cards[0]?.statusLine;
          const nativeRects = baseRows(c.cards, line);
          const webRects = baseRows(web.cards, line);
          c.cards.forEach((card, i) => {
            const got = web.cards[i];
            if (!got) return;
            const name = `area ${i + 1}`;
            geometry(`${name} bounds`, nativeRects[i], webRects[i]);
            for (const key of ['title', 'reading', 'unit', 'status', 'words', 'interactive', 'pending', 'radius', 'border'])
              equal(`${name} ${key}`, card[key], got[key]);
            const [x, y] = got.sample;
            if (card.surface !== undefined && y < c.height) {
              const [r, g, b] = pixel(x, y);
              const codes = [card.surface >> 11, (card.surface >> 5) & 63, card.surface & 31];
              const browserCodes = [r >> 3, g >> 2, b >> 3];
              if (codes.some((channel, index) => Math.abs(channel - browserCodes[index]) > 1))
                fail(`${name} RGB565 surface`, codes, browserCodes);
            }
          });
        }
      }
    }
    return count;
  } finally {
    await context.close();
  }
}
