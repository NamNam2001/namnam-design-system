#!/usr/bin/env node
/**
 * Web <-> LVGL parity for Button (PLAYBOOK §15.2).
 *
 * `npm run sim` renders Button cases with the real LVGL code and measures them from the RGB565 frame
 * (ui-embedded/sim/out/parity-<theme>.json). This script renders the same cases with NN.button() on the web
 * specimen at embedded-7in, takes a screenshot, and compares: position, height, the width of icon-only buttons,
 * radius, border width, focus ring width and offset, and the pixel colors of the fill, the edge, the focus ring and
 * the text (composited from the computed color and opacity). Web pixels go through the same RGB565 quantization
 * as the panel first.
 *
 *   npm run test:parity        needs a previous `npm run sim` and Chrome (NN_BROWSER_CHANNEL to pick another)
 *
 * Text button widths are not compared: the platforms use different placeholder fonts until PLAYBOOK §18 Q5.
 */
import { existsSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { inflateSync } from 'node:zlib';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const OUT = join(ROOT, 'ui-embedded', 'sim', 'out');
const PAGE = join(ROOT, 'design', 'specimen', 'button.html');
const THEMES = ['dark', 'light'];
const PANEL = { width: 1024, height: 600 };
const BITS = [5, 6, 5]; // RGB565
const TOLERANCE = [8, 4, 8]; // one RGB565 step per channel: the two blends may round to neighbouring steps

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

// ---------------------------------------------------------------- run

const missing = THEMES.filter((t) => !existsSync(join(OUT, `parity-${t}.json`)));
if (missing.length) {
  console.error(`ERR  ui-embedded/sim/out/parity-${missing[0]}.json not found. Run "npm run sim" first.`);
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
let compared = 0;
try {
  const page = await browser.newPage({ viewport: { width: 1280, height: 800 }, deviceScaleFactor: 1 });
  for (const theme of THEMES) {
    const lvgl = JSON.parse(readFileSync(join(OUT, `parity-${theme}.json`), 'utf8'));
    await page.goto(`${pathToFileURL(PAGE).href}?theme=${theme}&platform=embedded-7in&locale=en`, { waitUntil: 'load' });
    const web = await page.evaluate(async ({ cases, label, panel }) => {
      const host = document.createElement('div');
      host.style.cssText = `position:fixed;left:0;top:0;width:${panel.width}px;height:${panel.height}px;` +
        'overflow:hidden;z-index:2147483647;background:var(--nn-bg-canvas)';
      document.body.append(host);
      const buttons = cases.map((c) => {
        const icon = c.shape === 'icon';
        const b = window.NN.button({
          variant: c.variant, size: c.size, state: c.state,
          label: icon ? undefined : label, ariaLabel: icon ? 'Settings' : undefined,
          icon: icon ? 'settings' : 'power_settings_new',
        });
        Object.assign(b.style, { position: 'absolute', left: `${c.x}px`, top: `${c.y}px` });
        host.append(b);
        return b;
      });
      await document.fonts.ready;
      await new Promise((done) => setTimeout(done, 400)); // transitions (motion.duration.*) settle
      return buttons.map((b) => {
        const r = b.getBoundingClientRect();
        const cs = getComputedStyle(b);
        const text = b.querySelector('.nn-button__label');
        let ink = null;
        if (text && b.getAttribute('aria-busy') !== 'true') {
          let opacity = 1;
          for (let n = text; n !== host; n = n.parentElement) opacity *= Number(getComputedStyle(n).opacity);
          ink = { color: getComputedStyle(text).color, opacity };
        }
        return {
          x: r.left, y: r.top, w: r.width, h: r.height,
          radius: parseFloat(cs.borderTopLeftRadius), border: parseFloat(cs.borderLeftWidth),
          borderColor: cs.borderLeftColor, ringOffset: parseFloat(cs.outlineOffset) || 0,
          ringWidth: cs.outlineStyle === 'none' ? 0 : parseFloat(cs.outlineWidth) || 0, ink,
        };
      });
    }, { cases: lvgl.cases, label: lvgl.label, panel: PANEL });

    const pixel = decodePng(await page.screenshot({ clip: { x: 0, y: 0, ...PANEL } }));
    lvgl.cases.forEach((c, i) => {
      const w = web[i];
      const id = `[${theme}] ${c.variant}/${c.size}/${c.shape}/${c.state}`;
      const differ = (what, expected, actual) => differences.push(`${id} ${what}: LVGL ${expected}, web ${actual}`);
      compared++;

      if (Math.abs(w.x - c.x) > 0.5 || Math.abs(w.y - c.y) > 0.5) differ('position', `${c.x},${c.y}`, `${w.x},${w.y}`);
      if (Math.abs(w.h - c.h) > 0.5) differ('height', c.h, w.h);
      if (c.shape === 'icon' && Math.abs(w.w - c.w) > 1) differ('width', c.w, Math.round(w.w * 100) / 100);
      if (w.radius !== c.radius) differ('radius', c.radius, w.radius);
      if (w.border !== c.border) differ('border', c.border, w.border);
      if (c.state === 'focused' && (w.ringWidth !== c.ringWidth || w.ringOffset !== c.ringPad)) {
        differ('focus ring width/offset', `${c.ringWidth}/${c.ringPad}`, `${w.ringWidth}/${w.ringOffset}`);
      }

      const x1 = Math.round(w.x);
      const mid = Math.round(w.y) + Math.floor((Math.round(w.h) - 1) / 2);
      const webFill = pixel(x1 + w.border + 2, mid);
      const samples = {
        fill: webFill,
        edge: w.border > 0 && parseCss(w.borderColor).alpha > 0 ? pixel(x1, mid) : null,
        ring: c.state === 'focused' ? pixel(x1 - w.ringOffset - 1, mid) : null,
        ink: w.ink ? (({ rgb, alpha }) => blend(rgb, webFill, alpha * w.ink.opacity))(parseCss(w.ink.color)) : null,
      };
      for (const [key, rgb] of Object.entries(samples)) {
        if ((rgb === null) !== (c[key] === null)) {
          differ(key, c[key] ?? 'none', rgb ? hex(rgb) : 'none');
          continue;
        }
        if (rgb === null) continue;
        const panel = to565(rgb);
        const expected = fromHex(c[key]);
        if (panel.some((v, k) => Math.abs(v - expected[k]) > TOLERANCE[k])) differ(key, c[key], `${hex(panel)} (${hex(rgb)} before RGB565)`);
      }
    });
  }
} finally {
  await browser.close();
}

for (const d of differences) console.log(`     ${d}`);
console.log(`${differences.length ? 'FAIL' : 'ok  '} parity: Button, ${compared} cases (web embedded-7in vs LVGL), ${differences.length} difference(s)`);
process.exit(differences.length ? 1 : 0);
