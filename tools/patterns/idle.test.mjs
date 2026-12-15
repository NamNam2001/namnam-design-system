#!/usr/bin/env node
/** RFC 022 scenario tests through the simulated display and a real browser touch gesture. */
import assert from 'node:assert/strict';
import { chromium } from 'playwright-core';

const specimen = new URL('../../design/specimen/idle.html?theme=light&platform=embedded-7in&locale=en', import.meta.url);
const browser = await chromium.launch({ channel: process.env.NN_BROWSER_CHANNEL || 'chrome' });
const page = await browser.newPage({ viewport: { width: 1400, height: 900 }, hasTouch: true });
const errors = [];
page.on('pageerror', (error) => errors.push(error.message));
page.on('console', (message) => {
  if (message.type() === 'error' && !/net::ERR|Failed to load resource/.test(message.text())) errors.push(message.text());
});

const frame = page.locator('[data-preview="embedded-7in"]');
const active = frame.locator('.idle-preview__active');
const wake = frame.locator('.nn-idle-face__wake');
const command = active.locator('button');
const press = (action) => page.locator(`[data-action="${action}"]`).click();
const load = () => page.goto(specimen.href, { waitUntil: 'load', timeout: 180000 });
let checks = 0;

function equal(actual, expected, detail) {
  assert.deepEqual(actual, expected, detail);
  checks += 1;
}

async function phase(expected, face, backlight, theme = null) {
  const readout = await page.locator('#readout').textContent();
  equal(JSON.parse(readout.split('\n').at(-1)), { phase: expected, face, backlight, theme }, 'statechart output');
  for (const panel of [frame, page.locator('[data-preview="embedded-4in3"]')]) {
    equal(await panel.getAttribute('data-face'), face, 'panel face');
    equal(await panel.getAttribute('data-theme'), theme ?? 'light', 'effective panel theme');
  }
}

async function advance(minutes) {
  for (let elapsed = 0; elapsed < minutes; elapsed += 1) await press('minute');
}

async function textContrast(panel, selector) {
  const contrast = await panel.evaluate((node, textSelector) => {
    const overlay = getComputedStyle(node, '::after');
    const rgb = (color) => color.match(/[\d.]+/g).slice(0, 3).map(Number);
    const luminance = (color) => rgb(color).map((channel, index) => {
      const ratio = Number(overlay.opacity);
      const value = Math.round(channel * (1 - ratio) + rgb(overlay.backgroundColor)[index] * ratio) / 255;
      const linear = value <= 0.04045 ? value / 12.92 : ((value + 0.055) / 1.055) ** 2.4;
      return linear * [0.2126, 0.7152, 0.0722][index];
    }).reduce((sum, value) => sum + value, 0);
    const fg = luminance(getComputedStyle(node.querySelector(textSelector)).color);
    const bg = luminance(getComputedStyle(node).backgroundColor);
    return (Math.max(fg, bg) + 0.05) / (Math.min(fg, bg) + 0.05);
  }, selector);
  equal(contrast >= 4.5, true, `${selector} on the dimmed display has ${contrast.toFixed(2)}:1 contrast`);
}

