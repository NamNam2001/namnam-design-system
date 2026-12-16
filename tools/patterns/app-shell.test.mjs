#!/usr/bin/env node
/**
 * NamNam pattern test: the AppShell specimen (RFC 005). Drives every branch of the ConnectionState statechart on the
 * specimen's fake clock, with alarms on top, and checks what the screen shows: the status bar, the banner, the
 * cards, the locked controls, the history (PLAYBOOK §16.12 step 6). Also runs the geometry audit in each phase.
 *
 *   npm run test:patterns
 *
 * Uses playwright-core with an installed Chrome (no browser download). Override the channel with
 * NN_BROWSER_CHANNEL (e.g. msedge, chromium).
 */
import { join, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const PAGE = join(ROOT, 'design', 'specimen', 'app-shell.html');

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

const press = (name) => page.locator('#sim').getByRole('button', { name, exact: true }).click();
async function acknowledge() {
  const action = page.locator('#overlay .nn-dialog button');
  checks += 1;
  if (!(await action.count())) { failures.push(`${scenario}: no dialog to acknowledge`); return; }
  await action.click();
  await page.waitForTimeout(50); // the dialog's close event comes as a task
}
const screen = () => page.evaluate(() => {
  const text = (sel) => document.querySelector(sel)?.textContent ?? null;
  const readout = (key) => document.querySelector(`[data-readout="${key}"]`)?.textContent ?? null;
  const conn = document.querySelector('#bar-slot [data-id="connection"]');
  const alarms = document.querySelector('#bar-slot [data-id="alarms"]');
  const cards = [...document.querySelectorAll('#frame .nn-device-card')];
  return {
    phase: readout('Connection'),
    locked: readout('Controls locked'),
    connIcon: conn?.querySelector('.nn-status-bar__icon')?.textContent ?? null,
    connLabel: conn?.querySelector('.nn-status-bar__label')?.textContent ?? null,
    connName: conn?.getAttribute('aria-label') ?? null,
    connStatus: conn?.dataset.status ?? null,
    alarmTag: alarms?.tagName ?? null,
    alarmLabel: alarms?.querySelector('.nn-status-bar__label')?.textContent ?? null,
    alarmIcon: alarms?.querySelector('.nn-status-bar__icon')?.textContent ?? null,
    alarmName: alarms?.getAttribute('aria-label') ?? null,
    banner: text('#banner-slot .nn-banner__title'),
    dialog: text('#overlay .nn-dialog__title'),
    cardStatus: cards.map((c) => c.querySelector('.nn-device-card__status')?.textContent ?? ''),
    cardValue: cards.map((c) => c.querySelector('.nn-device-card__value')?.textContent ?? ''),
    fanDisabled: cards[2]?.querySelector('[role="switch"]')?.disabled ?? null,
    fanChecked: cards[2]?.querySelector('[role="switch"]')?.getAttribute('aria-checked') ?? null,
    history: [...document.querySelectorAll('#history .nn-list-item__subtitle')].map((n) => n.textContent),
    audit: DS.audit().map((f) => `${f.rule}: ${f.el} ${f.detail}`),
  };
});

// ---------------------------------------------------------------- opening: online, nothing to say
scenario = 'opening';
let s = await screen();
expect('phase', s.phase, 'online');
expect('connection: an icon alone', `${s.connIcon}|${s.connLabel}`, 'wifi|null');
expect('connection name for a screen reader', s.connName, 'Connected');
expect('no alarm count', s.alarmTag, null);
expect('fan enabled', s.fanDisabled, false);
expect('audit', s.audit.join('; '), '');

// ---------------------------------------------------------------- a blip shows nothing
scenario = 'blip';
await press('Link down');
await press('+1 s');
s = await screen();
expect('phase', s.phase, 'lost');
expect('status bar unchanged', `${s.connIcon}|${s.connLabel}`, 'wifi|null');
expect('controls not locked', s.locked, 'no');
expect('fan enabled', s.fanDisabled, false);
await press('Link up');
s = await screen();
expect('phase after link up', s.phase, 'online');
expect('history untouched', s.history.length, 0);

// ---------------------------------------------------------------- reconnecting: words, controls locked
scenario = 'reconnecting';
await press('Link down');
await press('+5 s');
s = await screen();
expect('phase', s.phase, 'reconnecting');
expect('status bar', `${s.connIcon}|${s.connLabel}|${s.connStatus}`, 'wifi_find|Reconnecting…|null');
expect('controls locked', s.locked, 'yes');
expect('fan disabled', s.fanDisabled, true);
expect('cards say why', s.cardStatus.join(' | '), 'Reconnecting… | Reconnecting… | Reconnecting…');
expect('last values kept', s.cardValue.slice(0, 2).join(' | '), /^24°C \| 55%$/);
expect('no banner yet', s.banner, null);
expect('audit', s.audit.join('; '), '');

// ---------------------------------------------------------------- offline: warning icon, the panel's own warning
scenario = 'offline';
await press('+30 s');
s = await screen();
expect('phase', s.phase, 'offline');
expect('status bar', `${s.connIcon}|${s.connLabel}|${s.connStatus}`, 'wifi_off|Offline|warning');
expect('banner', s.banner, 'Panel offline: controls are locked · Network');
expect('alarm count', `${s.alarmTag}|${s.alarmIcon}|${s.alarmLabel}`, 'BUTTON|warning|1');
expect('alarm count name', s.alarmName, '1 alarms, warning');
expect('cards: offline since the drop', s.cardStatus[0], 'Offline since 14:30');
expect('history', s.history.join(' | '), 'Warning · Raised');
expect('no dialog for a warning', s.dialog, null);
expect('audit', s.audit.join('; '), '');

// ---------------------------------------------------------------- back online: the warning clears
scenario = 'back online';
await press('Link up');
s = await screen();
expect('phase', s.phase, 'online');
expect('status bar', `${s.connIcon}|${s.connLabel}`, 'wifi|null');
expect('banner gone', s.banner, null);
expect('alarm count gone', s.alarmTag, null);
expect('controls unlocked', s.fanDisabled, false);
expect('cards back', s.cardStatus[0], 'Normal');
expect('history', s.history.join(' | '), 'Warning · Back to normal | Warning · Raised');

// ---------------------------------------------------------------- the times count from the first drop
scenario = 'repeated drops';
await press('Reset');
await press('Link down');
await press('+5 s');
await press('Link down'); // dropped again while reconnecting: no restart of the 30 s
await press('+5 s');
await press('+5 s');
await press('+5 s');
await press('+5 s');
await press('+5 s');
s = await screen();
expect('offline 30 s after the first drop', s.phase, 'offline');

// ---------------------------------------------------------------- alarms in the count: the most severe level
scenario = 'alarm count';
await press('Reset');
await press('Raise temperature');
s = await screen();
expect('dialog', s.dialog, 'High temperature');
expect('count while the dialog waits', `${s.alarmIcon}|${s.alarmLabel}`, 'error|1');
await acknowledge();
await press('Raise humidity');
s = await screen();
expect('count', `${s.alarmIcon}|${s.alarmLabel}`, 'error|2');
expect('count name', s.alarmName, '2 alarms, critical');
expect('banner: the critical one', s.banner, 'High temperature · Server room');
await press('Clear temperature');
s = await screen();
expect('count after clear', `${s.alarmIcon}|${s.alarmLabel}`, 'warning|1');

// ---------------------------------------------------------------- a tap while the link is down: §6.2 timeout
scenario = 'command while lost';
await press('Reset');
await press('Link down');
await page.locator('#frame').getByRole('switch').click();
s = await screen();
expect('fan pending', s.cardStatus[2], 'Turning off…');
await page.waitForTimeout(3200); // the simulated command's timeout
s = await screen();
expect('fan reverted', s.fanChecked, 'true');
expect('fan says why', s.cardStatus[2], /not responding/i);
await press('Link up');

// ---------------------------------------------------------------- the nav rail (RFC 010)
scenario = 'nav rail';
await press('Reset');
const rail = () => page.evaluate(() => {
  const item = document.querySelector('#rail-slot .nn-nav-rail__item[data-id="alarms"]');
  const badge = item?.querySelector('.nn-badge');
  const visible = [...document.querySelectorAll('#frame [data-view]')].filter((v) => !v.hidden).map((v) => v.dataset.view);
  return {
    items: document.querySelectorAll('#rail-slot .nn-nav-rail__item').length,
    current: document.querySelector('#rail-slot [aria-current="page"]')?.dataset.id ?? null,
    badge: badge?.textContent ?? null,
    critical: badge?.classList.contains('nn-badge--critical') ?? null,
    name: item?.getAttribute('aria-label') ?? null,
    disabled: item?.disabled ?? null,
    visible: visible.join(','),
    alarmRows: document.querySelectorAll('#alarm-list .nn-list-item').length,
    alarmEmpty: !!document.querySelector('#alarm-list .nn-empty-state'),
    screen: document.querySelector('[data-readout="Screen"]')?.textContent ?? null,
    audit: DS.audit().map((f) => `${f.rule}: ${f.el} ${f.detail}`),
  };
});
const tapRail = (id) => page.locator(`#rail-slot .nn-nav-rail__item[data-id="${id}"]`).click();
let n = await rail();
expect('four destinations', n.items, 4);
expect('home is current', n.current, 'home');
expect('only home shows', n.visible, 'home');
expect('no badge without alarms', n.badge, null);
expect('audit', n.audit.join('; '), '');
await press('Raise humidity');
n = await rail();
expect('badge: one warning', `${n.badge}|${n.critical}`, '1|false');
expect('item name carries the count', n.name, 'Alarms, 1 alarms, warning');
await press('Raise temperature');
await acknowledge();
n = await rail();
expect('badge: critical tone', `${n.badge}|${n.critical}`, '2|true');
await tapRail('alarms');
n = await rail();
expect('alarms is current', n.current, 'alarms');
expect('only alarms shows', n.visible, 'alarms');
expect('readout', n.screen, 'alarms');
expect('the active alarms listed', n.alarmRows, 2);
expect('audit on the alarms screen', n.audit.join('; '), '');
await tapRail('home');
n = await rail();
expect('back home', `${n.current}|${n.visible}`, 'home|home');
// Navigation is local: it stays usable while the controls are locked.
await press('Link down');
await press('+30 s');
n = await rail();
expect('rail enabled offline', n.disabled, false);
expect('the panel warning counts too', n.badge, '3');
await page.locator('#bar-slot [data-id="alarms"]').click();
n = await rail();
expect('the status bar count opens alarms', `${n.current}|${n.visible}`, 'alarms|alarms');
await tapRail('settings');
n = await rail();
expect('settings placeholder', n.visible, 'settings');
expect('audit on a placeholder', n.audit.join('; '), '');
await press('Link up');
await press('Clear temperature');
await press('Clear humidity');
await tapRail('alarms');
n = await rail();
expect('no alarms: empty state', `${n.alarmRows}|${n.alarmEmpty}`, '0|true');
expect('badge gone', n.badge, null);
await press('Reset');
n = await rail();
expect('reset goes home', `${n.current}|${n.visible}`, 'home|home');

// ---------------------------------------------------------------- a language switch keeps the state
scenario = 'locale switch';
await press('Reset');
await press('Link down');
await press('+30 s');
await Promise.all([page.waitForNavigation({ waitUntil: 'load', timeout: 180000 }), page.getByRole('radio', { name: 'VI', exact: true }).click()]);
s = await screen();
// The words are checked against the page's own catalog: this file stays English (lint: english).
const vi = await page.evaluate(() => ({ lang: document.documentElement.lang, offline: NN.t('connection.offline'), title: NN.t('connection.alarmTitle') }));
expect('page language', vi.lang, 'vi');
expect('still offline', s.phase, 'offline');
expect('status bar words from the catalog', s.connLabel, vi.offline);
expect('banner from the catalog', s.banner.startsWith(vi.title), true);
expect('audit in Vietnamese', s.audit.join('; '), '');

await browser.close();
for (const e of pageErrors) failures.push(`page error: ${e}`);
for (const f of failures) console.log(`     ${f}`);
console.log(`${failures.length ? 'FAIL' : 'ok  '} patterns: app-shell, ${checks} checks, ${failures.length} failed`);
process.exit(failures.length ? 1 : 0);
