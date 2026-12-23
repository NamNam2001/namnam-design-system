import assert from 'node:assert/strict';
import { mkdir, readFile } from 'node:fs/promises';
import { runInNewContext } from 'node:vm';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import { chromium } from 'playwright-core';
import '../../design/specimen/modules/player.js';
import '../../design/specimen/modules/tv-guide.js';
import '../../design/contracts/media-mock.js';

const { init, reduce, view } = globalThis.NNPlayer;
const generated = { window: {} };
runInNewContext(await readFile(new URL('../../build/web/tokens.js', import.meta.url), 'utf8'), generated);
const tokens = generated.window.DS_TOKENS.combos['dark/embedded-4in3'];
const ms = (key) => parseInt(tokens['motion.duration.' + key].css, 10);
const times = { controls: ms('video-controls'), spinner: ms('video-spinner'),
  zoom: ms('zoom'), fade: ms('exit'), label: ms('video-label'), banner: ms('video-banner') };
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
assert.deepEqual(send('step', { direction: 1 }), { type: 'MEDIA_VIDEO_STEP', step: 1 });
assert.equal(send('swipe', { direction: 1 }), null);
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

// The drawer stays through a choice, and a tap on the picture closes it with everything else.
const show = (overlay) => send('show', { overlay });
const request = (intent) => send('request', { intent });
const later = (time) => { now += time; send('tick'); };
send('open', { kind: 'tv', id: 'vtv1', source_rect });
report('playing', { duration_ms: null });
show('channels');
later(times.controls * 3);
assert.equal(player.overlay, 'channels');
assert.equal(playerView().bars, false);
assert.deepEqual(request({ type: 'MEDIA_TUNE', id: 'htv7' }), { type: 'MEDIA_TUNE', id: 'htv7' });
assert.equal(request({ type: 'MEDIA_TUNE', id: 'vtv1' }), null);
assert.equal(request({ type: 'MEDIA_TUNE' }), null);
report('switching', { id: 'htv7' });
report('playing');
assert.equal(player.overlay, 'channels');
assert.equal(playerView().banner, false);
send('toggle-controls');
assert.deepEqual([player.overlay, player.controls_visible, playerView().banner], [null, false, false]);

// A swipe leaves the picture free, and the banner names the channel until it has played for a moment.
later(times.banner);
assert.equal(send('swipe', { direction: 1 }).step, 1);
assert.equal(player.controls_visible, false);
report('switching', { id: 'htv9' });
assert.deepEqual([playerView().banner, playerView().spinner], [true, false]);
later(times.banner * 2);
assert.deepEqual([playerView().banner, playerView().spinner], [true, true]);
report('playing');
later(times.banner - 1);
assert.equal(playerView().banner, true);
later(1);
assert.equal(playerView().banner, false);

// One popover at a time. It holds the bars; a tap on the picture closes only the popover.
show('volume');
assert.equal(request({ type: 'MEDIA_VOLUME', value: 40 }).value, 40);
assert.equal(request({ type: 'MEDIA_VOLUME', value: -1 }), null);
show('more');
later(times.controls * 2);
assert.deepEqual([player.overlay, playerView().bars], ['more', true]);
assert.equal(request({ type: 'MEDIA_SLEEP', minutes: 30 }).minutes, 30);
assert.deepEqual(show('schedule'), { type: 'MEDIA_SCHEDULE', id: 'htv9' });
send('toggle-controls');
assert.deepEqual([player.overlay, player.controls_visible], [null, true]);
show('more');
show('more');
assert.equal(player.overlay, null);
show('volume');
assert.equal(request({ type: 'MEDIA_LAST_CHANNEL', id: 'vtv1' }).id, 'vtv1');
assert.equal(player.overlay, null);
assert.equal(request({ type: 'MEDIA_FAVORITE', id: 'htv9', favorite: true }).favorite, true);
assert.equal(request({ type: 'MEDIA_SEEK', position_ms: 1 }), null);

// Another channel by voice or a button closes the schedule, which names the old one. A level may stay in use.
show('schedule');
later(times.controls * 2);
report('switching', { id: 'vtv3' });
assert.deepEqual([player.overlay, player.controls_visible], [null, true]);
report('playing');
later(times.controls - 1);
assert.equal(player.controls_visible, true);
show('volume');
report('switching', { id: 'htv9' });
assert.equal(player.overlay, 'volume');
report('playing');
report('error', { error_code: 'stream_failed' });
assert.equal(send('step', { direction: 1 }).step, 1);
assert.equal(request({ type: 'MEDIA_TUNE', id: 'vtv1' }).id, 'vtv1');
show('channels');
send('close');
assert.equal(player.overlay, null);
later(times.zoom);

