// The Caro helpers, and the screen in the assistant: two taps make one move. Run with --capture for the review pictures.
import assert from 'node:assert/strict';
import { mkdir } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { chromium } from 'playwright-core';
import '../../design/specimen/modules/caro.js';

const { SIZE, CELLS, cellAt, under, pick, clear, press, move, release, cancel, running, over } = globalThis.NNCaro;
const at = (row, column) => row * SIZE + column;

// The same cases as ui-embedded/sim/test_caro.c.
const cells = Array(CELLS).fill(null);
assert.equal(pick(cells, 0, 0), 0);
assert.equal(pick(cells, 0.99, 1), at(1, 0));
assert.equal(pick(cells, 14.99, 14.99), 224);
for (const [x, y] of [[15, 1], [1, -0.1], [NaN, 1]]) assert.equal(pick(cells, x, y), null);
cells[at(5, 5)] = 'o';
assert.equal(pick(cells, 5.9, 5.5), at(5, 6));
assert.equal(pick(cells, 5.1, 5.5), at(5, 4));
assert.equal(pick(cells, 5.5, 5.1), at(4, 5));
cells[0] = 'x';
assert.equal(pick(cells, 0.5, 0.9), at(1, 0));
assert.equal(pick(cells, 0.04, 0.5), null);
assert.equal(pick(Array(CELLS).fill('x'), 4, 4), null);

let aim = press(clear(), 7);
assert.equal(release(aim).play, false);
aim = press(release(aim).aim, 7);
assert.equal(release(aim).play, true);
assert.equal(release(release(aim).aim).play, false);
assert.equal(release(move(move(aim, 8), 7)).play, false);
aim = move(press(release(aim).aim, 9), null);
assert.equal(aim.cell, 9);
assert.equal(cancel(aim).cell, 7);
assert.equal(release(press(cancel(aim), null)).play, false);
// A touch on a piece is redirected to the free cell beside it. It may aim there, but it never plays.
const beside = pick(cells, 5.9, 5.5);
assert.equal(cellAt(5.9, 5.5), at(5, 5));
assert.equal(cellAt(15, 1), null);
let near = clear();
for (let i = 0; i < 3; i++) {
  near = release(under(press(near, beside), at(5, 5)));
  assert.equal(near.play, false);
  near = near.aim;
  assert.equal(near.cell, beside);
}
for (const stray of [at(5, 5), null]) assert.equal(release(under(under(press(near, beside), beside), stray)).play, false);
assert.equal(release(under(press(near, beside), beside)).play, true);
assert.equal(running({ phase: 'yours', cells: ['o'] }), false);
assert.equal(running({ phase: 'thinking', cells: ['x'] }), true);
assert.equal(over({ phase: 'draw' }), true);

const url = new URL('../../design/screens/assistant-nav.html', import.meta.url);
const shots = new URL('review/f23a/', url);
const capture = process.argv.includes('--capture');
if (capture) await mkdir(shots, { recursive: true });
const browser = await chromium.launch({ channel: process.env.NN_BROWSER_CHANNEL || 'chrome' });
const errors = [];

async function open(locale, theme) {
  const page = await browser.newPage({ viewport: { width: 1400, height: 1000 }, hasTouch: true });
  page.setDefaultTimeout(5000);
  page.on('pageerror', (e) => errors.push(e.message));
  page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });
  await page.goto(`${url.href}?locale=${locale}&platform=embedded-4in3&theme=${theme}&scene=Apps`, { timeout: 180000 });
  await page.evaluate(() => document.fonts.ready);
  const games = await page.evaluate(() => NN.t('desk.games'));
  await page.locator('#launcher').getByRole('button', { name: games, exact: true }).click();
  return page;
}

async function looks(locale, theme) {
  const page = await open(locale, theme);
  const panel = page.locator('#panel');
  for (const name of ['loading', 'new', 'yours', 'thinking', 'won', 'lost', 'failed']) {
    await page.evaluate((scene) => window.caroStudy.mock.scene(scene), name);
    if (name === 'yours') await page.locator('.nn-caro-board').click({ position: { x: 8.5 * 27, y: 7.5 * 27 } });
    const problems = await panel.evaluate((root) => {
      const issues = DS.audit();
      const frame = root.getBoundingClientRect();
      for (const node of root.querySelectorAll('.nn-caro *')) {
        const r = node.getBoundingClientRect();
        if (!r.width) continue;
        if (r.top < frame.top - 0.5 || r.bottom > frame.bottom + 0.5 || r.right > frame.right + 0.5) issues.push('outside: ' + node.className);
        if (node.matches('button') && (r.width < 63.5 || r.height < 63.5)) issues.push('small: ' + node.textContent);
        if (node.clientWidth && node.scrollWidth > node.clientWidth + 1) issues.push('too long: ' + node.textContent);
      }
      return issues;
    });
    if (problems.length) errors.push([locale, theme, name, problems]);
    if (capture && locale === 'vi' && !['loading', 'failed'].includes(name))
      await panel.screenshot({ path: fileURLToPath(new URL(`${name}-${theme}.png`, shots)), animations: 'disabled' });
  }
  await page.close();
}

