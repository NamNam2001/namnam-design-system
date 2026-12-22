import assert from 'node:assert/strict';
import { mkdir, readFile } from 'node:fs/promises';
import { runInNewContext } from 'node:vm';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { chromium } from 'playwright-core';
import '../../design/specimen/modules/player.js';
import '../../design/contracts/media-mock.js';

const { init, reduce, view } = globalThis.NNPlayer;
const generated = { window: {} };
runInNewContext(await readFile(new URL('../../build/web/tokens.js', import.meta.url), 'utf8'), generated);
const tokens = generated.window.DS_TOKENS.combos['dark/embedded-4in3'];
const ms = (key) => parseInt(tokens['motion.duration.' + key].css, 10);
const times = { controls: ms('video-controls'), spinner: ms('video-spinner'),
  zoom: ms('zoom'), fade: ms('exit'), label: ms('video-label') };
const playerView = () => view(player, now, times);
let player = init();
let now = 0;
const send = (type, data = {}) => {
  const result = reduce(player, { type, ...data }, now, times);
  player = result.state;
  return result.intent;
};
const report = (state, patch = {}) => send('report', {
  report: { ...player.report, state, duration_ms: 213000, buffering: state === 'buffering', ...patch },
});
const source_rect = { x: 20, y: 100, width: 240, height: 135 };

assert.equal(send('close'), null);
assert.deepEqual(send('open', { kind: 'yt', id: 'coffeeVN001', source_rect }),
  { type: 'MEDIA_OPEN', kind: 'yt', id: 'coffeeVN001', source_rect });
assert.equal(send('open', { kind: 'tv', id: 'vtv1', source_rect }), null);
assert.equal(send('pause'), null);
assert.equal(send('seek', { position_ms: 100 }), null);
now = times.spinner - 1;
assert.equal(playerView().spinner, false);
now++;
assert.equal(playerView().spinner, true);
report('playing', { id: 'walkHanoi01' });
assert.equal(player.report.state, 'opening');
report('playing');
assert.equal(playerView().crossfade, true);
now += times.fade;
assert.equal(playerView().crossfade, false);
assert.equal(send('pause').type, 'MEDIA_TOGGLE_PAUSE');
assert.equal(player.report.state, 'playing');
report('paused');
assert.equal(player.report.state, 'paused');
now += times.controls;
send('tick');
assert.equal(player.controls_visible, true);
assert.equal(send('step', { direction: 1 }), null);
assert.equal(send('seek', { position_ms: -100 }).position_ms, 0);
assert.equal(send('seek', { position_ms: 300000 }).position_ms, 213000);
assert.equal(send('seek', { position_ms: NaN }), null);
assert.equal(send('skip', { direction: -1 }).delta_ms, -10000);
assert.equal(player.label, -10);
assert.equal(send('skip', { direction: 1 }).delta_ms, 10000);
assert.equal(send('skip', { direction: 0 }), null);
now += times.label;
send('tick');
assert.equal(player.label, 0);
report('paused', { buffering: true });
assert.equal(player.controls_visible, true);
assert.equal(playerView().spinner, false);
assert.equal(send('pause').type, 'MEDIA_TOGGLE_PAUSE');
send('toggle-controls');
assert.equal(playerView().spinner, true);
send('toggle-controls');
report('buffering');
assert.equal(playerView().spinner, true);
report('playing', { duration_ms: null });
assert.equal(send('seek', { position_ms: 100 }), null);
assert.equal(send('skip', { direction: 1 }), null);
send('toggle-controls');
assert.equal(player.controls_visible, false);
send('toggle-controls');
now += times.controls - 1;
send('tick');
assert.equal(player.controls_visible, true);
now++;
send('tick');
assert.equal(player.controls_visible, false);
assert.equal(send('retry'), null);
report('error', { error_code: 'stream_failed' });
assert.equal(player.controls_visible, true);
now += times.controls;
send('tick');
assert.equal(player.controls_visible, true);
assert.equal(send('retry').type, 'MEDIA_RETRY');
report('opening');
report('playing');
assert.equal(report('ended').type, 'MEDIA_CLOSE');
now += times.zoom - 1;
send('tick');
assert.equal(player.phase, 'exiting');
now++;
send('tick');
assert.equal(player.phase, 'closed');

