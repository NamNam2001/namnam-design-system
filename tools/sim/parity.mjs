#!/usr/bin/env node
/**
 * Web <-> LVGL parity (PLAYBOOK §15.2).
 *
 * `npm run sim` renders each widget's cases with the real LVGL code and measures them from the RGB565 frame
 * (ui-embedded/sim/out/parity-<widget>-<theme>.json, written by ui-embedded/sim/sim_parity.c). This script renders
 * the same cases with the web factories (NN.*) on the widget's specimen at embedded-7in, at the same positions,
 * takes a screenshot and compares, per part (BEM element): position, size, radius, border and focus ring; then
 * the pixel colors at the sample points the simulator chose, and text colors composited from color and opacity.
 * Web pixels go through the same RGB565 quantization as the panel first.
 *
 *   npm run test:parity        needs a previous `npm run sim` and Chrome (NN_BROWSER_CHANNEL to pick another)
 *
 * A new widget needs its cases in sim_parity.c and an adapter in WIDGETS below. Widths that depend on text, and x
 * positions that follow text, are not compared (null in the JSON): the platforms use different placeholder fonts
 * until PLAYBOOK §18 Q5.
 */
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { inflateSync } from 'node:zlib';
import { compareChatbot } from './chatbot-parity.mjs';
import { compareHome } from './home-parity.mjs';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const OUT = join(ROOT, 'ui-embedded', 'sim', 'out');
const SPECIMENS = join(ROOT, 'design', 'specimen');
const PANEL = { width: 1024, height: 600 };
const BITS = [5, 6, 5]; // RGB565
// Colors match within one RGB565 step per channel: the two blends may round to neighbouring steps (LVGL also
// blends some layers already quantized to the panel format, e.g. opa_layered). Compared as 5/6-bit codes, because
// expanded steps are 8 or 9 apart (4 or 5 for green).
const STEPS = 1;
const code = (v, bits) => v >> (8 - bits);

let chromium;
try {
  ({ chromium } = await import('playwright-core'));
} catch {
  console.error('ERR  playwright-core is not installed. Run "npm install" first.');
  process.exit(1);
}

// ---------------------------------------------------------------- PNG (8-bit RGB/RGBA, not interlaced)

function decodePng(buf) {
  let pos = 8;
  let width = 0;
  let height = 0;
  let channels = 0;
  const idat = [];
  while (pos < buf.length) {
    const length = buf.readUInt32BE(pos);
    const type = buf.toString('latin1', pos + 4, pos + 8);
    const data = buf.subarray(pos + 8, pos + 8 + length);
    if (type === 'IHDR') {
      width = data.readUInt32BE(0);
      height = data.readUInt32BE(4);
      const [depth, color, interlace] = [data[8], data[9], data[12]];
      if (depth !== 8 || interlace !== 0 || (color !== 2 && color !== 6)) throw new Error(`unsupported PNG (depth ${depth}, color type ${color})`);
      channels = color === 6 ? 4 : 3;
    } else if (type === 'IDAT') idat.push(data);
    else if (type === 'IEND') break;
    pos += 12 + length;
  }
  const raw = inflateSync(Buffer.concat(idat));
  const stride = width * channels;
  const px = Buffer.alloc(height * stride);
  for (let y = 0; y < height; y++) {
    const filter = raw[y * (stride + 1)];
    for (let i = 0; i < stride; i++) {
      const a = i >= channels ? px[y * stride + i - channels] : 0;
      const b = y > 0 ? px[(y - 1) * stride + i] : 0;
      const c = i >= channels && y > 0 ? px[(y - 1) * stride + i - channels] : 0;
      let v = raw[y * (stride + 1) + 1 + i];
      if (filter === 1) v += a;
      else if (filter === 2) v += b;
      else if (filter === 3) v += (a + b) >> 1;
      else if (filter === 4) {
        const p = a + b - c;
        const [pa, pb, pc] = [Math.abs(p - a), Math.abs(p - b), Math.abs(p - c)];
        v += pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
      }
      px[y * stride + i] = v & 0xff;
    }
  }
  return (x, y) => [0, 1, 2].map((k) => px[y * stride + x * channels + k]);
}

