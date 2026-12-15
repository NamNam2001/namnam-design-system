#!/usr/bin/env node
/**
 * Checks the web QR encoder (NN.qrEncode in design/specimen/components/widgets.js) against Project Nayuki's qrcodegen,
 * the encoder inside LVGL's lv_qrcode, so the panel and the web draw the same code (RFC 021).
 * Builds tools/sim/qr_check.c with the LVGL source's qrcodegen.c (MSVC on Windows, cc elsewhere), encodes ~200 strings
 * (every error correction level, versions 1..40, UTF-8 Vietnamese, Wi-Fi join strings) on both sides and compares
 * version and every module.
 *
 *   node tools/sim/qr-check.mjs [--lvgl <lvgl dir>]   (default: NN_LVGL_DIR from the simulator's CMake cache)
 */
import { readFileSync, writeFileSync, existsSync, mkdirSync } from 'node:fs';
import { join, resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { spawnSync } from 'node:child_process';
import vm from 'node:vm';

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..');
const BUILD = join(ROOT, 'ui-embedded', 'sim', 'build', 'qr-check');
const fail = (msg) => { console.error(`FAIL qr-check: ${msg}`); process.exit(1); };

const args = process.argv.slice(2);
let lvgl = args.includes('--lvgl') ? resolve(args[args.indexOf('--lvgl') + 1]) : null;
if (!lvgl) {
  const cache = join(ROOT, 'ui-embedded', 'sim', 'build', 'CMakeCache.txt');
  const m = existsSync(cache) && /NN_LVGL_DIR:PATH=(.*)/.exec(readFileSync(cache, 'utf8'));
  lvgl = m ? m[1].trim() : null;
}
const qrDir = lvgl && join(lvgl, 'src', 'libs', 'qrcode');
if (!qrDir || !existsSync(join(qrDir, 'qrcodegen.c'))) fail('LVGL source with src/libs/qrcode not found: run "npm run sim" first or pass --lvgl <dir>');

// ---- build the reference
mkdirSync(BUILD, { recursive: true });
const exe = join(BUILD, process.platform === 'win32' ? 'qr_check.exe' : 'qr_check');
const sources = [join(ROOT, 'tools', 'sim', 'qr_check.c'), join(qrDir, 'qrcodegen.c')];
let built;
if (process.platform === 'win32') {
  const vswhere = join(process.env['ProgramFiles(x86)'] ?? 'C:\\Program Files (x86)', 'Microsoft Visual Studio', 'Installer', 'vswhere.exe');
  const install = existsSync(vswhere) && spawnSync(vswhere, ['-latest', '-products', '*', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'], { encoding: 'utf8' }).stdout.trim();
  const vcvars = install && join(install, 'VC', 'Auxiliary', 'Build', 'vcvarsall.bat');
  if (!vcvars || !existsSync(vcvars)) fail('MSVC Build Tools not found');
  const script = join(BUILD, 'build.cmd');
  writeFileSync(script, ['@echo off', `call "${vcvars}" x64 >nul || exit /b 1`,
    `cl /nologo /O2 /DLV_CONF_SKIP /DLV_USE_QRCODE=1 /I"${qrDir}" /Fo"${BUILD}\\\\" /Fe"${exe}" ${sources.map((s) => `"${s}"`).join(' ')} >nul || exit /b 1`, ''].join('\r\n'));
  built = spawnSync('cmd.exe', ['/d', '/c', script], { stdio: 'inherit' }).status === 0;
} else {
  built = spawnSync('cc', ['-O2', '-DLV_CONF_SKIP', '-DLV_USE_QRCODE=1', `-I${qrDir}`, '-o', exe, ...sources], { stdio: 'inherit' }).status === 0;
}
if (!built) fail('could not build the reference encoder');

// ---- the cases
const cases = [];
const text = (n, seed) => Array.from({ length: n }, (_, i) => 'abcdefghijklmnopqrstuvwxyz0123456789-_.:/?=&'[(i * 7 + seed * 13) % 44]).join('');
for (const ecc of ['L', 'M', 'Q', 'H']) {
  for (const n of [0, 1, 7, 14, 17, 26, 32, 42, 53, 62, 84, 106, 134, 154, 180, 213, 251, 287, 321, 367, 425, 458, 520, 586, 644, 718, 792, 858, 929, 1003, 1091, 1171, 1273, 1367, 1465, 1528, 1628, 1732, 1840, 1952, 2068, 2188, 2303, 2431, 2563, 2699, 2809, 2953]) {
    cases.push([ecc, text(n, n)]);
  }
}
cases.push(['M', 'WIFI:T:WPA;S:Home-1234;P:correct horse battery;;']);
cases.push(['Q', 'https://example.com/pair?code=4821-0937']);
cases.push(['M', '\u0110i\u1ec1u ho\u00e0 ph\u00f2ng kh\u00e1ch \u00b7 Ch\u1ebf \u0111\u1ed9 v\u1eafng nh\u00e0']);
cases.push(['H', 'M\u1eadt kh\u1ea9u: \u0103\u00e2\u0111\u00ea\u00f4\u01a1\u01b0 \u00c0\u00c1\u1ea0\u1ea2\u00c3']);
cases.push(['L', 'x'.repeat(2954)]); // one byte past version 40-L: does not fit

// ---- run both sides
const hex = (s) => Buffer.from(s, 'utf8').toString('hex');
const ref = spawnSync(exe, [], { input: cases.map(([e, s]) => `${e} ${hex(s)}`).join('\n') + '\n', encoding: 'utf8', maxBuffer: 1 << 28 });
if (ref.status !== 0) fail('reference encoder crashed');
const refLines = ref.stdout.trim().split(/\r?\n/);

const ctx = { window: {}, document: { documentElement: { lang: 'en' } }, TextEncoder, console };
vm.createContext(ctx);
vm.runInContext(readFileSync(join(ROOT, 'design', 'specimen', 'components', 'widgets.js'), 'utf8'), ctx);
const { qrEncode } = ctx.window.NN;

let bad = 0;
const versions = new Set();
cases.forEach(([ecc, s], i) => {
  const q = qrEncode(s, ecc);
  const mine = q ? `${q.version} ${q.size} ${Array.from({ length: q.size }, (_, y) => Array.from({ length: q.size }, (_, x) => (q.dark(x, y) ? '1' : '0')).join('')).join(' ')}` : '-';
  if (q) versions.add(q.version);
  if (mine !== refLines[i]) {
    bad++;
    if (bad <= 5) console.error(`  case ${i} (${ecc}, ${Buffer.byteLength(s)} bytes): web ${mine.slice(0, 12)}… vs reference ${refLines[i]?.slice(0, 12)}…`);
  }
});
console.log(`${bad ? 'FAIL' : 'ok  '} qr-check: ${cases.length} codes, versions ${Math.min(...versions)}..${Math.max(...versions)} (${versions.size} distinct), ${bad} mismatch(es) against qrcodegen`);
process.exit(bad ? 1 : 0);
