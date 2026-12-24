// The Game tile and the game screen in the assistant. Run with --capture for the review pictures.
import assert from 'node:assert/strict';
import { fileURLToPath } from 'node:url';
import { mkdir } from 'node:fs/promises';
import { chromium } from 'playwright-core';

const url = new URL('../../design/screens/assistant-nav.html', import.meta.url);
const out = new URL('../../ui-embedded/sim/out/f23d-web/', import.meta.url);
const capture = process.argv.includes('--capture');
if (capture) await mkdir(out, { recursive: true });
const browser = await chromium.launch({ channel: process.env.NN_BROWSER_CHANNEL || 'chrome' });
const errors = [];
/* The draw areas of ui-embedded/app/nn_game_pad.c on the 4.3-inch panel. */
const AREAS = { up: [76, 138, 68, 68], down: [76, 274, 68, 68], left: [8, 206, 68, 68], right: [144, 206, 68, 68],
  fire: [622, 172, 136, 136], 'soft-left': [54, 424, 112, 48], 'soft-right': [634, 424, 112, 48], exit: [610, 8, 160, 48] };
try {
  for (const [locale, theme] of [['en', 'dark'], ['vi', 'light']]) {
    const page = await browser.newPage({ viewport: { width: 1400, height: 1000 } });
    page.setDefaultTimeout(5000);
    page.on('pageerror', (e) => errors.push(e.message));
    await page.clock.install();
    await page.goto(`${url.href}?locale=${locale}&platform=embedded-4in3&theme=${theme}&scene=Apps`, { timeout: 180000 });
    const panel = page.locator('#panel'), game = page.locator('#game'), toast = panel.locator('.nn-toast');
    const text = await page.evaluate(() => Object.fromEntries(['game', 'gameOpening', 'gameExit', 'gameHold', 'gameMemory',
      'gameBusy', 'gameFile', 'gameStopped'].map((key) => [key, NN.t('desk.' + key)])));
    const tile = panel.getByRole('button', { name: text.game, exact: true });
    const event = (name) => page.locator('#events').getByRole('button', { name, exact: true }).evaluate((el) => el.click());
    const pressed = () => game.locator('[data-pressed]').evaluateAll((all) => all.map((el) => el.dataset.key).sort());
    const box = await panel.boundingBox();
    const move = (x, y) => page.mouse.move(box.x + x, box.y + y);
    const shot = async (name) => {
      if (capture) await panel.screenshot({ path: fileURLToPath(new URL(`${name}-${theme}-${locale}.png`, out)), animations: 'disabled' });
    };

    assert.equal(await tile.count(), 0);
    await event('Game available');
    for (const [reason, key] of [['memory', 'gameMemory'], ['busy', 'gameBusy'], ['file', 'gameFile'], ['stopped', 'gameStopped']]) {
      await event('Game refuses: ' + reason);
      await tile.click();
      await toast.getByText(text[key], { exact: true }).waitFor();
      assert(!await game.isVisible() && await tile.isVisible());
    }
    await event('Game opens again');
    await tile.click();
    assert(await game.getByText(text.gameOpening).isVisible());
    assert.equal(await panel.locator('dialog[open]').count(), 0);
    for (const [key, area] of Object.entries(AREAS)) {
      const at = await game.locator(`[data-key=${key}]`).boundingBox();
      assert.deepEqual([at.x - box.x, at.y - box.y, at.width, at.height].map(Math.round), area, key);
    }
    await page.evaluate(() => document.fonts.ready);
    for (const key of await game.locator('.nn-game__key').all()) // An icon without its font is a long word.
      assert(await key.evaluate((el) => el.firstChild.getBoundingClientRect().width <= el.clientWidth));
    await shot('idle');

    // One finger slides over the pad. The corners press two keys, the middle none.
    await move(110, 60);
    await page.mouse.down();
    assert.deepEqual(await pressed(), ['up']);
    await move(190, 150);
    assert.deepEqual(await pressed(), ['right', 'up']);
    await shot('diagonal');
    await move(190, 240);
    assert.deepEqual(await pressed(), ['right']);
    await move(110, 240);
    assert.deepEqual(await pressed(), []);
    await move(20, 330);
    assert.deepEqual(await pressed(), ['down', 'left']);
    await page.mouse.up();
    assert.deepEqual(await pressed(), []);
    // A second finger on OK does not end the first.
    await game.evaluate((el, [left, right]) => {
      const box = el.getBoundingClientRect();
      for (const [pointerId, [x, y]] of [[11, left], [12, right]])
        el.dispatchEvent(new PointerEvent('pointerdown', { pointerId, clientX: box.left + x, clientY: box.top + y }));
    }, [[20, 240], [690, 240]]);
    assert.deepEqual(await pressed(), ['fire', 'left']);
    await game.evaluate((el) => { for (const pointerId of [11, 12]) el.dispatchEvent(new PointerEvent('pointerup', { pointerId })); });

    // A tap on EXIT only tells how to leave. Escape and gestures do nothing. Holding leaves to Home.
    await move(690, 30);
    await page.mouse.down();
    await page.clock.runFor(300);
    await page.mouse.up();
    assert(await game.getByText(text.gameHold, { exact: true }).isVisible());
    await shot('hold');
    await page.clock.runFor(1100);
    assert(await game.getByText(text.gameExit, { exact: true }).isVisible());
    assert.deepEqual(await pressed(), []);
    await page.keyboard.press('Escape');
    assert(await game.isVisible() && !await page.locator('#controls').isVisible());
    await page.mouse.down();
    await page.clock.runFor(1100);
    await page.mouse.up();
    assert(!await game.isVisible() && !await page.locator('#launcher').isVisible());

    await page.locator('#scenes').getByRole('button', { name: 'Game', exact: true }).click();
    await tile.click();
    await event('Game stops');
    assert(!await game.isVisible());
    await toast.last().getByText(text.gameStopped, { exact: true }).waitFor();
    await page.close();
  }
  assert.deepEqual(errors, []);
  console.log('ok   Game: tile, every reason, key areas as in LVGL, two keys at once, hold to exit, in both languages and themes');
} finally {
  await browser.close();
}
