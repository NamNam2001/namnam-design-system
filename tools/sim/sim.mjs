#!/usr/bin/env node
/**
 * Builds and runs the NamNam PC simulator (ui-embedded/sim) with tools that are already installed.
 *
 *   npm run sim                   build, test, audit, then render every embedded specimen to ui-embedded/sim/out/*.png
 *   npm run sim -- --window       Windows: open the interactive 1024x600 window instead
 *   npm run sim -- --lvgl DIR     use a local LVGL checkout instead of downloading the pinned release
 *
 * Needs CMake >= 3.16 and a C compiler: MSVC Build Tools on Windows (found with vswhere), gcc or clang
 * elsewhere. Ninja is used when found (ESP-IDF ships CMake and Ninja too), else CMake's default generator.
 */
import { spawnSync } from 'node:child_process';
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join, dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const SIM = join(ROOT, 'ui-embedded', 'sim');
const BUILD = join(SIM, 'build');
const OUT = join(SIM, 'out');
const IS_WINDOWS = process.platform === 'win32';

const args = process.argv.slice(2);
const window = args.includes('--window');
const specimenIndex = args.indexOf('--specimen');
const windowArgs = specimenIndex >= 0 ? ['--window', '--specimen', args[specimenIndex + 1]] : ['--window'];
const lvglIndex = args.indexOf('--lvgl');
const lvglDir = lvglIndex >= 0 ? resolve(args[lvglIndex + 1] ?? '') : null;

function fail(message) {
  console.error(`FAIL ${message}`);
  process.exit(1);
}

function onPath(command) {
  const r = spawnSync(IS_WINDOWS ? 'where' : 'which', [command], { encoding: 'utf8' });
  return r.status === 0 ? r.stdout.split(/\r?\n/)[0].trim() : null;
}

const versionKey = (v) => v.replace(/^v/, '').split(/[.-]/).map((n) => Number(n) || 0);
function newest(base, ...rest) {
  if (!existsSync(base)) return null;
  const versions = readdirSync(base).sort((a, b) => {
    const [x, y] = [versionKey(a), versionKey(b)];
    for (let i = 0; i < Math.max(x.length, y.length); i++) if ((x[i] ?? 0) !== (y[i] ?? 0)) return (y[i] ?? 0) - (x[i] ?? 0);
    return 0;
  });
  for (const v of versions) {
    const candidate = join(base, v, ...rest);
    if (existsSync(candidate)) return candidate;
  }
  return null;
}

/** CMake / Ninja from PATH, else the copies ESP-IDF installs under C:\Espressif\tools on Windows. */
function tool(name) {
  const found = onPath(name);
  if (found) return found;
  if (!IS_WINDOWS) return null;
  const sub = name === 'cmake' ? ['bin', 'cmake.exe'] : ['ninja.exe'];
  return newest(join('C:', 'Espressif', 'tools', name), ...sub);
}

function vcvarsall() {
  const vswhere = join(process.env['ProgramFiles(x86)'] ?? 'C:\\Program Files (x86)', 'Microsoft Visual Studio', 'Installer', 'vswhere.exe');
  if (!existsSync(vswhere)) return null;
  const r = spawnSync(vswhere, ['-latest', '-products', '*', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'], { encoding: 'utf8' });
  const install = r.stdout?.trim();
  const bat = install ? join(install, 'VC', 'Auxiliary', 'Build', 'vcvarsall.bat') : null;
  return bat && existsSync(bat) ? bat : null;
}

const cmake = tool('cmake') ?? fail('CMake not found (install it, or ESP-IDF, which ships one)');
const ninja = tool('ninja');
const configure = [cmake, '-S', SIM, '-B', BUILD, '-DCMAKE_BUILD_TYPE=Release'];
if (ninja) configure.push('-G', 'Ninja', `-DCMAKE_MAKE_PROGRAM=${ninja}`);
if (lvglDir) configure.push(`-DNN_LVGL_DIR=${lvglDir}`);
const build = [cmake, '--build', BUILD, '--config', 'Release'];

mkdirSync(BUILD, { recursive: true });
let status;
if (IS_WINDOWS) {
  // MSVC needs its environment: run configure + build inside one cmd session after vcvarsall.
  const vcvars = vcvarsall() ?? fail('MSVC Build Tools not found (Visual Studio Build Tools with the C++ workload)');
  const quote = (a) => `"${a}"`;
  const script = join(BUILD, 'nn_build.cmd');
  writeFileSync(script, [
    '@echo off',
    `call ${quote(vcvars)} x64 >nul || exit /b 1`,
    `${configure.map(quote).join(' ')} || exit /b 1`,
    `${build.map(quote).join(' ')} || exit /b 1`,
    '',
  ].join('\r\n'));
  status = spawnSync('cmd.exe', ['/d', '/c', script], { stdio: 'inherit' }).status;
} else {
  status = spawnSync(configure[0], configure.slice(1), { stdio: 'inherit' }).status;
  if (status === 0) status = spawnSync(build[0], build.slice(1), { stdio: 'inherit' }).status;
}
if (status !== 0) fail('simulator build failed');

function binary(name) {
  const candidates = [join(BUILD, IS_WINDOWS ? `${name}.exe` : name), join(BUILD, 'Release', `${name}.exe`)];
  return candidates.find((p) => existsSync(p)) ?? fail(`${name} binary not found after the build`);
}

// Check the registries that the browser suites and compiled C runner actually execute.
const modules = binary('nn_test_modules');
const listing = spawnSync(modules, ['--list'], { encoding: 'utf8' });
if (listing.status !== 0) fail('could not list C module scenarios');
const cases = listing.stdout.trim().split(/\r?\n/).map((line) => line.split('\t'));
for (const suite of ['alarm-center', 'app-shell']) {
  const source = readFileSync(join(ROOT, 'tools', 'patterns', `${suite}.test.mjs`), 'utf8');
  const web = [...source.matchAll(/^scenario = '([^']+)';$/gm)].map((match) => match[1]);
  const embedded = cases.filter(([name]) => name === suite).map(([, scenario]) => scenario);
  if (!web.length || JSON.stringify(web) !== JSON.stringify(embedded)) {
    fail(`${suite} scenario drift: web [${web.join(', ')}], C [${embedded.join(', ')}]`);
  }
  console.log(`ok   ${suite}: ${web.length} scenario names match web and C`);
}
if (spawnSync(modules, [], { stdio: 'inherit' }).status !== 0) fail('module scenario tests failed');
if (spawnSync(binary('nn_test_home'), [], { stdio: 'inherit' }).status !== 0) fail('Home HAL tests failed');

if (spawnSync(binary('nn_test_chatbot'), [], { stdio: 'inherit' }).status !== 0) fail('chatbot state tests failed');

if (spawnSync(binary('nn_test_player'), [], { stdio: 'inherit' }).status !== 0) fail('player state tests failed');

// Behaviour tests first (taps, loading, theme switch, hit area); renders only when they pass.
if (spawnSync(binary('nn_test'), [], { stdio: 'inherit' }).status !== 0) fail('widget behaviour tests failed');
const run = spawnSync(binary('nn_sim'), window ? windowArgs : ['--out', OUT], { stdio: 'inherit' });
process.exit(run.status ?? 1);
