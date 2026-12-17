#!/usr/bin/env node
/**
 * NamNam design lint: static checks for the rules in docs/PLAYBOOK.md §15.1. Zero dependencies.
 *
 *   node tools/design-lint/lint.mjs
 *
 * Checks
 *   raw-value     no hex colors or px/ms/s/em/rem literals in widget CSS; in LVGL C (ui-embedded/) no hex
 *                 colors, lv_color_hex(literal), or number literals in size/style setters and animation times
 *   token-ref     every var(--nn-*) used in design/ exists in build/web/tokens.css
 *   naming        widget CSS classes use the nn- prefix; no state words in class names;
 *                 ui-embedded/widgets/<block>/nn_<block>.h exports only nn_<block>_* names
 *   spec          every widget block has a <block>.spec.json that matches its CSS, tokens, factory and specimen;
 *                 hover/pressed/focused must also have a forced [data-state] hook; when the spec has
 *                 lvgl.source, the C code declares lvgl.create, one enumerator per modifier and a hook per state
 *   layering      a widget's CSS never uses another widget's component tokens
 *   english       docs and code (CSS, JS, C, CMake) are English; Vietnamese only in locale catalogs / DS.L({ vi })
 *   glyphs        UI copy (MESSAGES, DS.L sample copy, LVGL string literals) uses only characters the embedded
 *                 font subset has (tools/fonts/glyphs.mjs), and Vietnamese is precomposed (NFC)
 */
import { readFileSync, readdirSync, existsSync } from 'node:fs';
import { join, dirname, relative } from 'node:path';
import { fileURLToPath } from 'node:url';
import { covers } from '../fonts/glyphs.mjs';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const SPECIMEN = join(ROOT, 'design', 'specimen');
const COMPONENTS = join(SPECIMEN, 'components');
const SCREENS = join(ROOT, 'design', 'screens'); // composed screens: same rules as the specimen pages
const PREFIX = 'nn';
const SHARED_CSS = new Set(['base.css']);
const FOREIGN_CLASSES = new Set(['material-symbols-rounded']);
const STATE_WORDS = ['hover', 'pressed', 'active', 'focused', 'focus', 'disabled', 'loading', 'pending', 'selected', 'checked', 'on', 'off', 'error', 'offline'];
const FORCEABLE_STATES = ['hover', 'pressed', 'focused'];
const VIETNAMESE =/[ăâđêôơưạảấầẩẫậắằẳẵặẹẻẽếềểễệỉịọỏốồổỗộớờởỡợụủứừửữựỳỵỷỹ]/i;