// ---------------------------------------------------------------- colors

const hex = (rgb) => `#${rgb.map((c) => c.toString(16).padStart(2, '0')).join('').toUpperCase()}`;
const fromHex = (s) => [1, 3, 5].map((i) => parseInt(s.slice(i, i + 2), 16));
const to565 = (rgb) => rgb.map((c, i) => {
  const v = c >> (8 - BITS[i]);
  return (v << (8 - BITS[i])) | (v >> (2 * BITS[i] - 8));
});
const blend = (fg, bg, alpha) => fg.map((c, i) => Math.round(c * alpha + bg[i] * (1 - alpha)));

/** Computed CSS color -> { rgb, alpha }. */
function parseCss(color) {
  const m = /^rgba?\(\s*([\d.]+)[,\s]+([\d.]+)[,\s]+([\d.]+)(?:[,\s/]+([\d.]+))?\s*\)$/.exec(color);
  if (!m) throw new Error(`cannot read computed color "${color}"`);
  return { rgb: [m[1], m[2], m[3]].map((v) => Math.round(Number(v))), alpha: m[4] === undefined ? 1 : Number(m[4]) };
}

// ---------------------------------------------------------------- widgets on the web

/**
 * How each widget is built on the web for a case's props, and where its parts are (BEM element selectors; null is
 * the block itself). The case lists come from the simulator (ui-embedded/sim/sim_parity.c).
 */