send('open', { kind: 'yt', id: 'coffeeVN001', source_rect });
show('channels');
assert.equal(show('schedule'), null);
assert.equal(player.overlay, null);
assert.equal(request({ type: 'MEDIA_TUNE', id: 'vtv1' }), null);
show('volume');
assert.equal(player.overlay, 'volume');
send('close', { sourceVisible: false });
later(times.fade);

// The buttons in the middle: ready to play or pause, and nothing else there.
send('open', { kind: 'yt', id: 'coffeeVN001', source_rect });
assert.equal(playerView().middle, false);
report('playing');
assert.equal(playerView().middle, true);
show('volume');
assert.equal(playerView().middle, false);
send('toggle-controls');
send('toggle-controls');
assert.equal(playerView().middle, false);

// Taps in a row add up. A tap the other way starts over.
assert.deepEqual([1, 1, 1].map((direction) => send('skip', { direction }).delta_ms), [10000, 10000, 10000]);
assert.equal(player.label, 30);
send('skip', { direction: -1 });
assert.equal(player.label, -10);
later(times.label);
send('skip', { direction: -1 });
assert.equal(player.label, -10);

// The drawer asks for its list, closes by a choice, and asks again when the video changes under it.
assert.deepEqual(show('next'), { type: 'MEDIA_NEXT_LIST', id: 'coffeeVN001' });
later(times.controls * 3);
assert.deepEqual([player.overlay, playerView().bars, playerView().middle], ['next', false, false]);
assert.deepEqual(report('switching', { id: 'gardenVN001' }), { type: 'MEDIA_NEXT_LIST', id: 'gardenVN001' });
assert.deepEqual([player.overlay, player.label, playerView().banner], ['next', 0, false]);
assert.equal(request({ type: 'MEDIA_PLAY', id: 'gardenVN001' }), null);
assert.equal(request({ type: 'MEDIA_PLAY' }), null);
assert.equal(player.overlay, 'next');
assert.equal(request({ type: 'MEDIA_PLAY', id: 'riverVN0001' }).id, 'riverVN0001');
assert.deepEqual([player.overlay, player.controls_visible], [null, true]);
report('playing', { id: 'coffeeVN001' });
assert.equal(player.report.id, 'gardenVN001');
report('playing');
assert.equal(request({ type: 'MEDIA_AUTOPLAY', on: false }).on, false);
assert.equal(request({ type: 'MEDIA_AUTOPLAY' }), null);
assert.equal(request({ type: 'MEDIA_SLEEP', minutes: 30 }).minutes, 30);

// A notice goes with its own button and with the video.
const notice = (kind) => send('notice', { notice: kind });
assert.equal(request({ type: 'MEDIA_CANCEL_NEXT' }), null);
notice('resumed');
assert.deepEqual([player.notice, playerView().middle], ['resumed', true]);
notice('next');
assert.equal(playerView().middle, false);
assert.equal(request({ type: 'MEDIA_STILL_WATCHING' }), null);
assert.equal(player.notice, 'next');
assert.equal(request({ type: 'MEDIA_CANCEL_NEXT' }).type, 'MEDIA_CANCEL_NEXT');
assert.equal(player.notice, null);
notice('still_watching');
assert.equal(request({ type: 'MEDIA_STILL_WATCHING' }).type, 'MEDIA_STILL_WATCHING');
notice('next');
report('switching', { id: 'riverVN0001' });
assert.equal(player.notice, null);
notice('something');
assert.equal(player.notice, null);
notice('next');
send('close', { sourceVisible: false });
assert.equal(player.notice, null);
later(times.fade);
send('open', { kind: 'tv', id: 'vtv1', source_rect });
report('playing', { duration_ms: null });
notice('next');
assert.equal(show('next'), null);
assert.deepEqual([player.notice, player.overlay], [null, null]);
for (const type of ['MEDIA_PLAY', 'MEDIA_NEXT_LIST']) assert.equal(request({ type, id: 'riverVN0001' }), null);
assert.equal(request({ type: 'MEDIA_AUTOPLAY', on: true }), null);
send('close', { sourceVisible: false });
later(times.fade);