try {
  await load();
  await phase('active', 'none', 'full');
  await command.scrollIntoViewIfNeeded();
  const target = await command.boundingBox();
  const center = { x: target.x + target.width / 2, y: target.y + target.height / 2 };
  await press('minute');
  await phase('idle', 'clock', 'dim');
  equal(await active.evaluate((node) => node.hidden && node.inert), true, 'idle content locked');
  await wake.scrollIntoViewIfNeeded();
  // The wake layer must be the hit target at the position of the active control.
  const panelBox = await frame.boundingBox();
  const at = await frame.evaluate((node) => {
    const box = node.getBoundingClientRect();
    return { x: box.left + box.width / 2, y: box.top + box.height / 2 };
  });
  equal(await page.evaluate(({ x, y }) => document.elementFromPoint(x, y).className, at),
    'nn-idle-face__wake', 'wake intercepts the tap');
  await page.touchscreen.tap(at.x, at.y);
  await phase('active', 'none', 'full');
  const commandBox = await command.boundingBox();
  equal(Math.abs(commandBox.x + commandBox.width / 2 - center.x) <= 1, true, 'wake was over the control horizontally');
  equal(Math.abs(commandBox.y + commandBox.height / 2 - at.y) < commandBox.height / 2, true, 'wake was over the control vertically');
  equal(await active.locator('[data-commands]').textContent(), 'Commands: 0', 'waking tap swallowed');
  await command.tap();
  equal(await active.locator('[data-commands]').textContent(), 'Commands: 1', 'next tap sends exactly one command');
  equal(await active.evaluate((node) => node.hidden || node.inert), false, 'control available again');
  equal(panelBox.width, 1024, 'native 7-inch frame width');

  await press('longer-delay');
  await press('minute');
  await phase('active', 'none', 'full');
  await press('touch');
  await press('minute');
  await phase('active', 'none', 'full');
  await press('minute');
  await phase('idle', 'clock', 'dim');
  await press('wake');
  await phase('active', 'none', 'full');
  await press('longer-delay');

  // Crossing midnight does not restart the off timer. The end boundary restores the selected light theme.
  await press('night');
  await phase('night', 'night', 'night', 'dark');
  await textContrast(frame, '.nn-idle-face__time');
  await textContrast(frame, '.nn-idle-face__date');
  await advance(9);
  await phase('night', 'night', 'night', 'dark');
  await press('minute');
  await phase('off', 'off', 'off', 'dark');
  equal(await frame.locator('.nn-idle-face__content').isHidden(), true, 'off face has no clock');
  await press('night-off');
  await phase('night', 'night', 'night', 'dark');
  await press('night-mode');
  await phase('idle', 'clock', 'dim');
  await press('night-mode');
  await phase('night', 'night', 'night', 'dark');
  await press('morning');
  await phase('idle', 'clock', 'dim');
  await press('longer-delay');
  await phase('idle', 'clock', 'dim');

  for (const start of ['active', 'idle', 'night', 'off']) {
    await load();
    if (start === 'idle') await press('minute');
    if (start === 'night' || start === 'off') await press('night');
    if (start === 'off') await advance(10);
    equal(await page.locator('#readout').getAttribute('data-phase'), start, 'pre-alarm phase');
    await press('raise');
    await phase('active', 'none', 'full');
    equal(await active.locator('[data-status="critical"]').isVisible(), true, 'visible critical message');
    await press('minute');
    await phase('active', 'none', 'full');
    await press('ack');
    await phase('active', 'none', 'full');
    await press('minute');
    const atNight = start === 'night' || start === 'off';
    if (atNight) await phase('night', 'night', 'night', 'dark');
    else await phase('idle', 'clock', 'dim');
    equal(await frame.locator('.nn-idle-face__status [data-status]').getAttribute('data-status'), 'critical', 'acknowledged severity');
    equal(await frame.locator('.nn-idle-face__status').textContent(), '1 alarm active · Critical', 'acknowledged active count');
    await textContrast(frame, '.nn-status-dot__label');
    await press('clear');
    equal(await frame.locator('.nn-idle-face__status').isHidden(), true, 'cleared summary hidden');
  }

  await load();
  await press('raise');
  await press('clear');
  await press('minute');
  await phase('active', 'none', 'full');
  await press('ack');
  await press('minute');
  await phase('idle', 'clock', 'dim');
  await press('longer-delay');
  await phase('active', 'none', 'full');
  await press('night-mode');
  await press('night');
  await phase('idle', 'clock', 'dim');
  equal(await page.locator('[data-preview="warning"] .nn-idle-face__status').textContent(), '1 alarm active · Warning', 'warning summary text');
  equal(await page.locator('[data-preview="warning"] [data-status="warning"]').isVisible(), true, 'warning dot');
  await textContrast(page.locator('[data-preview="warning"]'), '.nn-status-dot__label');
  await textContrast(page.locator('[data-preview="day"]'), '.nn-idle-face__time');
  await textContrast(page.locator('[data-preview="day"]'), '.nn-idle-face__date');
  equal(await page.evaluate(() => DS.audit()), [], 'specimen geometry audit');

  const extra = await page.evaluate(() => {
    const at = (day, hour, minute) => new Date(2026, 8, day, hour, minute).getTime();
    const tick = (state, now) => NNIdle.reduce(state, { type: 'tick', now });
    const start = NNIdle.initial({ now: at(29, 21, 30), offAfter: 1 });
    const before = tick(start, at(29, 21, 59));
    const entry = tick(before, at(29, 22, 0));
    const midnight = tick(entry, at(30, 0, 0));
    const end = tick(midnight, at(30, 6, 30));
    const back = tick(end, at(30, 6, 0));
    const day = NNIdle.initial({ now: at(30, 12, 0), settings: { night: { start: 780, end: 900 } } });
    const dayStart = tick(day, at(30, 13, 0));
    const dayEnd = tick(dayStart, at(30, 15, 0));
    const empty = NNIdle.reduce(dayStart, { type: 'settings', change: { night: { end: 780 } } });
    const alarms = NNIdle.summarizeAlarms([
      { active: true, level: 'warning', unacked: false },
      { active: true, level: 'critical', unacked: false },
      { active: false, level: 'warning', unacked: true },
    ]);
    const warningBlock = NNIdle.summarizeAlarms([{ active: true, level: 'warning', unacked: true }]);
    return { phases: [start, before, entry, midnight, end, back, dayStart, dayEnd, empty].map((s) => s.phase), alarms, warningBlock };
  });
  equal(extra.phases, ['active', 'idle', 'night', 'off', 'idle', 'active', 'night', 'idle', 'idle'], 'schedule boundaries and backward clock');
  equal(extra.alarms, { count: 2, highest: 'critical', blocking: false }, 'highest active level wins');
  equal(extra.warningBlock, { count: 1, highest: 'warning', blocking: true }, 'active unacknowledged warning also blocks idle');
  equal(errors, [], 'browser errors');
  console.log(`ok   patterns: idle, ${checks} checks, 0 failed`);
} finally {
  await browser.close();
}
