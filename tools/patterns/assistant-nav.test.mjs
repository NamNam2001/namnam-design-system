// Gate 1 review. Run with --capture to refresh the native-size design snapshots.
import { chromium } from 'playwright-core';
import { mkdirSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import assert from 'node:assert/strict';

const url = new URL('../../design/screens/assistant-nav.html', import.meta.url);
const out = new URL('review/t16/', url);
const capture = process.argv.includes('--capture');
if (capture) mkdirSync(out, { recursive: true });
const browser = await chromium.launch({ channel: process.env.NN_BROWSER_CHANNEL || 'chrome' });
const errors = [];
const shots = ['Home', 'Calendar', 'Controls', 'Apps', 'Chat controls', 'Muted', 'Offline', 'Vietnamese content',
  'Six weeks', 'Nine apps', 'Chat', 'Settings'];
async function review(locale) {
  const page = await browser.newPage({ viewport: { width: 1400, height: 1000 }, hasTouch: true });
  page.setDefaultTimeout(5000);
  page.on('pageerror', e => errors.push(e.message));
  page.on('console', msg => { if (msg.type() === 'error') errors.push(msg.text()); });
  await page.goto(url.href + '?locale=' + locale + '&platform=embedded-4in3&theme=dark', { timeout: 180000 });
  const panel = page.locator('#panel');
  const scene = name => page.locator('#scenes').getByRole('button', { name, exact: true }).click();
  const cases = await page.locator('#scenes').getByRole('button').allTextContents();
  for (const theme of ['dark', 'light']) {
    await page.getByRole('radio', { name: new RegExp(theme, 'i') }).click();
    for (const name of cases) {
      await scene(name);
      const failures = await panel.evaluate(async root => {
        await document.fonts.ready;
        const issues = DS.audit();
        const frame = root.getBoundingClientRect();
        if (frame.width !== 800 || frame.height !== 480) issues.push('frame');
        for (const el of root.querySelectorAll('*')) {
          const r = el.getBoundingClientRect();
          if (!r.width || !r.height || el.closest('[hidden]')) continue;
          if (el.matches('button,[role=slider]') && (r.height < 63.5 || r.width < 63.5))
            issues.push('small target ' + el.textContent);
          if (el.closest('.bot-scroll')) continue;
          if (r.top < frame.top - 0.5 || r.bottom > frame.bottom + 0.5 ||
            r.left < frame.left - 0.5 || r.right > frame.right + 0.5)
            issues.push(el.className + ' exceeds frame');
          if (el.clientWidth && el.scrollWidth > el.clientWidth + 1 &&
              !el.matches('.nn-list-item__subtitle, .nn-slider__thumb'))
            issues.push(el.className + ' overflow ' + (el.scrollWidth - el.clientWidth));
        }
        return issues;
      });
      if (failures.length) errors.push([name, locale, theme, failures]);
      if (name === 'Calendar')
        assert.equal(await panel.locator('.nn-desk__bar > .bot-title').textContent(),
          locale === 'vi' ? 'Tháng 12 / 2026' : 'December 2026');
      if (capture && (locale === 'en' ? shots.includes(name) : ['Home', 'Calendar'].includes(name))) {
        assert(await page.evaluate(() => ['Inter', 'Material Symbols Rounded'].every(family =>
          [...document.fonts].some(font => font.family === family && font.status === 'loaded'))));
        const file = name.toLowerCase().replaceAll(' ', '-') + '-' + theme + '-' + locale + '.png';
        await panel.screenshot({ path: fileURLToPath(new URL(file, out)), animations: 'disabled' });
      }
    }
  }
  console.log(locale, cases.length * 2, 'states');
  if (locale === 'en') await interactions(page, panel, scene);
  await page.close();
}

async function interactions(page, panel, scene) {
  const button = name => panel.getByRole('button', { name, exact: true });
  const report = name => page.locator('#events').getByRole('button', { name, exact: true }).click();
  const controls = panel.getByRole('dialog');
  const table = panel.getByRole('table');
  const apps = panel.locator('#launcher');
  const volume = panel.getByRole('slider', { name: 'Volume' });
  const mute = panel.getByRole('switch');
  const touch = await page.context().newCDPSession(page);
  const swipe = async (x, y, dx, dy) => {
    const rect = await panel.boundingBox();
    const point = i => ({ x: rect.x + x + dx * i, y: rect.y + y + dy * i });
    await touch.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [point(0)] });
    await touch.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [point(1)] });
    await touch.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
  };
  const pull = () => swipe(400, 8, 0, 120);
  const back = () => page.keyboard.press('Escape');
  await scene('Home');
  await swipe(400, 8, 0, 45);
  assert(!await controls.count());
  await swipe(400, 8, 90, 100);
  assert(!await controls.count());
  await swipe(620, 200, -160, 0);
  assert.equal(await table.getAttribute('aria-label'), 'December 2026');
  assert.equal(await table.getByRole('cell').count(), 35);
  assert.equal(await table.locator('[aria-current=date]').textContent(), '3022');
  assert.equal(await table.locator('[data-first]').textContent(), '1/11');
  await swipe(500, 200, -140, 0);
  assert.equal(await table.getAttribute('aria-label'), 'January 2027');
  assert(await button('Next month').isDisabled());
  await swipe(400, 475, 0, -120);
  assert(await apps.isVisible());
  await pull();
  assert(await controls.isVisible());
  await back();
  assert(await apps.isVisible());
  await swipe(400, 100, 0, 100);
  assert.equal(await table.getAttribute('aria-label'), 'January 2027');
  await button('Today').click();
  await button('Previous month').click();
  assert.equal(await table.getByRole('cell').count(), 42);
  await swipe(280, 435, 200, 0);
  assert(!await table.count());
  await button('Apps').click();
  await button('Calendar').click();
  assert(await table.isVisible());
  await scene('Nine apps');
  assert.equal(await apps.locator('.nn-desk__grid button').count(), 8);
  await swipe(600, 240, -160, 0);
  assert.equal(await apps.locator('.nn-desk__grid button').count(), 1);
  await button('Back').click();

  await scene('Apps');
  await button('Chat').click();
  assert(await panel.getByRole('log').isVisible());
  await button('Apps').click();
  await button('Back').click();
  assert(await panel.getByRole('log').isVisible());
  await button('Settings').click();
  await swipe(400, 475, 0, -120);
  assert(await apps.isVisible());
  await button('Calendar').click();
  assert(await table.isVisible());
  await scene('Chat');
  const log = panel.getByRole('log');
  await log.evaluate(el => { el.scrollTop = 35; });
  await pull();
  assert(await controls.isVisible());
  await mute.click();
  assert.equal(await mute.getAttribute('aria-busy'), 'true');
  await report('Accept');
  assert.equal(await mute.getAttribute('aria-checked'), 'true');
  await swipe(405, 300, 0, -105);
  assert.equal(await log.evaluate(el => el.scrollTop), 35);
  await pull();
  await volume.press('End');
  assert.equal(await volume.getAttribute('aria-valuenow'), '100');
  await report('Expire');
  assert.equal(await volume.getAttribute('aria-valuenow'), '45');
  assert(await controls.getByText('Could not save. Try again.').isVisible());
  await swipe(100, 160, 200, -100);
  assert(await controls.isVisible());
  await report('Refuse');
  assert.equal(await volume.getAttribute('aria-valuenow'), '45');
  await panel.tap({ position: { x: 400, y: 430 } });
  await controls.waitFor({ state: 'hidden' });
  await scene('Apps');
  await button('Settings').click();
  await pull();
  await volume.press('End');
  await back();
  await report('Accept');
  assert.equal(await volume.getAttribute('aria-valuenow'), '100');
  await scene('Chat');
  await report('Wake / PLAY');
  await pull();
  await controls.getByRole('button', { name: /Wi-Fi/ }).click();
  await panel.getByRole('alertdialog').getByRole('button', { name: 'Cancel' }).click();
  await panel.getByRole('alertdialog').waitFor({ state: 'hidden' });
  assert(await button('Interrupt').isEnabled());
  await scene('Upgrade');
  assert(await controls.getByRole('button', { name: /Wi-Fi/ }).isDisabled());
  await scene('Controls');
  await controls.getByRole('button', { name: /Wi-Fi/ }).click();
  await panel.getByRole('alertdialog').getByRole('button', { name: 'Cancel' }).click();
  await panel.getByRole('alertdialog').waitFor({ state: 'hidden' });
  await scene('Apps');
  await button('Wi-Fi').click();
  await panel.getByRole('alertdialog').getByRole('button', { name: 'Set up Wi-Fi' }).click();
  await panel.getByRole('progressbar').waitFor();
  await report('Scan results');
  await swipe(410, 190, 0, 100);
  assert(!await controls.count());
  await pull();
  assert(await controls.isVisible());
  await controls.getByRole('button', { name: /Wi-Fi/ }).click();
  assert(!await controls.count());
  await panel.getByRole('button', { name: /Studio/ }).click();
  await pull();
  assert(!await controls.count());
  assert(await panel.locator('input').isVisible());
  console.log('ok   assistant navigation, touch, preference outcomes and T5d entry');
}

try {
  await Promise.all(['en', 'vi'].map(review));
  assert.deepEqual(errors, []);
} finally {
  await browser.close();
}
