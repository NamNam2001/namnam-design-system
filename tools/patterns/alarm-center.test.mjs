#!/usr/bin/env node
/**
 * NamNam pattern test: the AlarmCenter specimen (RFC 003). Drives every branch of the alarm statechart through the
 * specimen's simulation buttons and checks what the screen shows: dialog, banner, buzzer, toast, history, cards
 * (PLAYBOOK §16.12 step 6). Also runs the geometry audit in the states it reaches.
 *
 *   npm run test:patterns
 *
 * Uses playwright-core with an installed Chrome (no browser download). Override the channel with
 * NN_BROWSER_CHANNEL (e.g. msedge, chromium).
 */
import { join, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const PAGE = join(ROOT, 'design', 'specimen', 'alarm-center.html');

let chromium;
try {
  ({ chromium } = await import('playwright-core'));
} catch {
  console.error('ERR  playwright-core is not installed. Run "npm install" first.');
  process.exit(1);
}
const channel = process.env.NN_BROWSER_CHANNEL || 'chrome';
let browser;
try {
  browser = await chromium.launch({ channel });
} catch (err) {
  console.error(`ERR  cannot launch "${channel}": ${err.message.split('\n')[0]}`);
  process.exit(1);
}
const page = await browser.newPage({ viewport: { width: 1400, height: 900 } });
const pageErrors = [];
page.on('pageerror', (err) => pageErrors.push(err.message));

const failures = [];
let checks = 0;
let scenario = '';
function expect(what, actual, wanted) {
  checks += 1;
  const ok = wanted instanceof RegExp ? wanted.test(String(actual)) : actual === wanted;
  if (!ok) failures.push(`${scenario}: ${what} is ${JSON.stringify(actual)}, expected ${wanted instanceof RegExp ? wanted : JSON.stringify(wanted)}`);
}

// The first load fetches the icon font from the CDN: a slow network must not fail the test.
await page.goto(`${pathToFileURL(PAGE).href}?theme=dark&platform=embedded-7in&locale=en`, { waitUntil: 'load', timeout: 180000 });
await page.evaluate(() => Promise.race([document.fonts.ready, new Promise((r) => setTimeout(r, 3000))]));

const press = (name) => page.getByRole('button', { name, exact: true }).click();
async function acknowledge() {
  const action = page.locator('#overlay .nn-dialog button'); // its only action, in any language
  checks += 1;
  if (!(await action.count())) { failures.push(`${scenario}: no dialog to acknowledge`); return; }
  await action.click();
  await page.waitForTimeout(50); // the dialog's close event comes as a task
}
const screen = () => page.evaluate(() => {
  const text = (sel) => document.querySelector(sel)?.textContent ?? null;
  const readout = (key) => document.querySelector(`[data-readout="${key}"]`)?.textContent ?? null;
  return {
    dialog: text('#overlay .nn-dialog__title'),
    dialogMeta: text('#overlay .nn-dialog__meta'),
    overlayHidden: document.getElementById('overlay').hidden,
    banner: text('#banner-slot .nn-banner__title'),
    bannerMeta: text('#banner-slot .nn-banner__meta'),
    action: text('#banner-slot .nn-banner__action'),
    buzzer: readout('Buzzer'),
    count: readout('Alarms in the list'),
    toast: text('#toasts .nn-toast__text'),
    history: [...document.querySelectorAll('#history .nn-list-item__subtitle')].map((n) => n.textContent),
    serverRoom: [...document.querySelectorAll('#frame .nn-device-card')].find((c) => /Server room/.test(c.textContent))?.querySelector('.nn-device-card__value')?.textContent ?? null,
    audit: DS.audit().map((f) => `${f.rule}: ${f.el} ${f.detail}`),
  };
});

// ---------------------------------------------------------------- opening state
scenario = 'opening';
let s = await screen();
expect('dialog', s.dialog, 'High temperature');
expect('banner', s.banner, 'High humidity · Meeting room A');
expect('banner action', s.action, '2 alarms');
expect('buzzer', s.buzzer, 'on');
expect('audit', s.audit.join('; '), '');

// ---------------------------------------------------------------- critical: raise, acknowledge, clear
scenario = 'critical lifecycle';
await press('Reset');
s = await screen();
expect('dialog after reset', s.dialog, null);
expect('overlay hidden after reset', s.overlayHidden, true);
expect('history after reset', s.history.length, 0);
await press('Raise temperature');
s = await screen();
expect('dialog', s.dialog, 'High temperature');
expect('dialog meta', s.dialogMeta, '14:30 · Server room');
expect('overlay hidden', s.overlayHidden, false);
expect('banner while it waits', s.banner, null);
expect('buzzer', s.buzzer, 'on');
expect('card value', s.serverRoom, /41/);
expect('history', s.history.join(' | '), 'Critical · Raised');
await acknowledge();
s = await screen();
expect('dialog after acknowledge', s.dialog, null);
expect('overlay hidden after acknowledge', s.overlayHidden, true);
expect('banner after acknowledge', s.banner, 'High temperature · Server room');
expect('banner meta', s.bannerMeta, 'Acknowledged 14:31');
expect('banner action, one alarm', s.action, 'View');
expect('buzzer after acknowledge', s.buzzer, 'off');
await press('Clear temperature');
s = await screen();
expect('banner after clear', s.banner, null);
expect('alarms after clear', s.count, '0');
expect('history order', s.history.join(' | '), 'Critical · Back to normal | Critical · Acknowledged | Critical · Raised');

// ---------------------------------------------------------------- latching: clears before anyone acknowledged it
scenario = 'latching';
await press('Reset');
await press('Raise temperature');
await press('Clear temperature');
s = await screen();
expect('dialog still up', s.dialog, 'High temperature');
expect('dialog says it cleared', s.dialogMeta, /Back to normal at 14:31/);
expect('buzzer', s.buzzer, 'on');
expect('card back to normal', s.serverRoom, /24/);
await acknowledge();
s = await screen();
expect('dialog after acknowledge', s.dialog, null);
expect('banner after acknowledge', s.banner, null);
expect('alarms after acknowledge', s.count, '0');
expect('buzzer after acknowledge', s.buzzer, 'off');

// ---------------------------------------------------------------- two critical alarms: first out, one at a time
scenario = 'queue';
await press('Reset');
await press('Raise temperature');
await press('Raise leak');
s = await screen();
expect('dialog shows the oldest', s.dialog, 'High temperature');
expect('dialog meta counts the queue', s.dialogMeta, /1 of 2$/);
expect('one dialog on screen', await page.locator('#overlay .nn-dialog').count(), 1);
await acknowledge();
s = await screen();
expect('next dialog', s.dialog, 'Water leak');
expect('next dialog meta, last one', s.dialogMeta, /^[^·]+ · Plant room$/);
expect('banner: the acknowledged one', s.banner, 'High temperature · Server room');
expect('banner action', s.action, '2 alarms');
await acknowledge();
s = await screen();
expect('dialog after both', s.dialog, null);
expect('banner: the newest critical', s.banner, 'Water leak · Plant room');
expect('audit', s.audit.join('; '), '');

// ---------------------------------------------------------------- warnings, and a critical one above them
scenario = 'warnings';
await press('Reset');
await press('Raise humidity');
await press('Raise filter');
s = await screen();
expect('no dialog for warnings', s.dialog, null);
expect('buzzer silent for warnings', s.buzzer, 'off');
expect('banner: the newest warning', s.banner, 'Filter needs cleaning · Air handling unit 2');
expect('banner meta: its time', s.bannerMeta, '14:31');
expect('banner action', s.action, '2 alarms');
await press('Clear filter');
s = await screen();
expect('banner after clear', s.banner, 'High humidity · Meeting room A');
expect('banner action, one alarm', s.action, 'View');
await press('Raise temperature');
await acknowledge();
s = await screen();
expect('banner: critical before warning', s.banner, 'High temperature · Server room');
expect('banner action', s.action, '2 alarms');

// ---------------------------------------------------------------- the same condition twice is one alarm
scenario = 're-raise';
await press('Reset');
await press('Raise humidity');
await press('Raise humidity');
s = await screen();
expect('alarms', s.count, '1');
expect('history', s.history.length, 1);

// ---------------------------------------------------------------- info: a toast, but never over a dialog
scenario = 'info';
await press('Reset');
await press('Info event');
s = await screen();
expect('toast', s.toast, 'Exhaust fan turned off by schedule');
expect('history', s.history.join(' | '), 'Info');
expect('audit with a toast', s.audit.join('; '), '');
await press('Raise temperature');
s = await screen();
expect('toast goes when a dialog comes', s.toast, null);
await press('Info event');
s = await screen();
expect('no toast over a dialog', s.toast, null);
expect('the event is in the history', s.history[0], 'Info');
await acknowledge();
await press('Info event');
await page.waitForTimeout(3600); // toast.duration (3 s) and its fade out
s = await screen();
expect('toast gone after its dwell time', s.toast, null);

// ---------------------------------------------------------------- a language switch keeps the state
scenario = 'locale switch';
await press('Reset');
await press('Raise temperature');
await press('Raise humidity');
await page.getByRole('radio', { name: 'Light', exact: true }).click(); // a theme switch re-renders in place
s = await screen();
expect('dialog after a theme switch', s.dialog, 'High temperature');
expect('alarms after a theme switch', s.count, '2');
// The language switch reloads the page: the simulated alarms come back from the tab's session storage.
await Promise.all([page.waitForNavigation({ waitUntil: 'load', timeout: 180000 }), page.getByRole('radio', { name: 'VI', exact: true }).click()]);
s = await screen();
// The words are checked against the page's own catalog: this file stays English (lint: english).
const vi = await page.evaluate(() => ({ lang: document.documentElement.lang, line: `${NN.t('level.warning')} · ${NN.t('event.raised')}` }));
expect('page language', vi.lang, 'vi');
expect('dialog still up, translated', s.dialog !== null && s.dialog !== 'High temperature', true);
expect('banner still up, translated', s.banner !== null && s.banner !== 'High humidity · Meeting room A', true);
expect('history line from the catalog', s.history[0], vi.line);
expect('alarms kept', s.count, '2');
expect('history kept', s.history.length, 2);
expect('audit in Vietnamese', s.audit.join('; '), '');

await browser.close();
for (const e of pageErrors) failures.push(`page error: ${e}`);
for (const f of failures) console.log(`     ${f}`);
console.log(`${failures.length ? 'FAIL' : 'ok  '} patterns: alarm-center, ${checks} checks, ${failures.length} failed`);
process.exit(failures.length ? 1 : 0);