const WIDGETS = {
  'caro-board': {
    page: 'caro-board.html',
    create: ({ x, o, last, win, aim }) => {
      const cells = Array(225).fill(null);
      cells[x] = cells[win] = 'x';
      cells[o] = cells[last] = 'o';
      return NN.caroBoard({ cells, last, line: [win], aim });
    },
    parts: { root: '' },
  },
  'video-card': {
    page: 'video-card.html', stretch: true,
    create: ({ index }) => NN.videoCard({ title: 'Morning walk', channel: 'NamNam', duration_s: 195, live: index === 1,
      watched: index === 2 ? 40 : 0, layout: index === 3 ? 'row' : 'card' }),
    parts: { root: '', plate: '.nn-video-card__image' },
  },
  'channel-tile': {
    page: 'channel-tile.html', stretch: true,
    create: ({ index }) => NN.channelTile({ name: 'Regional', number: 3, meta: 'Morning news',
      layout: index < 2 ? 'card' : 'row', progress: index === 1 ? 40 : null, favorite: index === 1, current: index % 2 === 1 }),
    parts: { root: '', plate: '.nn-channel-tile__image' },
  },
  chips: {
    page: 'chips.html', stretch: true,
    create: ({ index }) => NN.chips({ value: index, options: [{ label: 'All', value: 0 }, { label: 'Saved', value: 1, icon: 'star' }] }),
    parts: { root: '', plate: '.nn-chips__pill' },
  },
  'media-action': {
    page: 'media-action.html',
    create: ({ index }) => NN.mediaAction(index > 1 ? { glyph: 'pause', ariaLabel: 'Pause', shape: index === 3 ? 'round-lg' : 'round' }
      : index ? { glyph: 'list', ariaLabel: 'Channels', expanded: true }
      : { glyph: 'list', label: 'Channels' }),
    parts: { root: '' },
  },
  bubble: {
    page: 'bubble.html', stretch: true,
    create: ({ index }) => NN.bubble({ speaker: ['You', 'Assistant', 'You · Incomplete'][index], text: 'Hello' }),
    parts: { root: '' },
  },
  progress: {
    page: 'progress.html', stretch: true,
    create: ({ index }) => NN.progress({ label: 'Saving', value: index === 1 ? null : 0.6, status: index === 2 ? 'error' : null }),
    parts: { root: '', track: '.nn-progress__track' },
  },
  'empty-state': {
    page: 'empty-state.html', stretch: true,
    create: ({ index }) => NN.emptyState({ title: 'Status', kind: ['empty', 'error', 'loading'][index] }),
    parts: { root: '' },
  },
  spinner: {
    page: 'progress.html',
    create: ({ index }) => {
      const node = NN.spinner({ size: ['sm', 'md', 'lg'][index] });
      node.style.animation = 'none';
      return node;
    },
    parts: { root: '' },
  },
  segmented: {
    page: 'segmented.html', stretch: true,
    create: ({ index }) => {
      const node = NN.segmented({ fill: true, value: 0, options: [
        { label: 'One', value: 0, disabled: index === 2 }, { label: 'Two', value: 1 },
      ] });
      return index === 1 ? node.setPending(1) : node;
    },
    parts: { root: '', option: '.nn-segmented__option' },
  },
  'qr-code': {
    page: 'qr-code.html', stretch: true,
    create: ({ index }) => NN.qrCode({ data: 'https://example.com/help', caption: 'Scan', state: ['ready', 'loading', 'expired'][index] }),
    parts: { root: '.nn-qr-code__plate' },
  },
  button: {
    page: 'button.html',
    create: (p, label) => window.NN.button({
      variant: p.variant, size: p.size, state: p.state,
      label: p.shape === 'icon' ? undefined : label, ariaLabel: p.shape === 'icon' ? 'Settings' : undefined,
      icon: p.shape === 'icon' ? 'settings' : 'power_settings_new',
    }),
    parts: { root: null, label: '.nn-button__label' },
  },
  toggle: {
    page: 'toggle.html',
    create: (p) => window.NN.toggle({ checked: p.checked, state: p.state, label: 'Toggle' }),
    parts: { root: null, track: '.nn-toggle__track', thumb: '.nn-toggle__thumb' },
  },
  slider: {
    page: 'slider.html',
    stretch: true,
    create: (p) => window.NN.slider({ value: p.value, normal: p.normal ? [40, 80] : undefined, state: p.state, label: 'Slider' }),
    parts: { root: null, track: '.nn-slider__track', fill: '.nn-slider__fill', range: '.nn-slider__range', thumb: '.nn-slider__thumb' },
  },
  list: {
    page: 'list-item.html',
    stretch: true,
    create: (p) => window.NN.list({ header: 'Settings', items: [
      window.NN.listItem({ icon: 'settings', title: 'Operating mode', subtitle: p.state, trailing: 'Auto', interactive: true, disabled: p.state === 'disabled', state: p.state }),
      window.NN.listItem({ icon: 'memory', title: 'Firmware', trailing: '1.4.2' }),
    ] }),
    parts: {
      root: null, header: '.nn-list__header', row: '.nn-list-item--interactive',
      leading: '.nn-list-item--interactive .nn-list-item__leading', title: '.nn-list-item--interactive .nn-list-item__title',
      subtitle: '.nn-list-item--interactive .nn-list-item__subtitle', trailing: '.nn-list-item--interactive .nn-list-item__trailing',
      info: '.nn-list-item:not(.nn-list-item--interactive)', 'info-title': '.nn-list-item:not(.nn-list-item--interactive) .nn-list-item__title',
    },
  },
  'device-card': {
    page: 'device-card.html',
    stretch: true,
    create: (p) => {
      const card = window.NN.deviceCard({
        icon: 'home', title: p.title, value: p.value ?? undefined, unit: p.unit ?? undefined, status: p.status,
        statusText: p.statusText, active: p.active, control: p.control, compact: p.compact, pending: p.pending, state: p.state,
      });
      if (p.error) card.update({ error: true });
      return card;
    },
    parts: {
      root: null, header: '.nn-device-card__header', icon: '.nn-device-card__icon', control: '.nn-device-card__control',
      chevron: '.nn-device-card__chevron', title: '.nn-device-card__title', value: '.nn-device-card__value',
      unit: '.nn-device-card__unit', status: '.nn-device-card__status',
    },
  },
  setpoint: {
    page: 'slider.html',
    stretch: true,
    create: (p) => {
      const sp = window.NN.setpoint({ label: 'Setpoint', value: p.value, min: 16, max: 30, step: 0.5, decimals: 1, unit: '°C', state: p.state });
      sp.setMeta(p.meta);
      return sp;
    },
    parts: {
      root: null, label: '.nn-setpoint__label', row: '.nn-setpoint__row', dec: '.nn-setpoint__row > :first-child',
      value: '.nn-setpoint__value', unit: '.nn-setpoint__unit', inc: '.nn-setpoint__row > :last-child', meta: '.nn-setpoint__meta',
    },
  },
  badge: {
    page: 'badge.html',
    create: (p) => window.NN.badge({ tone: p.tone, count: p.text ? undefined : p.count, text: p.text }),
    parts: { root: null },
  },
  'status-dot': {
    page: 'badge.html',
    stretch: true,
    create: (p) => window.NN.statusDot(p),
    parts: { root: null, dot: '.nn-status-dot__dot', label: '.nn-status-dot__label' },
  },
  'status-bar': {
    page: 'status-bar.html',
    stretch: true,
    create: (p) => {
      const bar = window.NN.statusBar({ time: '14:30 | Mon, 16 Nov', items: [
        { id: 1, icon: 'wifi' },
        { id: 2, icon: 'error', label: '3 alarms', status: p.status, onClick() {}, disabled: p.state === 'disabled' },
      ] });
      bar.querySelector('button').dataset.state = p.state;
      return bar;
    },
    parts: {
      root: null, time: '.nn-status-bar__time', item: 'button.nn-status-bar__item',
      icon: 'button .nn-status-bar__icon', label: 'button .nn-status-bar__label',
    },
  },
  'nav-rail': {
    page: 'nav-rail.html',
    create: (p) => {
      const disabled = p.state === 'disabled';
      const rail = window.NN.navRail({ current: 'home', items: [
        { id: 'home', icon: 'home', label: 'Home', disabled },
        { id: 'alarms', icon: 'notifications', label: 'Alarms', badge: { count: 3, tone: 'critical' }, disabled },
        { id: 'devices', icon: 'devices', label: 'Devices' },
      ] });
      rail.querySelector('[data-id="home"]').dataset.state = p.state;
      rail.querySelector('[data-id="alarms"]').dataset.state = p.state;
      return rail;
    },
    parts: {
      root: null, home: '[data-id="home"]', alarms: '[data-id="alarms"]', pill: '[data-id="home"] .nn-nav-rail__indicator',
      'alarm-pill': '[data-id="alarms"] .nn-nav-rail__indicator', badge: '.nn-nav-rail__badge',
      icon: '[data-id="home"] .nn-nav-rail__icon', label: '[data-id="home"] .nn-nav-rail__label',
    },
  },
  banner: {
    page: 'banner.html',
    stretch: true,
    create: (p) => window.NN.banner({ status: p.status, title: p.title, meta: p.meta,
      action: p.action ? { label: 'View' } : undefined }),
    parts: {
      root: null, icon: '.nn-banner__icon', title: '.nn-banner__title',
      meta: '.nn-banner__meta', action: '.nn-banner__action button',
    },
  },
  toast: {
    page: 'banner.html',
    create: (p) => window.NN.toast({ status: p.status, text: p.text,
      icon: p.icon ? (p.status === 'error' ? 'error' : 'info') : undefined }),
    parts: { root: null, icon: '.nn-toast__icon', text: '.nn-toast__text' },
  },
  dialog: {
    page: 'dialog.html',
    stretch: true,
    create: (p) => {
      const icon = { info: 'info', warning: 'warning', critical: 'error' }[p.status];
      const actions = p.destructive ? [{ label: 'Cancel', dismiss: true }, { label: 'Delete', variant: 'danger' }]
        : [{ label: 'OK', variant: 'primary' }];
      const dialog = window.NN.dialog({ status: p.status, icon, title: p.title, body: p.body, meta: p.meta, actions });
      dialog.open = true;
      dialog.style.margin = '0';
      return dialog;
    },
    parts: {
      root: null, header: '.nn-dialog__header', icon: '.nn-dialog__icon', title: '.nn-dialog__title',
      body: '.nn-dialog__body', meta: '.nn-dialog__meta', actions: '.nn-dialog__actions',
      dismiss: '.nn-dialog__actions button:first-child', confirm: '.nn-dialog__actions button:last-child',
    },
  },
};