send('open', { kind: 'tv', id: 'vtv1', source_rect });
assert.equal(send('step', { direction: 1 }), null);
report('playing', { duration_ms: null });
assert.equal(send('pause'), null);
assert.equal(send('step', { direction: 1 }).step, 1);
assert.equal(send('step', { direction: 0 }), null);
report('switching', { id: 'vtv2', duration_ms: null });
assert.equal(player.report.id, 'vtv2');
assert.equal(send('step', { direction: -1 }).step, -1);
report('playing', { id: 'vtv1' });
assert.equal(player.report.state, 'switching');
report('playing', { duration_ms: null });
assert.equal(send('close', { sourceVisible: false }).type, 'MEDIA_CLOSE');
now += times.fade;
send('tick');
assert.equal(player.phase, 'closed');

let queued = new Map(), sequence = 0;
const emitted = [];
const transport = globalThis.NNMediaMock.create({
  schedule: (fn) => { queued.set(++sequence, fn); return sequence; },
  cancel: (id) => queued.delete(id),
  receive: (event) => emitted.push(event),
});
function flush() {
  const batch = queued;
  queued = new Map();
  for (const fn of batch.values()) fn();
}
transport.list('yt');
transport.send({ type: 'MEDIA_SEARCH', q: 'coffee' });
flush();
assert.deepEqual(emitted.at(-1).items.map(({ id }) => id), ['coffeeVN001']);
transport.setOnline(false);
transport.list('tv');
flush();
assert.equal(emitted.at(-1).state, 'offline');
transport.setOnline(true);
transport.setFailure(true);
transport.send({ type: 'MEDIA_RETRY' });
flush();
assert.equal(emitted.at(-1).state, 'error');
transport.setFailure(false);
transport.send({ type: 'MEDIA_OPEN', kind: 'yt', id: 'coffeeVN001', source_rect });
flush();
transport.send({ type: 'MEDIA_SEEK', position_ms: 200000 });
assert.equal(emitted.at(-1).report.state, 'buffering');
flush();
transport.advance(15000);
assert.equal(emitted.at(-1).report.state, 'ended');

