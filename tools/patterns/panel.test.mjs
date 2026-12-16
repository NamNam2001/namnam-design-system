#!/usr/bin/env node
/**
 * NamNam screen test: the composed panel (design/screens/panel.html). Drives every screen and screen state of the
 * Home and Alarms specs, the Area, Devices and Settings screens, and checks what the panel shows, with the geometry
 * audit on each screen.
 *
 *   npm run test:patterns
 *
 * Uses playwright-core with an installed Chrome (no browser download). Override the channel with
 * NN_BROWSER_CHANNEL (e.g. msedge, chromium).
 */
import { join, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const PAGE = join(ROOT, 'design', 'screens', 'panel.html');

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
const page = await browser.newPage({ viewport: { width: 1400, height: 1000 } });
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

const URL_EN = `${pathToFileURL(PAGE).href}?theme=dark&platform=embedded-7in&locale=en`;
await page.goto(URL_EN, { waitUntil: 'load', timeout: 180000 });
await page.evaluate(() => { sessionStorage.clear(); localStorage.removeItem('ds.theme'); });
await page.reload({ waitUntil: 'load', timeout: 180000 });
await page.evaluate(() => Promise.race([document.fonts.ready, new Promise((r) => setTimeout(r, 3000))]));

const sim = (name) => page.locator('#sim').getByRole('button', { name, exact: true }).click();
const simChoice = (group, name) => page.locator('#sim').getByRole('radiogroup', { name: group }).getByRole('radio', { name, exact: true }).click();
const rail = (id) => page.locator(`#rail-slot .nn-nav-rail__item[data-id="${id}"]`).click();
async function acknowledge() {
  checks += 1;
  const action = page.locator('#overlay .nn-dialog button');
  if (!(await action.count())) { failures.push(`${scenario}: no dialog to acknowledge`); return; }
  await action.click();
  await page.waitForTimeout(50);
}
const screen = () => page.evaluate(() => {
  const visible = [...document.querySelectorAll('#frame [data-view]')].filter((v) => !v.hidden).map((v) => v.dataset.view).join(',');
  const cards = (sel) => [...document.querySelectorAll(sel)].map((c) => ({
    title: c.querySelector('.nn-device-card__title')?.textContent ?? '',
    value: c.querySelector('.nn-device-card__value')?.textContent ?? '',
    status: c.dataset.status ?? '',
    text: c.querySelector('.nn-device-card__status')?.textContent ?? '',
    busy: c.getAttribute('aria-busy') === 'true',
    toggle: c.querySelector('[role="switch"]')?.getAttribute('aria-checked') ?? null,
    disabled: c.querySelector('[role="switch"]')?.disabled ?? null,
  }));
  const rows = (sel) => [...document.querySelectorAll(sel)].map((r) => ({
    title: r.querySelector('.nn-list-item__title')?.textContent ?? '',
    subtitle: r.querySelector('.nn-list-item__subtitle')?.textContent ?? '',
    status: r.dataset.status ?? '',
    interactive: r.classList.contains('nn-list-item--interactive'),
  }));
  return {
    visible,
    current: document.querySelector('#rail-slot [aria-current="page"]')?.dataset.id ?? null,
    home: cards('#frame [data-view="home"] .nn-device-card'),
    homeSkeletons: document.querySelectorAll('#frame [data-view="home"] .loading-card').length,
    homeEmpty: document.querySelector('#frame [data-view="home"] .nn-empty-state .nn-empty-state__title')?.textContent ?? null,
    homeError: document.querySelector('#frame [data-view="home"] .nn-empty-state')?.dataset.status ?? null,
    area: cards('#frame [data-view="area"] .nn-device-card'),
    areaTitle: document.querySelector('#frame [data-view="area"] .view__title')?.textContent ?? null,
    areaDot: document.querySelector('#frame [data-view="area"] .nn-status-dot__label')?.textContent ?? null,
    active: rows('#active-alarms .nn-list-item'),
    history: rows('#history .nn-list-item').length,
    devices: rows('#frame [data-view="devices"] .nn-list-item'),
    banner: document.querySelector('#banner-slot .nn-banner__title')?.textContent ?? null,
    theme: document.documentElement.dataset.theme,
    version: [...document.querySelectorAll('#frame [data-view="settings"] .nn-list-item')].map((r) => r.querySelector('.nn-list-item__title')?.textContent + '|' + r.querySelector('.nn-list-item__trailing')?.textContent).find((t) => t.startsWith('Version|')) ?? null,
    progress: document.querySelector('#frame [data-view="settings"] .nn-progress')?.dataset.status ?? (document.querySelector('#frame [data-view="settings"] .nn-progress') ? 'running' : null),
    audit: DS.audit().map((f) => `${f.rule}: ${f.el} ${f.detail}`),
  };
});

// ---------------------------------------------------------------- Home: normal
scenario = 'home';
let s = await screen();
expect('opens on home', `${s.visible}|${s.current}`, 'home|home');
expect('six areas', s.home.length, 6);
expect('installer order when all normal', s.home.map((c) => c.title).join(','), 'Server room,Meeting room A,Air handling unit 2,Lobby,Office floor 3,Warehouse');
expect('all normal', s.home.every((c) => c.status === 'ok' && c.text === 'Normal'), true);
expect('audit', s.audit.join('; '), '');

// ---------------------------------------------------------------- Home: alarms move areas up on the next visit only
scenario = 'home sort';
await sim('Raise humidity');
await sim('Raise filter');
s = await screen();
expect('status in place', s.home[1].text, '1 warning');
expect('no move under the finger', s.home[0].title, 'Server room');
expect('reading follows the alarm', s.home[1].value, '72%');
await rail('alarms');
await rail('home');
s = await screen();
expect('warnings first on the next visit', s.home.map((c) => c.title).slice(0, 2).join(','), 'Meeting room A,Air handling unit 2');
await sim('Raise temperature (critical)');
await acknowledge();
await rail('devices');
await rail('home');
s = await screen();
expect('critical first', `${s.home[0].title}|${s.home[0].status}|${s.home[0].text}`, 'Server room|critical|1 critical alarm');
expect('audit with a banner', s.audit.join('; '), '');

// ---------------------------------------------------------------- Alarms
scenario = 'alarms';
await page.locator('#bar-slot [data-id="alarms"]').click();
s = await screen();
expect('the count opens alarms', `${s.visible}|${s.current}`, 'alarms|alarms');
expect('no banner on alarms', await page.locator('#banner-slot').isVisible(), false);
expect('critical first, then the newest', s.active.map((r) => r.title).join(' / '), 'High temperature · Server room / Filter clogged · Air handling unit 2 / High humidity · Meeting room A');
expect('acknowledged words', s.active[0].subtitle, /^Critical · Acknowledged \d\d:\d\d$/);
expect('warning words', s.active[1].subtitle, 'Warning');
expect('icon status', s.active.map((r) => r.status).join(','), 'critical,warning,warning');
expect('history below', s.history > 0, true);
expect('audit', s.audit.join('; '), '');
await sim('Clear humidity');
s = await screen();
expect('a cleared warning leaves the list', s.active.length, 2);
await page.locator('#active-alarms .nn-list-item').nth(1).click();
s = await screen();
expect('a row opens its area', `${s.visible}|${s.areaTitle}`, 'area|Air handling unit 2');
expect('the rail keeps home for an area', s.current, 'home');
expect('the device in alarm', s.area.find((c) => c.title === 'Filter')?.text, 'Needs cleaning');

// ---------------------------------------------------------------- Area: commands (§6.2)
scenario = 'area commands';
await rail('home');
await page.locator('#frame [data-view="home"] .nn-device-card', { hasText: 'Warehouse' }).click();
s = await screen();
expect('warehouse area', `${s.visible}|${s.areaTitle}|${s.areaDot}`, 'area|Warehouse|Normal');
const fan = () => page.locator('#frame [data-view="area"] .nn-device-card', { hasText: 'Exhaust fan' }).getByRole('switch');
await fan().click();
s = await screen();
expect('pending', s.area[1].busy, true);
await page.waitForTimeout(1100);
s = await screen();
expect('ack: on', `${s.area[1].toggle}|${s.area[1].text}`, 'true|Running');
await simChoice('outcome', 'Error');
await fan().click();
await page.waitForTimeout(1100);
s = await screen();
expect('error: reverted', `${s.area[1].toggle}|${s.area[1].text}`, 'true|Command rejected · kept previous state');
await simChoice('outcome', 'Timeout');
await fan().click();
await page.waitForTimeout(2900);
s = await screen();
expect('timeout: reverted', `${s.area[1].toggle}|${s.area[1].text}`, 'true|Device not responding · kept previous state');
await simChoice('outcome', 'Ack');
expect('audit', s.audit.join('; '), '');

// ---------------------------------------------------------------- offline: locked controls, last values kept
scenario = 'offline';
await fan().click();
expect('command pending before link loss', (await screen()).area[1].busy, true);
await sim('Link down');
await sim('+30 s');
s = await screen();
expect('controls locked', s.area[1].disabled, true);
expect('disconnect rolls back to reported power', `${s.area[1].toggle}|${s.area[1].busy}`, 'true|false');
expect('says why', s.area[0].text, /^Offline since \d\d:\d\d$/);
expect('area dot', s.areaDot, /^Offline since/);
expect('rail still works', await page.locator('#rail-slot .nn-nav-rail__item[data-id="devices"]').isDisabled(), false);
await rail('devices');
s = await screen();
expect('devices offline', s.devices.every((r) => r.status === 'offline'), true);
await rail('home');
s = await screen();
expect('home cards offline', s.home.every((c) => c.status === 'offline'), true);
expect('the acknowledged critical keeps the banner', s.banner, 'High temperature · Server room');
await rail('alarms');
s = await screen();
const own = s.active.find((r) => r.title.startsWith('Panel offline'));
expect('the panel warning is in the list', !!own, true);
expect('it has no area to open', own && own.interactive, false);
await rail('home');
await sim('Link up');
s = await screen();
expect('back online', s.home.some((c) => c.status === 'offline'), false);

// ---------------------------------------------------------------- Home screen states
scenario = 'home states';
await simChoice('home', 'Loading');
s = await screen();
expect('loading placeholders', s.homeSkeletons, 6);
expect('audit loading', s.audit.join('; '), '');
await simChoice('home', 'Empty');
s = await screen();
expect('empty', s.homeEmpty, 'No areas yet');
await simChoice('home', 'Error');
s = await screen();
expect('error', s.homeError, 'error');
expect('audit error', s.audit.join('; '), '');
await page.locator('#frame [data-view="home"] .nn-empty-state button').click();
s = await screen();
expect('try again loads', s.homeSkeletons, 6);
await page.waitForTimeout(1400);
s = await screen();
expect('then loaded', s.home.length, 6);

// ---------------------------------------------------------------- idle: back to Home after 5 minutes
scenario = 'idle';
await rail('settings');
await sim('+5 min');
s = await screen();
expect('home after 5 min without a touch', s.visible, 'home');

// ---------------------------------------------------------------- Settings
scenario = 'settings';
await rail('settings');
s = await screen();
expect('settings', s.visible, 'settings');
expect('audit', s.audit.join('; '), '');
await page.locator('#frame [data-view="settings"] .nn-segmented__option', { hasText: 'Light' }).click();
s = await screen();
expect('the theme switch is real', s.theme, 'light');
await simChoice('outcome', 'Error');
await page.locator('#frame [data-view="settings"] button', { hasText: 'Install' }).click();
await page.waitForTimeout(800);
s = await screen();
expect('update fails', s.progress, 'error');
await simChoice('outcome', 'Ack');
await page.locator('#frame [data-view="settings"] button', { hasText: 'Try again' }).click();
await page.waitForTimeout(1600);
s = await screen();
expect('update installs', `${s.progress}|${s.version}`, 'null|Version|1.3.0');
await page.locator('#frame [data-view="settings"] .nn-segmented__option', { hasText: 'Dark' }).click();

// ---------------------------------------------------------------- Vietnamese: the state survives the reload
scenario = 'vietnamese';
await Promise.all([page.waitForNavigation({ waitUntil: 'load', timeout: 180000 }), page.locator('#frame [data-view="settings"] .nn-segmented__option').nth(3).click()]);
s = await screen();
const lang = await page.evaluate(() => document.documentElement.lang);
expect('page language', lang, 'vi');
expect('still on settings', s.visible, 'settings');
expect('audit in Vietnamese', s.audit.join('; '), '');
await rail('alarms');
s = await screen();
expect('audit alarms in Vietnamese', s.audit.join('; '), '');
await page.evaluate(() => { sessionStorage.clear(); localStorage.setItem('ds.locale', 'en'); localStorage.removeItem('ds.theme'); });

await browser.close();
for (const e of pageErrors) failures.push(`page error: ${e}`);
for (const f of failures) console.log(`     ${f}`);
console.log(`${failures.length ? 'FAIL' : 'ok  '} patterns: panel screens, ${checks} checks, ${failures.length} failed`);
process.exit(failures.length ? 1 : 0);