/**
 * Renders the cases at the simulator's positions and measures their parts (runs in the page). A stretch widget
 * fills its container's width (width: 100%): it gets the simulator's root width.
 */
async function measure({ widget, cases, label, panel, factory, parts, stretch }) {
  const create = new Function('p', 'label', `return (${factory})(p, label);`); // eslint-disable-line no-new-func
  const host = document.createElement('div');
  host.style.cssText = `position:fixed;left:0;top:0;width:${panel.width}px;height:${panel.height}px;` +
    'overflow:hidden;z-index:2147483647;background:var(--nn-bg-canvas)';
  document.body.append(host);
  const roots = cases.map((c) => {
    const root = create(c.props, label);
    const first = c.parts.root;
    Object.assign(root.style, { position: 'absolute', left: `${first.x}px`, top: `${first.y}px` });
    if (stretch) root.style.width = `${first.w}px`;
    host.append(root);
    return root;
  });
  await document.fonts.ready;
  await new Promise((done) => setTimeout(done, 400)); // transitions (motion.duration.*) settle
  const alpha = (color) => (/rgba\(.*,\s*([\d.]+)\)$/.exec(color)?.[1] ?? 1) * 1;
  return roots.map((root) => {
    const found = {};
    for (const [name, selector] of Object.entries(parts)) {
      const el = selector ? root.querySelector(selector) : root;
      if (!el) continue;
      const r = el.getBoundingClientRect();
      const cs = getComputedStyle(el);
      let opacity = 1;
      for (let n = el; n !== host; n = n.parentElement) opacity *= Number(getComputedStyle(n).opacity);
      found[name] = {
        x: r.left, y: r.top, w: r.width, h: r.height,
        radius: parseFloat(cs.borderTopLeftRadius) || 0,
        border: alpha(cs.borderLeftColor) === 0 ? 0 : parseFloat(cs.borderLeftWidth) || 0,
        ring: cs.outlineStyle === 'none' || !parseFloat(cs.outlineWidth) ? null
          : [parseFloat(cs.outlineWidth), parseFloat(cs.outlineOffset) || 0],
        color: cs.color, opacity, shown: cs.display !== 'none' && cs.visibility !== 'hidden',
      };
    }
    return found;
  });
}