const { groups, matches, progress, minutesLeft, clock } = globalThis.NNTvGuide;
const guide = [{ id: 'a', group: 'VTV', now: 'News', now_start_s: 1000, now_end_s: 1600 }, { id: 'b', group: 'Phim', now: null },
  { id: 'c', group: 'VTV', now: null }, { id: 'd', group: '', now: null }];
assert.deepEqual(groups(guide), ['VTV', 'Phim']);
assert.deepEqual(['all', 'favorites', { group: 'VTV' }].map((filter) =>
  guide.filter((channel) => matches(channel, filter, ['c', 'gone'])).length), [4, 1, 2]);
assert.deepEqual([progress(guide[0], 1150), minutesLeft(guide[0], 1150)], [25, 8]);
assert.deepEqual([progress(guide[1], 1150), minutesLeft(guide[0], 1600), progress(guide[0], null)], [null, null, null]);
assert.equal(clock(18 * 3600 + 5 * 60, 420), '01:05');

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
const last = (type) => emitted.filter((event) => event.type === type).at(-1);
// Autoplay holds the last frame, counts down and goes on. Without it the video ends.
transport.advance(15000);
assert.equal(last('player').report.state, 'paused');
assert.deepEqual([last('notice').notice.kind, last('notice').notice.seconds], ['next', 5]);
flush();
assert.equal(last('notice').notice.seconds, 4);
for (let i = 0; i < 4; i++) flush();
assert.deepEqual([last('player').report.id, last('player').report.state, last('notice').notice], ['coastal0001', 'switching', null]);
flush();
assert.equal(transport.watched('coffeeVN001'), 100);
transport.send({ type: 'MEDIA_VIDEO_STEP', step: -1 });
flush();
assert.deepEqual([last('player').report.id, last('player').report.position_ms], ['coffeeVN001', 0]);
transport.send({ type: 'MEDIA_AUTOPLAY', on: false });
transport.advance(213000);
assert.equal(last('player').report.state, 'ended');
transport.send({ type: 'MEDIA_CLOSE' });
// A partly watched video goes on where it was, and says so for a moment.
transport.send({ type: 'MEDIA_OPEN', kind: 'yt', id: 'walkHanoi01', source_rect });
assert.deepEqual([transport.state().video.previous, transport.state().video.next], [false, true]);
flush();
assert.deepEqual(last('notice').notice, { kind: 'resumed', position_ms: 252000 });
assert.equal(last('player').report.position_ms, 252000);
flush();
assert.equal(last('notice').notice, null);
transport.send({ type: 'MEDIA_NEXT_LIST', id: 'walkHanoi01' });
assert.equal(last('next').state, 'loading');
flush();
assert.deepEqual([last('next').state, last('next').items.length], ['ready', 5]);
transport.send({ type: 'MEDIA_PLAY', id: 'railway0001' });
flush();
assert.deepEqual([last('switch').video.id, transport.state().video.next], ['railway0001', false]);
transport.send({ type: 'MEDIA_NEXT_LIST', id: 'railway0001' });
flush();
assert.equal(last('next').state, 'empty');
transport.askStillWatching();
transport.send({ type: 'MEDIA_STILL_WATCHING' });
assert.equal(last('notice').notice, null);
transport.send({ type: 'MEDIA_CLOSE' });
const topic = (id) => {
  transport.send({ type: 'MEDIA_TOPIC', topic: id });
  flush();
  return last('catalog');
};
assert.deepEqual(topic('@recent').items.map(({ id }) => id).slice(0, 3), ['railway0001', 'walkHanoi01', 'coffeeVN001']);
assert.deepEqual([topic('travel').items.length, topic('kids').state, topic('').items.length], [3, 'empty', 6]);
transport.send({ type: 'MEDIA_OPEN', kind: 'tv', id: 'vtv1', source_rect });
flush();
transport.send({ type: 'MEDIA_TUNE', id: 'hbo' });
assert.deepEqual([emitted.at(-1).report.id, emitted.at(-1).report.state], ['hbo', 'switching']);
assert.equal(transport.state().tv.last_id, 'vtv1');
flush();
transport.send({ type: 'MEDIA_FAVORITE', id: 'hbo', favorite: true });
assert.ok(transport.state().tv.favorites.includes('hbo'));
transport.send({ type: 'MEDIA_VOLUME', value: 60 });
assert.equal(transport.state().device.volume.pending, true);
flush();
assert.deepEqual([transport.state().device.volume.value, transport.state().device.volume.pending], [60, false]);
transport.send({ type: 'MEDIA_SCHEDULE', id: 'hbo' });
assert.equal(emitted.at(-1).state, 'loading');
flush();
assert.deepEqual([emitted.at(-1).state, emitted.at(-1).items.length], ['ready', 12]);
transport.send({ type: 'MEDIA_SCHEDULE', id: 'vtv4' });
flush();
assert.equal(emitted.at(-1).state, 'empty');