const channel = process.env.CHROME_CHANNEL || 'chrome';
const browser = await chromium.launch({ channel });
try {
  const page = await browser.newPage({ viewport: { width: 1400, height: 960 } });
  const errors = [];
  page.on('pageerror', (error) => errors.push(error.message));
  const path = fileURLToPath(new URL('../../design/screens/assistant-nav.html', import.meta.url));
  const out = fileURLToPath(new URL('../../ui-embedded/sim/out/t26-web/', import.meta.url));
  if (process.argv.includes('--png')) await mkdir(out, { recursive: true });
  for (const [theme, locale, platform] of [['dark', 'en', 'embedded-4in3'], ['light', 'vi', 'embedded-7in']]) {
    await page.goto(pathToFileURL(path) + '?scene=Apps&theme=' + theme + '&locale=' + locale + '&platform=' + platform,
      { waitUntil: 'domcontentloaded' });
    const media = page.locator('#media');
    const screenshot = async (name) => {
      assert.deepEqual(await page.evaluate(() => DS.audit()), []);
      if (process.argv.includes('--png')) await page.locator('#panel').screenshot({ path: resolve(out, name + '-' + theme + '.png') });
    };
    await page.getByRole('button', { name: 'YouTube', exact: true }).click();
    await media.locator('.nn-video-card').first().waitFor();
    assert.equal(await media.locator('.nn-video-card').count(), 6);
    if (platform === 'embedded-4in3') {
      assert.ok(await media.locator('.nn-media__results').evaluate((results) => {
        const cards = results.querySelectorAll('.nn-video-card');
        const second = cards[3].getBoundingClientRect();
        return results.getBoundingClientRect().bottom >= second.top + second.height / 2;
      }), 'at least half of the second YouTube row is visible at 800 × 480');
    }
    await screenshot('youtube');
    const search = media.locator('input');
    const clear = media.locator('.nn-media__header > button').last();
    assert.equal(await clear.isVisible(), false);
    await search.fill('zzzz');
    assert.equal(await clear.isVisible(), true);
    await media.getByRole('button', { name: 'Enter', exact: true }).click();
    await media.locator('.nn-empty-state').waitFor();
    assert.equal(await media.locator('.nn-video-card').count(), 0);
    await page.evaluate(() => mediaStudy.simulate('offline'));
    await media.getByRole('button', { name: locale === 'vi' ? 'Th\u1eed l\u1ea1i' : 'Retry' }).waitFor();
    await page.evaluate(() => mediaStudy.mock.setOnline(true));
    await media.getByRole('button', { name: locale === 'vi' ? 'Th\u1eed l\u1ea1i' : 'Retry' }).click();
    await media.locator('.nn-empty-state').waitFor();
    await clear.click();
    await media.locator('.nn-video-card').first().waitFor();
    assert.equal(await media.locator('.nn-video-card').count(), 6);
    assert.equal(await clear.isVisible(), false);
    await search.fill('coffee');
    await search.press('Enter');
    await media.locator('.nn-video-card').first().waitFor();
    assert.equal(await media.locator('.nn-video-card').count(), 1);
    await media.locator('.nn-video-card').click();
    const playerState = (state) => media.locator('[data-player-state="' + state + '"]').waitFor();
    await playerState('playing');
    for (const part of ['top', 'bottom']) {
      const bar = media.locator('.nn-media__' + part);
      assert.ok(await bar.evaluate((node) => node.getBoundingClientRect().height <=
        parseFloat(getComputedStyle(node).getPropertyValue('--nn-control-height-sm'))));
    }
    await screenshot('player');
    await media.getByRole('slider').press('End');
    await playerState('buffering');
    await playerState('playing');
    await page.evaluate(() => mediaStudy.mock.simulate('ended'));
    await media.locator('.nn-media__player').waitFor({ state: 'detached' });
    assert.ok((await media.getByRole('status').textContent()).trim());
    await page.keyboard.press('Escape');
    await page.getByRole('button', { name: locale === 'vi' ? 'Truy\u1ec1n h\u00ecnh' : 'TV', exact: true }).click();
    await media.locator('.nn-channel-tile').first().waitFor();
    assert.equal(await media.locator('.nn-channel-tile').count(), 8);
    await screenshot('tv');
    await media.locator('.nn-channel-tile').first().click();
    await playerState('playing');
    await media.getByRole('button', { name: locale === 'vi' ? 'K\u00eanh ti\u1ebfp theo' : 'Next channel' }).click();
    await playerState('switching');
    await playerState('playing');
    assert.equal(await page.evaluate(() => mediaStudy.model.report.id), 'vtv2');
    assert.equal(await media.getByRole('slider').count(), 0);
    await screenshot('live');
    await page.evaluate(() => mediaStudy.mock.simulate('error'));
    await playerState('error');
    await media.getByRole('button', { name: locale === 'vi' ? 'Th\u1eed l\u1ea1i' : 'Retry' }).click();
    await playerState('opening');
    await playerState('playing');
    await page.keyboard.press('Escape');
    await media.locator('.nn-media__player').waitFor({ state: 'detached' });
  }
  assert.deepEqual(errors, []);
} finally {
  await browser.close();
}
console.log('ok   F21 player transitions, mock lifecycle and two panel layouts');