// ---------------------------------------------------------------- run

const runs = [
  { dir: OUT, platform: 'embedded-7in', panel: PANEL },
  { dir: join(OUT, '4in3'), platform: 'embedded-4in3', panel: { width: 800, height: 480 } },
];
const files = runs.flatMap((run) => existsSync(run.dir) ? readdirSync(run.dir)
  .filter((file) => /^parity-[a-z-]+-(dark|light)\.json$/.test(file)).sort().map((file) => ({ ...run, file })) : []);
const compactWidgets = ['caro-board', 'video-card', 'channel-tile', 'chips', 'media-action', 'bubble', 'progress', 'empty-state', 'segmented', 'spinner', 'qr-code', 'badge', 'status-dot', 'status-bar', 'nav-rail', 'banner', 'toast', 'dialog'];
const missing = runs.flatMap(({ dir, platform }) => compactWidgets.flatMap((widget) => ['light', 'dark']
  .filter((theme) => !existsSync(join(dir, `parity-${widget}-${theme}.json`)))
  .map((theme) => `${platform}/${widget}-${theme}`)));
if (missing.length) {
  console.error(`ERR  missing parity outputs: ${missing.join(', ')}. Run "npm run sim" first.`);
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

const differences = [];
const counted = {};
let homeCount = 0;
try {
  const page = await browser.newPage({ viewport: { width: 1280, height: 800 }, deviceScaleFactor: 1 });
  for (const { file, dir, platform, panel } of files) {
    const lvgl = JSON.parse(readFileSync(join(dir, file), 'utf8'));
    const adapter = WIDGETS[lvgl.widget];
    if (!adapter) {
      differences.push(`${file}: no web adapter for widget "${lvgl.widget}" in tools/sim/parity.mjs`);
      continue;
    }
    const url = `${pathToFileURL(join(SPECIMENS, adapter.page)).href}?theme=${lvgl.theme}&platform=${platform}&locale=en`;
    // The icon font (about 5 MB) comes from the font CDN on the first load: a slow network must not fail parity.
    await page.goto(url, { waitUntil: 'load', timeout: 180000 });
    const web = await page.evaluate(measure, {
      widget: lvgl.widget, cases: lvgl.cases, label: lvgl.label, panel,
      factory: adapter.create.toString(), parts: adapter.parts, stretch: Boolean(adapter.stretch),
    });
    const pixel = decodePng(await page.screenshot({ clip: { x: 0, y: 0, ...panel } }));

    lvgl.cases.forEach((c, i) => {
      const w = web[i];
      const id = `[${platform} ${lvgl.theme}] ${lvgl.widget} ${Object.values(c.props).join('/')}`;
      const differ = (what, expected, actual) => differences.push(`${id} ${what}: LVGL ${expected}, web ${actual}`);
      const round = (v) => Math.round(v * 100) / 100;
      counted[lvgl.widget] = (counted[lvgl.widget] ?? 0) + 1;

      /* A radius of at least half the short side is a pill: LVGL stores LV_RADIUS_CIRCLE, CSS a large px value. */
      const radius = (r, width, height) => (r >= Math.min(width, height) / 2 ? 'pill' : r);
      for (const [name, part] of Object.entries(c.parts)) {
        const got = w[name];
        if (!got) { differ(name, 'present', 'missing'); continue; }
        // LVGL lays out in whole pixels, the web in fractions: less than 1 px apart is the same place.
        const off = (a, b) => Math.abs(a - b) >= 1;
        if ((part.x !== null && off(got.x, part.x)) || (part.y !== null && off(got.y, part.y))) differ(`${name} position`, `${part.x ?? '-'},${part.y ?? '-'}`, `${round(got.x)},${round(got.y)}`);
        if (part.h !== null && off(got.h, part.h)) differ(`${name} height`, part.h, round(got.h));
        if (part.w !== null && off(got.w, part.w)) differ(`${name} width`, part.w, round(got.w));
        const [lvRadius, webRadius] = [radius(part.radius, part.w ?? got.w, part.h ?? got.h), radius(got.radius, got.w, got.h)];
        if (lvRadius !== webRadius) differ(`${name} radius`, lvRadius, webRadius);
        if (got.border !== part.border) differ(`${name} border`, part.border, got.border);
        if (JSON.stringify(got.ring) !== JSON.stringify(part.ring)) differ(`${name} focus ring [width, offset]`, JSON.stringify(part.ring), JSON.stringify(got.ring));
      }

      const webSamples = {};
      for (const [name, s] of Object.entries(c.samples)) {
        if (s === null) continue;
        webSamples[name] = pixel(s.x, s.y);
        compare(name, s.color, webSamples[name]);
      }
      for (const [name, inkCase] of Object.entries(c.inks)) {
        const got = w[name];
        const under = webSamples[inkCase.over];
        if (!got || !under) { differ(`${name} text`, inkCase.color, 'not measured'); continue; }
        const { rgb, alpha } = parseCss(got.color);
        compare(`${name} text`, inkCase.color, blend(rgb, under, alpha * got.opacity));
      }

      function compare(what, expectedHex, rgb) {
        const panel = to565(rgb);
        const expected = fromHex(expectedHex);
        if (panel.some((v, k) => Math.abs(code(v, BITS[k]) - code(expected[k], BITS[k])) > STEPS)) {
          differ(what, expectedHex, `${hex(panel)} (${hex(rgb)} before RGB565)`);
        }
      }
    });
  }
  const chatCount = await compareChatbot(browser, ROOT, differences, decodePng);
  console.log('     Chatbot: ' + chatCount + ' screen cases at 800x480 including provisioning and individual keyboard targets');
  homeCount = await compareHome(browser, runs, ROOT, differences, decodePng);
} finally {
  await browser.close();
}

for (const d of differences) console.log(`     ${d}`);
const summary = Object.entries(counted).map(([widget, n]) => `${widget} ${n}`).join(', ');
console.log(`${differences.length ? 'FAIL' : 'ok  '} parity: ${summary} cases (web vs LVGL at 7in and status and feedback widgets at 4.3in), ${differences.length} difference(s)`);
console.log(`     Home: ${homeCount} screen cases at 1024x600 and 800x480`);
process.exit(differences.length ? 1 : 0);