const problems = [];
const rel = (p) => relative(ROOT, p).replaceAll('\\', '/');
const report = (rule, file, message, line) => problems.push({ rule, file: rel(file), line, message });
const read = (p) => readFileSync(p, 'utf8');
const stripCssComments = (css) => css.replace(/\/\*[\s\S]*?\*\//g, (m) => m.replace(/[^\n]/g, ' '));
const lineOf = (text, index) => text.slice(0, index).split('\n').length;
const listFiles = (dir, ext) => readdirSync(dir).filter((f) => f.endsWith(ext)).map((f) => join(dir, f));
const baseName = (p) => p.split(/[\\/]/).pop();

const componentCss = listFiles(COMPONENTS, '.css');
const specFiles = listFiles(COMPONENTS, '.spec.json');
const screenCss = listFiles(SCREENS, '.css');

// ---------------------------------------------------------------- raw-value
for (const file of [...componentCss, ...screenCss]) {
  const css = stripCssComments(read(file));
  for (const m of css.matchAll(/#[0-9a-fA-F]{3,8}\b/g)) report('raw-value', file, `hex color ${m[0]}: use a color token`, lineOf(css, m.index));
  // 1em is allowed as the unit multiplier in calc(token * 1em); percentages and unitless numbers are layout math.
  for (const m of css.matchAll(/(?<![\w-])(\d*\.?\d+)(px|ms|s|rem|em)\b/g)) {
    if (m[2] === 'em' && m[1] === '1') continue;
    report('raw-value', file, `literal ${m[0]}: use a token`, lineOf(css, m.index));
  }
}

// ---------------------------------------------------------------- token-ref
const tokensCssPath = join(ROOT, 'build', 'web', 'tokens.css');
let definedTokens = null;
if (!existsSync(tokensCssPath)) {
  report('token-ref', tokensCssPath, 'missing: run "npm run tokens" first');
} else {
  definedTokens = new Set([...read(tokensCssPath).matchAll(/(--nn-[a-z0-9-]+)\s*:/g)].map((m) => m[1]));
  const sources = [...componentCss, ...screenCss, ...listFiles(SPECIMEN, '.css'), ...listFiles(SPECIMEN, '.html'), ...listFiles(SPECIMEN, '.js'), ...listFiles(COMPONENTS, '.js'), ...listFiles(SCREENS, '.html'), ...listFiles(SCREENS, '.js')];
  for (const file of sources) {
    const text = file.endsWith('.css') ? stripCssComments(read(file)) : read(file);
    for (const m of text.matchAll(/var\((--nn-[a-z0-9-]+)/g)) {
      if (!definedTokens.has(m[1])) report('token-ref', file, `unknown token ${m[1]}`, lineOf(text, m.index));
    }
  }
}

// ---------------------------------------------------------------- naming
const blocksInCss = new Map(); // block -> { file, elements:Set, modifiers:Set }
for (const file of componentCss) {
  const css = stripCssComments(read(file));
  for (const m of css.matchAll(/\.(?=[a-zA-Z_])([\w-]+)/g)) {
    const cls = m[1];
    if (FOREIGN_CLASSES.has(cls)) continue;
    const line = lineOf(css, m.index);
    if (!cls.startsWith(`${PREFIX}-`)) {
      report('naming', file, `class .${cls} lacks the ${PREFIX}- prefix`, line);
      continue;
    }
    const parsed = /^nn-([a-z0-9]+(?:-[a-z0-9]+)*?)(?:__([a-z0-9-]+))?(?:--([a-z0-9-]+))?$/.exec(cls);
    if (!parsed) {
      report('naming', file, `class .${cls} is not BEM (nn-block[__element][--modifier])`, line);
      continue;
    }
    const [, block, element, modifier] = parsed;
    if (modifier && STATE_WORDS.includes(modifier)) {
      report('naming', file, `.${cls}: "${modifier}" is a state; use :disabled / aria-* / data-* instead of a class`, line);
    }
    if (SHARED_CSS.has(baseName(file))) continue;
    const entry = blocksInCss.get(block) ?? { file, elements: new Set(), modifiers: new Set() };
    if (element) entry.elements.add(element);
    if (modifier && !element) entry.modifiers.add(modifier);
    blocksInCss.set(block, entry);
  }
}

// ---------------------------------------------------------------- spec
const REQUIRED = ['name', 'block', 'layer', 'purpose', 'css', 'specimen', 'factory', 'elements', 'modifiers', 'defaults', 'states', 'tokens', 'a11y'];
const widgetsJs = read(join(COMPONENTS, 'widgets.js'));
const specimenJs = read(join(SPECIMEN, 'specimen.js'));
const specs = new Map();
for (const file of specFiles) {
  let spec;
  try {
    spec = JSON.parse(read(file));
  } catch (err) {
    report('spec', file, `invalid JSON: ${err.message}`);
    continue;
  }
  const missing = REQUIRED.filter((k) => !(k in spec));
  if (missing.length) {
    report('spec', file, `missing fields: ${missing.join(', ')}`);
    continue;
  }
  if (`${spec.block}.spec.json` !== baseName(file)) report('spec', file, `file name must be ${spec.block}.spec.json`);
  specs.set(spec.block, spec);

  const cssPath = join(COMPONENTS, spec.css);
  if (!existsSync(cssPath)) report('spec', file, `css file ${spec.css} not found`);
  if (!existsSync(join(SPECIMEN, spec.specimen))) report('spec', file, `specimen ${spec.specimen} not found`);
  else if (!specimenJs.includes(`'${spec.specimen}'`)) report('spec', file, `specimen ${spec.specimen} is not in PAGES (specimen.js)`);
  if (!new RegExp(`function ${spec.factory}\\(`).test(widgetsJs)) report('spec', file, `factory ${spec.factory}() not found in widgets.js`);

  const inCss = blocksInCss.get(spec.block);
  if (!inCss) {
    report('spec', file, `block .nn-${spec.block} has no rules in ${spec.css}`);
    continue;
  }
  const specElements = new Set(Object.keys(spec.elements));
  for (const e of specElements) if (!inCss.elements.has(e)) report('spec', file, `element "${e}" is in the spec but .nn-${spec.block}__${e} is not styled`);
  for (const e of inCss.elements) if (!specElements.has(e)) report('spec', file, `.nn-${spec.block}__${e} is styled but missing from the spec`);

  const defaults = new Set(Object.values(spec.defaults));
  const specModifiers = new Set(Object.values(spec.modifiers).flat());
  for (const mod of specModifiers) {
    if (!defaults.has(mod) && !inCss.modifiers.has(mod)) report('spec', file, `modifier "${mod}" is in the spec but .nn-${spec.block}--${mod} is not styled`);
  }
  for (const mod of inCss.modifiers) if (!specModifiers.has(mod)) report('spec', file, `.nn-${spec.block}--${mod} is styled but missing from the spec`);

  if (existsSync(cssPath)) {
    const css = stripCssComments(read(cssPath));
    for (const [state, hook] of Object.entries(spec.states)) {
      if (!css.includes(hook)) report('spec', file, `state "${state}" expects ${hook} in ${spec.css}`);
      // Interaction states must also be forceable, so the specimen matrix can show them.
      const forced = `.nn-${spec.block}[data-state='${state}']`;
      // on the block, one of its modifiers, or the element that takes the tap (a status bar's item)
      const forcedPattern = new RegExp(`\\.nn-${spec.block}(--[a-z0-9-]+|__[a-z0-9-]+)?\\[data-state='${state}'\\]`);
      if (FORCEABLE_STATES.includes(state) && !forcedPattern.test(css)) {
        report('spec', file, `state "${state}" has no forced hook ${forced} in ${spec.css} (the specimen cannot show it)`);
      }
    }
  }
  if (definedTokens) {
    for (const prefix of spec.tokens) {
      if (![...definedTokens].some((name) => name.startsWith(`--nn-${prefix}-`))) report('spec', file, `no tokens found for prefix "${prefix}" (tokens/component/)`);
    }
  }
  for (const dep of spec.dependsOn ?? []) if (!existsSync(join(COMPONENTS, `${dep}.spec.json`))) report('spec', file, `dependsOn "${dep}" has no spec`);
}
for (const [block, entry] of blocksInCss) {
  if (!specs.has(block)) report('spec', entry.file, `block .nn-${block} has no ${block}.spec.json`);
}
// every component token group must be owned by a spec
const componentDir = join(ROOT, 'tokens', 'component');
const owned = new Set([...specs.values()].flatMap((s) => s.tokens));
for (const file of listFiles(componentDir, '.json')) {
  for (const group of Object.keys(JSON.parse(read(file)).component ?? {})) {
    if (!owned.has(group)) report('spec', file, `token group component.${group} is not claimed by any spec ("tokens")`);
  }
}

// ---------------------------------------------------------------- embedded (LVGL C in ui-embedded/)
// The same rules on the C side: values from tokens, nn_<block>_ naming, and the spec's "lvgl" contract.
const EMBEDDED = join(ROOT, 'ui-embedded');
const SKIP_DIRS = new Set(['build', 'out']);
function walk(dir, exts, out = []) {
  if (!existsSync(dir)) return out;
  for (const entry of readdirSync(dir, { withFileTypes: true })) {
    const p = join(dir, entry.name);
    if (entry.isDirectory()) {
      if (!SKIP_DIRS.has(entry.name)) walk(p, exts, out);
    } else if (exts.some((e) => entry.name.endsWith(e))) out.push(p);
  }
  return out;
}
const stripCComments = (c) => c.replace(/\/\*[\s\S]*?\*\/|\/\/[^\n]*/g, (m) => m.replace(/[^\n]/g, ' '));
const cFiles = walk(EMBEDDED, ['.c', '.h']);

// raw-value: runtime, widget and specimen code (the simulator's panel constants and PNG bytes are not design values)
const SIZE_SETTERS = /\blv_(?:obj_set_(?:style_\w+|width|height|size|pos|x|y|ext_click_area)|style_set_\w+|obj_align(?:_to)?)\s*\(([^;]*)\)\s*;/g;
for (const file of cFiles.filter((f) => !rel(f).startsWith('ui-embedded/sim/'))) {
  const c = stripCComments(read(file));
  for (const m of c.matchAll(/\b0x[0-9a-fA-F]{6}\b/g)) report('raw-value', file, `hex color ${m[0]}: use a color token (nn_color)`, lineOf(c, m.index));
  for (const m of c.matchAll(/\blv_(?:color_(?:hex3?|make)\s*\(\s*(?:0x|\d)|palette_\w+\s*\()/g)) {
    report('raw-value', file, `${m[0].replace(/\s+/g, '')}: colors come from tokens (nn_color)`, lineOf(c, m.index));
  }
  for (const m of c.matchAll(SIZE_SETTERS)) {
    const args = m[1].replace(/\b(?:lv_pct|LV_PCT)\s*\([^)]*\)/g, '');
    const literal = /(?<![\w.])(?:[2-9]|\d{2,})(?![\w.])/.exec(args);
    if (literal) report('raw-value', file, `literal ${literal[0]} in a size/style setter: use a token`, lineOf(c, m.index));
  }
  for (const m of c.matchAll(/\blv_anim_set_(?:duration|delay|time|repeat_delay|reverse_duration)\s*\(\s*[^,]+,\s*(\d+)\s*\)/g)) {
    report('raw-value', file, `literal ${m[1]} ms: use a motion.duration token`, lineOf(c, m.index));
  }
}

// naming: ui-embedded/widgets/<block>/nn_<block>.h exports only nn_<block>_* functions, types and enumerators
for (const header of cFiles.filter((f) => /[\\/]widgets[\\/][^\\/]+[\\/][^\\/]+\.h$/.test(rel(f)))) {
  const folder = baseName(dirname(header));
  const snake = folder.replaceAll('-', '_');
  if (baseName(header) !== `nn_${snake}.h`) report('naming', header, `widget header must be named nn_${snake}.h`);
  const c = stripCComments(read(header));
  for (const m of c.matchAll(/^[\w \t*]*?\b(nn_\w+)\s*\(/gm)) {
    if (!m[1].startsWith(`nn_${snake}_`)) report('naming', header, `${m[1]}(): public functions start with nn_${snake}_`, lineOf(c, m.index));
  }
  for (const m of c.matchAll(/typedef\s+enum\s*\{([^}]*)\}\s*(\w+)\s*;/g)) {
    if (!m[2].startsWith(`nn_${snake}_`)) report('naming', header, `type ${m[2]} must start with nn_${snake}_`, lineOf(c, m.index));
    for (const e of m[1].matchAll(/\b([A-Z][A-Z0-9_]*)\b/g)) {
      if (!e[1].startsWith(`NN_${snake.toUpperCase()}_`)) report('naming', header, `enumerator ${e[1]} must start with NN_${snake.toUpperCase()}_`, lineOf(c, m.index + e.index));
    }
  }
}

// spec: the "lvgl" section names real code (create function, one enumerator per modifier, a hook per state)
for (const [block, spec] of specs) {
  const specFile = join(COMPONENTS, `${block}.spec.json`);
  const lv = spec.lvgl ?? {};
  const snake = block.replaceAll('-', '_');
  if (existsSync(join(EMBEDDED, 'widgets', block)) && !lv.source) report('spec', specFile, `ui-embedded/widgets/${block}/ exists but lvgl.source is not set`);
  if (!lv.source) continue;
  const source = join(ROOT, lv.source);
  const header = source.replace(/\.c$/, '.h');
  if (!existsSync(source) || !existsSync(header)) {
    report('spec', specFile, `lvgl.source ${lv.source} (and its .h) not found`);
    continue;
  }
  const h = stripCComments(read(header));
  const c = stripCComments(read(source));
  if (!new RegExp(`\\b${lv.create}\\s*\\(`).test(h)) report('spec', specFile, `lvgl.create ${lv.create}() is not declared in ${rel(header)}`);
  for (const group of lv.enums ?? []) {
    if (!spec.modifiers[group]) report('spec', specFile, `lvgl.enums lists "${group}", which is not a modifier group`);
    for (const value of spec.modifiers[group] ?? []) {
      const name = `NN_${snake}_${group}_${value}`.toUpperCase().replaceAll('-', '_');
      if (!new RegExp(`\\b${name}\\b`).test(h)) report('spec', specFile, `modifier ${group}=${value} has no ${name} in ${rel(header)}`);
    }
  }
  // lvgl.todo: states the web has and the LVGL code does not yet (the port follows when the firmware needs it).
  const todo = new Set(lv.todo ?? []);
  for (const state of todo) if (!spec.states[state]) report('spec', specFile, `lvgl.todo lists "${state}", which is not a state of the spec`);
  for (const state of Object.keys(spec.states)) {
    if (state === 'hover' || todo.has(state)) continue; // hover: web only, touch panels have no hover
    const hook = lv.states?.[state];
    if (!hook) report('spec', specFile, `state "${state}" has no lvgl.states mapping`);
    else if (hook.startsWith('LV_STATE_') ? !c.includes(hook) : !new RegExp(`\\b${hook}\\s*\\(`).test(h)) {
      report('spec', specFile, `state "${state}" maps to ${hook}, which ${rel(hook.startsWith('LV_STATE_') ? source : header)} does not use`);
    }
  }
  if (lv.specimen && !existsSync(join(ROOT, lv.specimen))) report('spec', specFile, `lvgl.specimen ${lv.specimen} not found`);
}

// ---------------------------------------------------------------- layering
// A widget's CSS may use semantic tokens and its own component tokens, never another widget's
// (playbook §4.1). Shared needs get an alias in the widget's own tokens/component file.
const prefixOwners = new Map(); // token prefix -> css file that owns it
for (const spec of specs.values()) for (const prefix of spec.tokens) prefixOwners.set(prefix, spec.css);
const ownedPrefixes = [...prefixOwners.keys()].sort((a, b) => b.length - a.length); // longest first: list-item before list
for (const file of componentCss) {
  if (SHARED_CSS.has(baseName(file))) continue;
  const css = stripCssComments(read(file));
  for (const m of css.matchAll(/var\(--nn-([a-z0-9-]+)/g)) {
    const prefix = ownedPrefixes.find((p) => m[1] === p || m[1].startsWith(`${p}-`));
    if (prefix && prefixOwners.get(prefix) !== baseName(file)) {
      report('layering', file, `--nn-${m[1]} belongs to "${prefix}" (${prefixOwners.get(prefix)}): add an alias in this widget's component tokens`, lineOf(css, m.index));
    }
  }
}

// ---------------------------------------------------------------- english
const englishTargets = [
  join(ROOT, 'README.md'), join(ROOT, 'AGENTS.md'), join(ROOT, 'docs', 'PLAYBOOK.md'),
  ...listFiles(SPECIMEN, '.html'), ...listFiles(SPECIMEN, '.js'), ...listFiles(SPECIMEN, '.css'),
  ...screenCss, ...listFiles(SCREENS, '.html'), ...listFiles(SCREENS, '.js'),
  ...listFiles(join(ROOT, 'design', 'contracts'), '.js'), ...listFiles(join(ROOT, 'design', 'contracts'), '.md'),
  ...componentCss, ...listFiles(COMPONENTS, '.js'), ...listFiles(join(SPECIMEN, 'modules'), '.js'), ...specFiles,
  ...listFiles(join(ROOT, 'tokens'), '.json'), ...listFiles(componentDir, '.json'),
  ...cFiles, ...walk(EMBEDDED, ['CMakeLists.txt', '.yml', '.md']),
  // skipped: this file holds the Vietnamese letter class the rule searches for, glyphs.mjs is a table of letters
  ...walk(join(ROOT, 'tools'), ['.mjs']).filter((f) => ![fileURLToPath(import.meta.url), join(ROOT, 'tools', 'fonts', 'glyphs.mjs')].includes(f)),
];
for (const file of englishTargets) {
  if (!existsSync(file)) continue;
  let inViCatalog = false;
  read(file).split('\n').forEach((text, i) => {
    if (/^\s*vi:\s*\{\s*$/.test(text)) inViCatalog = true; // locale catalog block in widgets.js
    else if (inViCatalog && /^\s*\},?\s*$/.test(text)) inViCatalog = false;
    if (inViCatalog || !VIETNAMESE.test(text)) return;
    // allowed: sample copy passed as the vi entry of DS.L({ en, vi }): a string, or a one-line template literal
    // (copy with numbers through NN.num, AGENTS rule 9)
    const withoutViCopy = text.replace(/vi:\s*'(?:[^'\\]|\\.)*'/g, '').replace(/vi:\s*`(?:[^`\\]|\\.)*`/g, '');
    if (VIETNAMESE.test(withoutViCopy)) report('english', file, 'Vietnamese text outside a locale catalog / DS.L({ vi })', i + 1);
  });
}

// ---------------------------------------------------------------- glyphs
// UI copy must render with the embedded font subset (tools/fonts/glyphs.mjs; PLAYBOOK §13.1), and Vietnamese must be
// precomposed (NFC): the panel font has no combining marks. Copy is the MESSAGES catalog, specimen sample copy in
// DS.L({ en, vi }) and string literals in LVGL widgets and specimens.
function checkCopy(file, source, start, end) {
  const literal = /(['"`])((?:\\.|(?!\1)[^\\\n])*)\1/g;
  literal.lastIndex = start;
  for (let m; (m = literal.exec(source)) && m.index < end; ) {
    const text = m[2];
    if (text !== text.normalize('NFC')) report('glyphs', file, 'decomposed Vietnamese: write it precomposed (NFC)', lineOf(source, m.index));
    const missing = [...new Set([...text.normalize('NFC')].filter((ch) => !covers(ch)))];
    for (const ch of missing) {
      const cp = `U+${ch.codePointAt(0).toString(16).toUpperCase().padStart(4, '0')}`;
      report('glyphs', file, `"${ch}" (${cp}) is not in the embedded font subset (tools/fonts/glyphs.mjs)`, lineOf(source, m.index));
    }
  }
}
const messagesStart = widgetsJs.indexOf('const MESSAGES = {');
if (messagesStart < 0) report('glyphs', join(COMPONENTS, 'widgets.js'), 'MESSAGES catalog not found');
else checkCopy(join(COMPONENTS, 'widgets.js'), widgetsJs, messagesStart, widgetsJs.indexOf('\n  };', messagesStart));
for (const file of [...listFiles(SPECIMEN, '.html'), ...listFiles(SPECIMEN, '.js'), ...listFiles(COMPONENTS, '.js'), ...listFiles(SCREENS, '.html'), ...listFiles(SCREENS, '.js')]) {
  const source = read(file);
  for (const m of source.matchAll(/DS\.L\(\{[\s\S]*?\}\)/g)) checkCopy(file, source, m.index, m.index + m[0].length);
}
for (const file of cFiles.filter((f) => /^ui-embedded\/(widgets|specimen)\//.test(rel(f)) && f.endsWith('.c'))) {
  const source = stripCComments(read(file)).replace(/^\s*#\s*include[^\n]*/gm, (line) => ' '.repeat(line.length));
  checkCopy(file, source, 0, source.length);
}

// ---------------------------------------------------------------- output
const RULES = ['raw-value', 'token-ref', 'naming', 'spec', 'layering', 'english', 'glyphs'];
for (const rule of RULES) {
  const found = problems.filter((p) => p.rule === rule);
  console.log(`${found.length ? 'FAIL' : 'ok  '} ${rule}${found.length ? `: ${found.length} problem(s)` : ''}`);
  for (const p of found) console.log(`     ${p.file}${p.line ? `:${p.line}` : ''}  ${p.message}`);
}
console.log(`${problems.length ? 'FAIL' : 'ok  '} design lint: ${specs.size} widget specs, ${componentCss.length} CSS files, ${cFiles.length} C files, ${problems.length} problem(s)`);
process.exit(problems.length ? 1 : 0);