const channel = process.env.CHROME_CHANNEL || 'chrome';
const browser = await chromium.launch({ channel });
try {
  const page = await browser.newPage({ viewport: { width: 1400, height: 960 } });
  const errors = [];
  page.on('pageerror', (error) => errors.push(error.message));
  const path = fileURLToPath(new URL('../../design/screens/assistant-nav.html', import.meta.url));
  const out = fileURLToPath(new URL('../../ui-embedded/sim/out/t26-web/', import.meta.url));
  if (process.argv.includes('--png')) await mkdir(out, { recursive: true });
  for (const [theme, locale, platform, dims] of [['dark', 'en', 'embedded-4in3', false], ['light', 'vi', 'embedded-7in', true]]) {
    await page.goto(pathToFileURL(path) + '?scene=Apps&theme=' + theme + '&locale=' + locale + '&platform=' + platform + (dims ? '&videoBrightness' : ''),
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
        const picture = cards[3].querySelector('.nn-video-card__image').getBoundingClientRect();
        return results.getBoundingClientRect().bottom >= picture.top + picture.height / 2;
      }), 'at least half of the pictures in the second YouTube row is visible at 800 × 480');
    }
    await screenshot('youtube');
    const search = media.locator('input');
    const clear = media.locator('.nn-app-header__slot > button').last();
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
    assert.ok(await media.locator('.nn-media__overlay').evaluate((node) => {
      const token = (name) => parseFloat(getComputedStyle(node).getPropertyValue('--nn-' + name));
      const height = (part) => node.querySelector('.nn-media__' + part).getBoundingClientRect().height;
      const action = token('media-action-height');
      return height('top') <= action && height('bottom') <= action + token('control-height-sm') + token('space-xs');
    }), 'the bars take no more than their rows');
    const named = (role, en, vi) => media.getByRole(role, { name: locale === 'vi' ? vi : en, exact: true });
    const model = () => page.evaluate(() => mediaStudy.model.report);
    const tapPicture = () => media.locator('.nn-media__overlay').click({ position: { x: 60, y: 200 } });
    assert.equal(await media.locator('.nn-media__middle > button').count(), 3);
    await screenshot('player');
    await named('button', 'Pause', 'T\u1ea1m d\u1eebng').click();
    await playerState('paused');
    await named('button', 'Play', 'Ph\u00e1t').click();
    await playerState('playing');
    await named('button', 'Forward 10 seconds', 'T\u1edbi 10 gi\u00e2y').click();
    await playerState('buffering');
    await playerState('playing');
    assert.ok((await model()).position_ms >= 10000);

    // Autoplay is painted where it is: the button keeps the focus.
    const autoplay = named('button', 'Autoplay', 'T\u1ef1 ph\u00e1t');
    await autoplay.click();
    assert.deepEqual([await autoplay.getAttribute('aria-pressed'), await autoplay.evaluate((node) => node === document.activeElement)],
      ['false', true]);
    await autoplay.click();

    // The end of the video: the notice counts down, and Cancel leaves the last frame.
    await page.evaluate(() => mediaStudy.mock.advance(1e7));
    const about = media.locator('.nn-media__notice');
    await about.waitFor();
    await screenshot('notice-next');
    const keep = await about.elementHandle();
    const words = await about.innerText();
    await page.waitForFunction((old) => document.querySelector('.nn-media__notice').innerText !== old, words);
    assert.ok(await keep.evaluate((node) => node.isConnected));
    await named('button', 'Cancel', 'H\u1ee7y').click();
    await about.waitFor({ state: 'detached' });
    assert.equal((await model()).state, 'paused');
    await page.evaluate(() => mediaStudy.mock.askStillWatching());
    await screenshot('notice-still');
    await named('button', 'Continue', 'Xem ti\u1ebfp').click();
    await about.waitFor({ state: 'detached' });

    // Next, previous, and the drawer with the next videos.
    await named('button', 'Previous', 'B\u00e0i tr\u01b0\u1edbc').click();
    await playerState('switching');
    await playerState('playing');
    assert.equal((await model()).id, 'walkHanoi01');
    assert.equal(await named('button', 'Previous', 'B\u00e0i tr\u01b0\u1edbc').isDisabled(), true);
    await about.waitFor();
    await screenshot('notice-resumed');
    await named('button', 'Up next', 'Ti\u1ebfp theo').click();
    const nextDrawer = media.locator('.nn-media__drawer');
    await nextDrawer.locator('.nn-video-card').first().waitFor();
    assert.equal(await nextDrawer.locator('.nn-video-card').count(), 5);
    assert.deepEqual(await nextDrawer.locator('.nn-video-card__image').first().evaluate((node) => [node.offsetWidth, node.offsetHeight]), [128, 72]);
    await screenshot('next');
    await nextDrawer.locator('.nn-video-card').nth(4).click();
    await nextDrawer.waitFor({ state: 'detached' });
    await playerState('playing');
    assert.equal((await model()).id, 'railway0001');
    assert.equal(await named('button', 'Next', 'B\u00e0i sau').isDisabled(), true);
    await named('button', 'Up next', 'Ti\u1ebfp theo').click();
    await nextDrawer.locator('.nn-empty-state').waitFor();
    await tapPicture();
    await nextDrawer.waitFor({ state: 'detached' });
    await tapPicture();
    await named('button', 'More', 'Th\u00eam').click();
    assert.equal(await named('button', 'Schedule', 'L\u1ecbch ph\u00e1t s\u00f3ng').count(), 0);
    await screenshot('player-more');
    await page.evaluate(() => mediaStudy.mock.send({ type: 'MEDIA_SEEK', position_ms: 60000 }));
    await playerState('playing');
    await media.locator('.nn-media__popover .nn-list-item').click();
    await playerState('buffering');
    assert.equal((await model()).position_ms, 0);
    await playerState('playing');
    await media.getByRole('slider').press('End');
    await playerState('buffering');
    assert.equal((await model()).position_ms, (await model()).duration_ms);
    await playerState('playing');
    await page.evaluate(() => mediaStudy.mock.simulate('ended'));
    await media.locator('.nn-media__player').waitFor({ state: 'detached' });
    assert.ok((await media.getByRole('status').textContent()).trim());

    // Topics. A chip clears the search; the recent list is there when the player has closed.
    await named('radio', 'Recent', 'Xem g\u1ea7n \u0111\u00e2y').click();
    assert.equal(await search.inputValue(), '');
    const cards = media.locator('.nn-video-card');
    // Another word in the same list is another list.
    assert.deepEqual(await page.evaluate(() => {
      const item = { id: 'a', title: 'Title', channel: 'Channel', live: false, duration_s: 60, thumb: 'video-0' };
      const list = NNMediaVideo.cards({ watched: () => 0 }, [item], () => {});
      return [{}, { title: 'Other' }, { channel: 'Other' }, { live: true }, { duration_s: 61 }].map((next) => list.shows([{ ...item, ...next }]));
    }), [true, false, false, false, false]);
    await page.waitForFunction(() => document.querySelectorAll('.nn-video-card').length === 5);
    assert.equal(await media.locator('.nn-video-card__track').count(), 5);
    await cards.nth(1).click();
    await playerState('playing');
    const opened = (await model()).id;
    // A notice that comes during a drag on the position does not take the seek away.
    const track = await media.getByRole('slider').boundingBox();
    const at = (part) => [track.x + track.width * part, track.y + track.height / 2];
    await page.mouse.move(...at(0.3));
    await page.mouse.down();
    await page.evaluate(() => mediaStudy.mock.askStillWatching());
    await page.waitForFunction(() => mediaStudy.model.notice === 'still_watching');
    // Neither does a report of the device.
    await page.evaluate(() => mediaStudy.mock.patch({ device: { now_s: 1792853060 } }));
    await page.waitForTimeout(120);
    await page.mouse.move(...at(0.7));
    const asking = media.locator('.nn-media__notice[data-kind=still_watching]');
    assert.equal(await asking.count(), 0);
    await page.mouse.up();
    await asking.waitFor();
    const { position_ms, duration_ms } = await model();
    assert.ok(Math.abs(position_ms / duration_ms - 0.7) < 0.05, 'The drag moved the video');
    await page.keyboard.press('Escape');
    await media.locator('.nn-media__player').waitFor({ state: 'detached' });
    await page.waitForFunction((id) => document.querySelector('.nn-video-card__title').textContent === mediaStudy.mock.item('yt', id).title, opened);
    await screenshot('recent');
    // A topic that is chosen before the quiet answer of Recent shows that it loads.
    await cards.nth(1).click();
    await playerState('playing');
    await page.keyboard.press('Escape');
    assert.ok(await page.evaluate((label) => new Promise((resolve, reject) => {
      const poll = () => {
        if (document.querySelector('.nn-media__player')) return requestAnimationFrame(poll);
        const topic = [...document.querySelectorAll('.nn-media__chips [role=radio]')].find((node) => node.textContent.includes(label));
        if (!topic) return reject(new Error('No topic ' + label));
        topic.click();
        resolve(!!document.querySelector('.nn-media__grid[aria-busy=true]'));
      };
      poll();
    }), locale === 'vi' ? 'N\u1ea5u \u0103n' : 'Cooking'));
    await named('radio', 'Kids', 'Thi\u1ebfu nhi').click();
    await media.locator('.nn-empty-state').waitFor();
    await page.evaluate(() => mediaStudy.mock.setRecent([]));
    await named('radio', 'Recent', 'Xem g\u1ea7n \u0111\u00e2y').click();
    await media.getByText(locale === 'vi' ? 'Ch\u01b0a xem video n\u00e0o' : 'Nothing watched yet').waitFor();
    await screenshot('recent-empty');
    await page.evaluate(() => mediaStudy.mock.setFailure(true));
    await named('radio', 'Travel', 'Du l\u1ecbch').click();
    await media.getByRole('button', { name: locale === 'vi' ? 'Th\u1eed l\u1ea1i' : 'Retry' }).waitFor();
    await page.evaluate(() => mediaStudy.mock.setFailure(false));
    await media.getByRole('button', { name: locale === 'vi' ? 'Th\u1eed l\u1ea1i' : 'Retry' }).click();
    await cards.first().waitFor();
    assert.equal(await cards.count(), 3);
    await page.keyboard.press('Escape');
    await page.getByRole('button', { name: locale === 'vi' ? 'Truy\u1ec1n h\u00ecnh' : 'TV', exact: true }).click();
    await media.locator('.nn-channel-tile').first().waitFor();
    assert.equal(await media.locator('.nn-channel-tile').count(), 12);
    await screenshot('tv');
    const chip = (en, vi) => media.getByRole('radio', { name: locale === 'vi' ? vi : en, exact: true });
    const button = (en, vi) => media.getByRole('button', { name: locale === 'vi' ? vi : en, exact: true });
    await chip('Movies', 'Phim').click();
    assert.equal(await media.locator('.nn-channel-tile:visible').count(), 2);
    await chip('Favourites', 'Y\u00eau th\u00edch').click();
    assert.equal(await media.locator('.nn-channel-tile:visible').count(), 2);
    await page.evaluate(() => mediaStudy.mock.patch({ tv: { favorites: [] } }));
    await media.locator('.nn-empty-state').waitFor();
    await screenshot('favorites');
    await page.evaluate(() => mediaStudy.mock.patch({ tv: { favorites: ['vtv1', 'htv7'] } }));
    await chip('All', 'T\u1ea5t c\u1ea3').click();
    await media.getByRole('button', { name: locale === 'vi' ? '\u0110i\u1ec1u khi\u1ec3n nhanh' : 'Quick controls' }).click();
    await page.locator('#controls [role=dialog]').waitFor();
    await page.keyboard.press('Escape');
    await media.locator('.nn-channel-tile').first().waitFor();
    await chip('VTV', 'VTV').click();
    const listed = await media.locator('.nn-channel-tile:visible').count();
    assert.ok(listed < 12);
    await media.locator('.nn-channel-tile').first().click();
    await playerState('playing');
    await button('Next', 'K\u00eanh k\u1ebf').click();
    await playerState('switching');
    await playerState('playing');
    assert.equal(await page.evaluate(() => mediaStudy.model.report.id), 'vtv2');
    assert.equal(await media.getByRole('slider').count(), 0);
    await screenshot('live');
    await button('Channels', 'K\u00eanh').click();
    const drawer = media.locator('.nn-media__drawer');
    assert.equal(await drawer.locator('[aria-current]').count(), 1);
    // The drawer has its own filter: it starts with all channels and leaves the list behind it alone.
    assert.equal(await drawer.locator('.nn-channel-tile:visible').count(), 12);
    await drawer.getByRole('radio', { name: locale === 'vi' ? 'Phim' : 'Movies', exact: true }).click();
    assert.equal(await drawer.locator('.nn-channel-tile:visible').count(), 2);
    await drawer.getByRole('radio', { name: locale === 'vi' ? 'T\u1ea5t c\u1ea3' : 'All', exact: true }).click();
    // A repaint of the bars leaves an open panel alone.
    const stall = async (panel) => {
      const place = () => page.evaluate((selector) => {
        const node = document.querySelector(selector);
        return [node.scrollTop, node.closest('.nn-media__drawer,.nn-media__popover').contains(document.activeElement)];
      }, panel);
      await page.evaluate((selector) => {
        const node = document.querySelector(selector);
        node.scrollTop = 40;
        node.closest('.nn-media__drawer,.nn-media__popover').querySelector('button').focus({ preventScroll: true });
      }, panel);
      const before = await place();
      assert.ok(before[0] > 0 && before[1]);
      await page.evaluate(() => mediaStudy.mock.simulate('buffering'));
      await playerState('buffering');
      assert.deepEqual(await place(), before);
      await page.evaluate(() => mediaStudy.mock.simulate('playing'));
      await playerState('playing');
      assert.deepEqual(await place(), before);
    };
    await stall('.nn-media__rows');
    await screenshot('drawer');
    await drawer.locator('.nn-channel-tile').nth(3).click();
    await playerState('switching');
    await playerState('playing');
    assert.equal(await drawer.count(), 1);
    assert.equal(await page.evaluate(() => mediaStudy.model.report.id), 'vtv4');
    await media.locator('.nn-media__overlay').click({ position: { x: 60, y: 200 } });
    await drawer.waitFor({ state: 'detached' });
    await media.locator('.nn-media__overlay').click({ position: { x: 60, y: 200 } });
    await button('Last', 'V\u1eeba xem').click();
    await playerState('switching');
    await playerState('playing');
    assert.equal(await page.evaluate(() => mediaStudy.model.report.id), 'vtv2');
    await button('Favourite', 'Y\u00eau th\u00edch').click();
    assert.ok(await page.evaluate(() => mediaStudy.mock.state().tv.favorites.includes('vtv2')));
    await button('Volume', '\u00c2m l\u01b0\u1ee3ng').click();
    await media.getByRole('slider').press('ArrowRight');
    assert.equal(await page.evaluate(() => mediaStudy.mock.state().device.volume.value), 40);
    await screenshot('volume');
    await button('More', 'Th\u00eam').click();
    await chip('30', '30').click();
    assert.equal(await page.evaluate(() => mediaStudy.mock.state().tv.sleep_minutes), 30);
    assert.equal(await media.getByRole('slider').count(), dims ? 1 : 0); // Brightness, only where video can be dimmed.
    await screenshot('more');
    await media.getByRole('button', { name: locale === 'vi' ? 'L\u1ecbch ph\u00e1t s\u00f3ng' : 'Schedule' }).click();
    await media.locator('.nn-media__programme[aria-current]').waitFor();
    assert.equal(await media.locator('.nn-media__programme').count(), 12);
    await stall('.nn-media__programmes');
    await screenshot('schedule');
    await media.locator('.nn-media__overlay').click({ position: { x: 60, y: 200 } });
    await page.evaluate(() => mediaStudy.mock.simulate('error'));
    await playerState('error');
    await media.getByRole('button', { name: locale === 'vi' ? 'Th\u1eed l\u1ea1i' : 'Retry' }).click();
    await playerState('opening');
    await playerState('playing');
    await page.keyboard.press('Escape');
    await media.locator('.nn-media__player').waitFor({ state: 'detached' });
    assert.equal(await media.locator('.nn-channel-tile:visible').count(), listed); // The filter of the list was kept.
  }
  assert.deepEqual(errors, []);
} finally {
  await browser.close();
}
console.log('ok   F21 player transitions, mock lifecycle and two panel layouts');