async function play() {
  const page = await open('en', 'dark');
  const panel = page.locator('#panel');
  const button = (name) => panel.getByRole('button', { name, exact: true });
  const board = panel.getByRole('application');
  const tap = (cell) => board.click({ position: { x: (cell % SIZE + 0.5) * 27, y: (Math.floor(cell / SIZE) + 0.5) * 27 }, force: true });
  const sent = (kind) => page.evaluate((k) => window.caroStudy.mock.log.filter((i) => i.kind === k).length, kind);
  const state = () => page.evaluate(() => window.caroStudy.mock.state);
  const scene = (name) => page.evaluate((n) => window.caroStudy.mock.scene(n), name);
  const phase = (name) => page.waitForFunction((n) => window.caroStudy.mock.state.phase === n, name);

  assert.equal(await sent('opened'), 1);
  assert(await button('Play').isDisabled());
  await tap(at(7, 7));
  await tap(at(7, 8));
  assert.equal(await sent('place'), 0);
  assert(await board.getAttribute('aria-label').then((label) => label.includes('Row 8, column 9')));
  await tap(at(7, 8));
  assert.equal(await sent('place'), 1);
  assert(await panel.getByText('Machine is thinking').isVisible());
  await tap(at(3, 3)); // Ignored while the machine thinks.
  await phase('yours');
  assert.equal(await page.evaluate(() => window.caroStudy.aim), null);

  // A finger that slides only searches. The button plays.
  const box = await board.boundingBox();
  await page.mouse.move(box.x + 40, box.y + 40);
  await page.mouse.down();
  await page.mouse.move(box.x + 100, box.y + 100);
  await page.mouse.move(box.x + 40, box.y + 40);
  await page.mouse.up();
  assert.equal(await sent('place'), 1);
  await button('Play').click();
  assert.equal(await sent('place'), 2);
  await phase('yours');
  await button('Undo').click();
  assert.equal((await state()).cells.filter(Boolean).length, 2);

  // Taps on a piece never play. Undo drops the aim.
  const taken = (await state()).cells.findIndex(Boolean);
  for (let i = 0; i < 3; i++) await tap(taken);
  assert.notEqual(await page.evaluate(() => window.caroStudy.aim), null);
  assert.equal(await sent('place'), 2);
  await button('Undo').click();
  assert.equal(await page.evaluate(() => window.caroStudy.aim), null);
  await tap(at(7, 7));
  await tap(at(7, 7));
  await phase('yours');

  // An update touches only the cells that changed.
  await page.evaluate(() => {
    window.changes = 0;
    new MutationObserver((list) => { for (const m of list) window.changes += m.addedNodes.length; })
      .observe(document.querySelector('.nn-caro-board'), { childList: true });
  });
  await panel.getByRole('radio', { name: 'Hard' }).click();
  assert.equal((await state()).level, 'hard');
  assert.equal(await page.evaluate(() => window.changes), 0);

  await board.press('ArrowRight');
  await board.press('Enter');
  assert.equal(await sent('place'), 4);
  await phase('yours');

  // New game asks while a game runs, and only then.
  await button('New game').click();
  await panel.getByRole('dialog').getByRole('button', { name: 'Keep playing' }).click();
  assert.equal(await sent('new'), 0);
  await button('New game').click();
  await panel.getByRole('dialog').getByRole('button', { name: 'New game' }).click();
  await page.waitForFunction(() => !window.caroStudy.mock.state.cells.some(Boolean));
  assert.equal(await sent('new'), 1);
  await scene('yours');
  await button('New game').click();
  await scene('won'); // The question goes away with the game that it is about.
  await panel.getByRole('dialog').waitFor({ state: 'detached' });
  assert.equal(await sent('new'), 1);
  assert(await panel.getByText('You won', { exact: true }).isVisible());
  assert.equal(await panel.locator('[data-mark=win]').count(), 5);
  await button('New game').click();
  assert.equal(await sent('new'), 2);

  // The quick controls open over the game and give it back.
  await panel.locator('.nn-caro .nn-status-bar__item').last().click();
  assert(await panel.locator('#controls').isVisible());
  await page.keyboard.press('Escape');
  await panel.locator('#controls').waitFor({ state: 'hidden' });
  assert(await board.isVisible());
  await tap(at(1, 1));
  assert.equal(await page.evaluate(() => window.caroStudy.aim), at(1, 1));
  await page.keyboard.press('Escape');
  assert(await panel.locator('#launcher').isVisible());
  assert.equal(await sent('closed'), 1);
  await button('Games').click();
  await page.locator('#events').getByRole('button', { name: 'Wake / PLAY' }).click();
  assert(await panel.locator('#caro').isHidden());
  assert(await panel.getByRole('button', { name: 'Interrupt' }).isEnabled());
  assert.equal(await sent('closed'), 2);
  await page.close();
}

try {
  for (const locale of ['en', 'vi']) for (const theme of ['dark', 'light']) await looks(locale, theme);
  await play();
  assert.deepEqual(errors, []);
  console.log('ok   Caro: aim rules, seven states in EN/VI and both themes, two taps for a move, dialog, controls and conversation');
} finally {
  await browser.close();
}
