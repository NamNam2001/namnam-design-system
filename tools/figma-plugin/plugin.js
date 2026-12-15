/*
 * NamNam -> Figma sync: variables, the Foundations page, and the Components page (component sets for Button and the
 * other widgets, every value bound to the variables, and a spec sheet per widget from
 * design/specimen/components/*.spec.json).
 *
 * Source file. `npm run tokens` prepends the token data (const NN_DATA = ...) and writes the runnable
 * plugin to build/figma/code.js. Run it in Figma desktop: Plugins > Development > Import plugin from
 * manifest > build/figma/manifest.json.
 *
 * Re-running is safe: collections and variables are matched by name and updated in place; the
 * "NamNam · Foundations" page is regenerated. Never edit the generated variables by hand in Figma:
 * change tokens/ and re-run.
 *
 * Written for the Figma plugin sandbox: no optional chaining or nullish coalescing.
 */
/* global figma, NN_DATA */

var GROUPS = [
  { key: 'primitive', name: 'NN · Primitives' },
  { key: 'base', name: 'NN · Base' },
  { key: 'theme', name: 'NN · Theme' },
  { key: 'platform', name: 'NN · Platform' },
  { key: 'component', name: 'NN · Components' },
];
var FIGMA_TYPE = {
  color: 'COLOR',
  dimension: 'FLOAT',
  number: 'FLOAT',
  fontWeight: 'FLOAT',
  duration: 'FLOAT',
  fontFamily: 'STRING',
  cubicBezier: 'STRING',
};
var ALIAS = /^\{([^}]+)\}$/;
var PAGE_NAME = 'NamNam · Foundations';
var COMPONENTS_PAGE = 'NamNam · Components';
var report = { created: 0, updated: 0, retyped: 0, unresolved: [], fallback: [], bindings: 0, bindingFailures: 0, missing: [] };

function publicName(id) { return id.replace(/^component\./, ''); }
function variableName(id) { return publicName(id).split('.').join('/'); }
function cssVar(id) { return 'var(--' + NN_DATA.system.css + '-' + publicName(id).split('.').join('-') + ')'; }

function hexToRgba(hex) {
  var n = parseInt(String(hex).slice(1), 16);
  return { r: ((n >> 16) & 255) / 255, g: ((n >> 8) & 255) / 255, b: (n & 255) / 255, a: 1 };
}

function rawValue(type, value) {
  switch (type) {
    case 'color': return hexToRgba(value);
    case 'dimension': return parseFloat(value);
    case 'duration': return /ms$/.test(String(value)) ? parseFloat(value) : parseFloat(value) * 1000;
    case 'number':
    case 'fontWeight': return Number(value);
    case 'fontFamily': return Array.isArray(value) ? value[0] : String(value);
    case 'cubicBezier': return 'cubic-bezier(' + value.join(', ') + ')';
    default: throw new Error('Unsupported token type "' + type + '"');
  }
}

// ------------------------------------------------------------------ collections & modes

async function findCollection(name) {
  var all = await figma.variables.getLocalVariableCollectionsAsync();
  for (var i = 0; i < all.length; i++) if (all[i].name === name) return all[i];
  return null;
}

async function getOrCreateCollection(name) {
  var existing = await findCollection(name);
  return existing || figma.variables.createVariableCollection(name);
}

/** Returns { modeName: modeId }, or null when the plan's mode limit prevents adding a mode. */
function ensureModes(collection, modes) {
  var ids = {};
  var first = collection.modes[0];
  if (first.name !== modes[0]) collection.renameMode(first.modeId, modes[0]);
  ids[modes[0]] = first.modeId;
  for (var i = 1; i < modes.length; i++) {
    var found = null;
    for (var j = 0; j < collection.modes.length; j++) if (collection.modes[j].name === modes[i]) found = collection.modes[j];
    if (found) { ids[modes[i]] = found.modeId; continue; }
    try {
      ids[modes[i]] = collection.addMode(modes[i]);
    } catch (err) {
      return null;
    }
  }
  return ids;
}

/**
 * Plan where each group's variables live. Normal case: one collection, one mode per theme/platform.
 * Fallback (plan limits modes): one single-mode collection per mode, e.g. "NN · Theme · dark".
 */
async function planTargets(group, def) {
  var modes = def.modes;
  var collection = await getOrCreateCollection(group.name);
  var modeIds = ensureModes(collection, modes);
  if (modeIds) return { multiMode: true, targets: [{ collection: collection, modes: modes, modeIds: modeIds }] };

  report.fallback.push(group.name);
  var targets = [];
  for (var i = 0; i < modes.length; i++) {
    var name = group.name + ' · ' + modes[i];
    var single = i === 0 ? collection : await getOrCreateCollection(name);
    if (i === 0 && single.name !== name) single.name = name;
    var ids = {};
    if (single.modes[0].name !== modes[i]) single.renameMode(single.modes[0].modeId, modes[i]);
    ids[modes[i]] = single.modes[0].modeId;
    targets.push({ collection: single, modes: [modes[i]], modeIds: ids });
  }
  return { multiMode: false, targets: targets };
}

// ------------------------------------------------------------------ variables

async function variablesByName(collection) {
  var all = await figma.variables.getLocalVariablesAsync();
  var map = {};
  for (var i = 0; i < all.length; i++) if (all[i].variableCollectionId === collection.id) map[all[i].name] = all[i];
  return map;
}

function upsertVariable(existing, collection, name, type) {
  var v = existing[name];
  if (v && v.resolvedType !== type) {
    v.remove();
    report.retyped += 1;
    v = null;
  }
  if (v) {
    report.updated += 1;
    return v;
  }
  report.created += 1;
  return figma.variables.createVariable(name, collection, type);
}

function isDefaultMode(modeName) {
  return modeName === NN_DATA.defaults.theme || modeName === NN_DATA.defaults.platform;
}

async function syncVariables() {
  var ctx = { byId: {}, groups: {} };
  var pending = [];

  // Pass 1: make sure every variable exists, so aliases can point forward and across collections.
  for (var g = 0; g < GROUPS.length; g++) {
    var group = GROUPS[g];
    var def = NN_DATA.collections[group.key];
    var plan = await planTargets(group, def);
    ctx.groups[group.key] = plan;
    for (var t = 0; t < plan.targets.length; t++) {
      var target = plan.targets[t];
      var existing = await variablesByName(target.collection);
      target.variables = {};
      for (var k = 0; k < def.tokens.length; k++) {
        var token = def.tokens[k];
        var type = FIGMA_TYPE[token.type];
        if (!type) throw new Error('No Figma type for token ' + token.id + ' (' + token.type + ')');
        var variable = upsertVariable(existing, target.collection, variableName(token.id), type);
        target.variables[token.id] = variable;
        // In the fallback layout, aliases point at the default theme/platform's collection.
        if (!ctx.byId[token.id] || (!plan.multiMode && isDefaultMode(target.modes[0]))) ctx.byId[token.id] = variable;
        pending.push({ group: group, token: token, target: target, variable: variable });
      }
    }
  }

  // Pass 2: values, aliases, code syntax, publishing rules.
  for (var p = 0; p < pending.length; p++) {
    var item = pending[p];
    var tk = item.token;
    var v = item.variable;
    var perMode = item.group.key === 'theme' || item.group.key === 'platform';
    for (var m = 0; m < item.target.modes.length; m++) {
      var modeName = item.target.modes[m];
      var raw = tk.values[perMode ? modeName : 'value'];
      var match = typeof raw === 'string' ? raw.match(ALIAS) : null;
      if (match) {
        var targetVar = ctx.byId[match[1]];
        if (!targetVar) {
          report.unresolved.push(tk.id + ' -> ' + match[1]);
          continue;
        }
        v.setValueForMode(item.target.modeIds[modeName], figma.variables.createVariableAlias(targetVar));
      } else {
        v.setValueForMode(item.target.modeIds[modeName], rawValue(tk.type, raw));
      }
    }
    if (tk.description) v.description = tk.description;
    if (item.group.key === 'primitive') {
      // Primitives are never used directly (playbook 4.1): hidden from pickers and from publishing.
      v.scopes = [];
      v.hiddenFromPublishing = true;
    } else {
      v.setVariableCodeSyntax('WEB', cssVar(tk.id));
    }
  }
  return ctx;
}

// ------------------------------------------------------------------ Foundations page

var FONT = { family: 'Inter', regular: 'Regular', strong: 'Semi Bold' };

async function loadFonts() {
  var wanted = NN_DATA.resolved[NN_DATA.defaults.theme + '/' + NN_DATA.defaults.platform]['font.family'];
  var family = String(wanted || 'Inter').split(',')[0].replace(/"/g, '').trim();
  var candidates = [family, 'Inter', 'Roboto'];
  for (var i = 0; i < candidates.length; i++) {
    try {
      await figma.loadFontAsync({ family: candidates[i], style: 'Regular' });
      var strong = 'Semi Bold';
      try {
        await figma.loadFontAsync({ family: candidates[i], style: strong });
      } catch (err) {
        strong = 'Bold';
        await figma.loadFontAsync({ family: candidates[i], style: strong });
      }
      FONT = { family: candidates[i], regular: 'Regular', strong: strong };
      return;
    } catch (err) {
      // try the next family
    }
  }
  throw new Error('Could not load a font (tried ' + candidates.join(', ') + ')');
}

function bind(node, field, variable) {
  if (!variable) return false;
  try {
    node.setBoundVariable(field, variable);
    report.bindings += 1;
    return true;
  } catch (err) {
    report.bindingFailures += 1;
    return false;
  }
}

function solidBound(variable) {
  var paint = { type: 'SOLID', color: { r: 0, g: 0, b: 0 } };
  if (!variable) return paint;
  report.bindings += 1;
  return figma.variables.setBoundVariableForPaint(paint, 'color', variable);
}

function autoFrame(name, direction, gap, padding) {
  var f = figma.createFrame();
  f.name = name;
  f.layoutMode = direction;
  f.itemSpacing = gap;
  f.paddingTop = padding;
  f.paddingBottom = padding;
  f.paddingLeft = padding;
  f.paddingRight = padding;
  f.primaryAxisSizingMode = 'AUTO';
  f.counterAxisSizingMode = 'AUTO';
  f.fills = [];
  return f;
}

function label(chars, size, strong, colorVar) {
  var t = figma.createText();
  t.fontName = { family: FONT.family, style: strong ? FONT.strong : FONT.regular };
  t.characters = chars;
  t.fontSize = size;
  t.fills = [solidBound(colorVar)];
  return t;
}

function setExplicitMode(node, collection, modeId) {
  try {
    node.setExplicitVariableModeForCollection(collection, modeId);
  } catch (err) {
    node.setExplicitVariableModeForCollection(collection.id, modeId);
  }
}

function section(title, v) {
  var s = autoFrame(title, 'VERTICAL', 16, 0);
  s.appendChild(label(title, 18, true, v('text.primary')));
  return s;
}

var CORNERS = ['topLeftRadius', 'topRightRadius', 'bottomLeftRadius', 'bottomRightRadius'];

function colorSection(v, resolved) {
  var groups = {};
  var order = [];
  var tokens = NN_DATA.collections.theme.tokens;
  for (var i = 0; i < tokens.length; i++) {
    if (tokens[i].type !== 'color') continue;
    var g = tokens[i].id.split('.')[0];
    if (!groups[g]) { groups[g] = []; order.push(g); }
    groups[g].push(tokens[i]);
  }
  var s = section('Color', v);
  for (var o = 0; o < order.length; o++) {
    s.appendChild(label(order[o].toUpperCase(), 12, true, v('text.secondary')));
    var row = autoFrame('row/' + order[o], 'HORIZONTAL', 12, 0);
    row.layoutWrap = 'WRAP';
    row.counterAxisSpacing = 12;
    row.primaryAxisSizingMode = 'FIXED';
    row.resize(960, 10);
    var list = groups[order[o]];
    for (var k = 0; k < list.length; k++) {
      var id = list[k].id;
      var sw = autoFrame(id, 'VERTICAL', 6, 0);
      var chip = figma.createRectangle();
      chip.name = 'chip';
      chip.resize(144, 56);
      chip.fills = [solidBound(v(id))];
      chip.strokes = [solidBound(v('border.subtle'))];
      chip.strokeWeight = 1;
      for (var c = 0; c < CORNERS.length; c++) bind(chip, CORNERS[c], v('radius.md'));
      sw.appendChild(chip);
      sw.appendChild(label(id, 12, true, v('text.primary')));
      sw.appendChild(label(String(resolved[id] || ''), 11, false, v('text.secondary')));
      row.appendChild(sw);
    }
    s.appendChild(row);
  }
  return s;
}

function typeSection(v, resolved) {
  var s = section('Typography', v);
  var roles = [];
  var tokens = NN_DATA.collections.platform.tokens;
  for (var i = 0; i < tokens.length; i++) {
    var m = tokens[i].id.match(/^type\.([a-z-]+)\.size$/);
    if (m) roles.push(m[1]);
  }
  for (var r = 0; r < roles.length; r++) {
    var role = roles[r];
    var row = autoFrame('type/' + role, 'HORIZONTAL', 24, 0);
    row.counterAxisAlignItems = 'CENTER';
    var meta = autoFrame('meta', 'VERTICAL', 2, 0);
    meta.appendChild(label(role, 12, true, v('text.primary')));
    meta.appendChild(label(resolved['type.' + role + '.size'] + ' / ' + resolved['type.' + role + '.line-height'], 11, false, v('text.secondary')));
    row.appendChild(meta);
    var strong = role !== 'body' && role !== 'caption';
    var sample = label('Meeting room AC · 26°C · Điều hoà phòng họp', parseFloat(resolved['type.' + role + '.size']), strong, v('text.primary'));
    bind(sample, 'fontSize', v('type.' + role + '.size'));
    if (!bind(sample, 'lineHeight', v('type.' + role + '.line-height'))) {
      sample.lineHeight = { value: parseFloat(resolved['type.' + role + '.line-height']), unit: 'PIXELS' };
    }
    row.appendChild(sample);
    s.appendChild(row);
  }
  return s;
}

function spaceSection(v, resolved) {
  var s = section('Spacing', v);
  var tokens = NN_DATA.collections.base.tokens;
  for (var i = 0; i < tokens.length; i++) {
    var id = tokens[i].id;
    if (id.indexOf('space.') !== 0) continue;
    var row = autoFrame(id, 'HORIZONTAL', 16, 0);
    row.counterAxisAlignItems = 'CENTER';
    row.appendChild(label(id + '  ' + resolved[id], 12, false, v('text.secondary')));
    var size = parseFloat(resolved[id]);
    if (size > 0) {
      var bar = figma.createRectangle();
      bar.name = 'bar';
      bar.resize(size, 12);
      bar.fills = [solidBound(v('accent.default'))];
      bind(bar, 'width', v(id));
      row.appendChild(bar);
    }
    s.appendChild(row);
  }
  return s;
}

function radiusSection(v, resolved) {
  var s = section('Radius', v);
  var row = autoFrame('radius', 'HORIZONTAL', 24, 0);
  var tokens = NN_DATA.collections.base.tokens;
  for (var i = 0; i < tokens.length; i++) {
    var id = tokens[i].id;
    if (id.indexOf('radius.') !== 0) continue;
    var cell = autoFrame(id, 'VERTICAL', 8, 0);
    var box = figma.createRectangle();
    box.name = 'box';
    box.resize(96, 96);
    box.fills = [solidBound(v('bg.surface-3'))];
    box.strokes = [solidBound(v('border.default'))];
    box.strokeWeight = 1;
    for (var c = 0; c < CORNERS.length; c++) bind(box, CORNERS[c], v(id));
    cell.appendChild(box);
    cell.appendChild(label(id + '  ' + resolved[id], 12, false, v('text.secondary')));
    row.appendChild(cell);
  }
  s.appendChild(row);
  return s;
}

function buildColumn(ctx, theme, platform) {
  var themePlan = ctx.groups.theme;
  var platformPlan = ctx.groups.platform;
  // Variable lookup for this column: in the fallback layout, use the collection that holds this theme/platform.
  function v(id) {
    var plans = [themePlan, platformPlan];
    for (var i = 0; i < plans.length; i++) {
      if (plans[i].multiMode) continue;
      for (var t = 0; t < plans[i].targets.length; t++) {
        var target = plans[i].targets[t];
        if ((target.modes[0] === theme || target.modes[0] === platform) && target.variables[id]) return target.variables[id];
      }
    }
    return ctx.byId[id] || null;
  }
  var resolved = NN_DATA.resolved[theme + '/' + platform];
  var col = autoFrame(theme + ' · ' + platform, 'VERTICAL', 48, 48);
  col.fills = [solidBound(v('bg.canvas'))];
  if (themePlan.multiMode) setExplicitMode(col, themePlan.targets[0].collection, themePlan.targets[0].modeIds[theme]);
  if (platformPlan.multiMode) setExplicitMode(col, platformPlan.targets[0].collection, platformPlan.targets[0].modeIds[platform]);

  var header = autoFrame('header', 'VERTICAL', 6, 0);
  header.appendChild(label(NN_DATA.system.name + ' · ' + theme + ' · ' + platform, 28, true, v('text.primary')));
  header.appendChild(label('Generated from tokens/ by the NamNam Figma plugin. Do not edit by hand: change tokens and re-run the plugin.', 14, false, v('text.secondary')));
  col.appendChild(header);
  col.appendChild(colorSection(v, resolved));
  col.appendChild(typeSection(v, resolved));
  col.appendChild(spaceSection(v, resolved));
  col.appendChild(radiusSection(v, resolved));
  return col;
}

async function renderFoundations(ctx) {
  await loadFonts();
  var page = null;
  for (var i = 0; i < figma.root.children.length; i++) if (figma.root.children[i].name === PAGE_NAME) page = figma.root.children[i];
  if (!page) {
    page = figma.createPage();
    page.name = PAGE_NAME;
  }
  await page.loadAsync();
  while (page.children.length) page.children[0].remove();
  await figma.setCurrentPageAsync(page);

  var root = autoFrame('NamNam Foundations', 'HORIZONTAL', 48, 0);
  page.appendChild(root);
  var platform = NN_DATA.defaults.platform;
  var themes = ctx.groups.theme.multiMode ? NN_DATA.themes : [NN_DATA.defaults.theme];
  for (var t = 0; t < themes.length; t++) root.appendChild(buildColumn(ctx, themes[t], platform));
  figma.viewport.scrollAndZoomIntoView([root]);
  return root;
}

// ------------------------------------------------------------------ Components page

async function freshPage(name) {
  var page = null;
  for (var i = 0; i < figma.root.children.length; i++) if (figma.root.children[i].name === name) page = figma.root.children[i];
  if (!page) {
    page = figma.createPage();
    page.name = name;
  }
  await page.loadAsync();
  while (page.children.length) page.children[0].remove();
  return page;
}

function resolvedDefault(id) {
  return NN_DATA.resolved[NN_DATA.defaults.theme + '/' + NN_DATA.defaults.platform][id];
}

function bindCorners(node, variable) {
  for (var c = 0; c < CORNERS.length; c++) bind(node, CORNERS[c], variable);
}

/*
 * Button: one component per variant x size x state (default, pressed, focused, disabled), every value bound to a
 * component variable, so a token change reaches the design file on the next run. Hover is web only and loading
 * replaces the content with a spinner: both stay in the specimen. Figma has no outline offset: the focus ring is an
 * outside stroke in place of the border.
 */
function buttonComponents(ctx) {
  function cv(path) { return ctx.byId['component.button.' + path] || null; }
  var pressed = parseFloat(resolvedDefault('opacity.state.pressed')) || 0.12;
  var spec = null;
  for (var i = 0; i < NN_DATA.specs.length; i++) if (NN_DATA.specs[i].block === 'button') spec = NN_DATA.specs[i];
  var variants = spec ? spec.modifiers.variant : ['primary'];
  var sizes = spec ? spec.modifiers.size : ['md'];
  var states = ['default', 'pressed', 'focused', 'disabled'];
  var nodes = [];
  for (var v = 0; v < variants.length; v++) {
    for (var st = 0; st < states.length; st++) {
      for (var z = 0; z < sizes.length; z++) {
        var variant = variants[v];
        var size = sizes[z];
        var state = states[st];
        var ghost = variant === 'ghost';
        var disabled = state === 'disabled';
        var c = figma.createComponent();
        c.name = 'variant=' + variant + ', size=' + size + ', state=' + state;
        c.layoutMode = 'HORIZONTAL';
        c.primaryAxisAlignItems = 'CENTER';
        c.counterAxisAlignItems = 'CENTER';
        c.primaryAxisSizingMode = 'AUTO';
        c.counterAxisSizingMode = 'FIXED';
        c.resize(120, parseFloat(resolvedDefault('button.height.' + size)) || 40);
        bind(c, 'height', cv('height.' + size));
        bind(c, 'paddingLeft', cv('padding-x.' + size));
        bind(c, 'paddingRight', cv('padding-x.' + size));
        bind(c, 'itemSpacing', cv('gap'));
        bindCorners(c, cv('radius'));
        var bg = disabled ? cv('disabled.bg') : cv(variant + '.bg');
        var fg = disabled ? cv('disabled.fg') : cv(variant + '.fg');
        var border = disabled ? cv('disabled.border') : cv(variant + '.border');
        c.fills = ghost ? [] : [solidBound(bg)];
        if (state === 'pressed') {
          var layer = solidBound(variant === 'primary' || variant === 'danger' ? cv('state-layer-fill') : fg);
          layer.opacity = pressed;
          c.fills = c.fills.concat([layer]);
        }
        if (state === 'focused') {
          c.strokes = [solidBound(ctx.byId['focus.ring'])];
          c.strokeAlign = 'OUTSIDE';
          bind(c, 'strokeWeight', ctx.byId['stroke.focus']);
        } else if (!ghost) {
          c.strokes = [solidBound(border)];
          c.strokeAlign = 'INSIDE';
          bind(c, 'strokeWeight', cv('border-width'));
        }
        var text = label('Button', parseFloat(resolvedDefault('button.font-size')) || 14, true, fg);
        bind(text, 'fontSize', cv('font-size'));
        if (disabled) bind(text, 'opacity', cv('disabled.opacity'));
        c.appendChild(text);
        c.x = z * 200;
        c.y = (v * states.length + st) * 96;
        nodes.push(c);
      }
    }
  }
  return nodes;
}

/* One sheet per widget spec: what it is, its parts, modifiers and states, and its component variables. */
function specSheet(spec, v) {
  var sheet = autoFrame(spec.name, 'VERTICAL', 8, 24);
  sheet.fills = [solidBound(v('bg.surface-1'))];
  sheet.appendChild(label(spec.name + '  ·  nn-' + spec.block, 18, true, v('text.primary')));
  sheet.appendChild(label(spec.purpose, 13, false, v('text.secondary')));
  if (spec.elements.length) sheet.appendChild(label('Elements: ' + spec.elements.join(', '), 13, false, v('text.primary')));
  var mods = Object.keys(spec.modifiers);
  for (var m = 0; m < mods.length; m++) {
    var values = [].concat(spec.modifiers[mods[m]]);
    sheet.appendChild(label('Modifier ' + mods[m] + ': ' + values.join(' | ') + (spec.defaults[mods[m]] ? '  (default ' + spec.defaults[mods[m]] + ')' : ''), 13, false, v('text.primary')));
  }
  if (spec.states.length) sheet.appendChild(label('States: ' + spec.states.join(', '), 13, false, v('text.primary')));
  var tokens = NN_DATA.collections.component.tokens;
  for (var g = 0; g < spec.tokens.length; g++) {
    var prefix = 'component.' + spec.tokens[g] + '.';
    for (var t = 0; t < tokens.length; t++) {
      if (tokens[t].id.indexOf(prefix) !== 0) continue;
      var row = autoFrame(tokens[t].id, 'HORIZONTAL', 8, 0);
      row.counterAxisAlignItems = 'CENTER';
      if (tokens[t].type === 'color') {
        var swatch = figma.createRectangle();
        swatch.name = 'swatch';
        swatch.resize(16, 16);
        swatch.fills = [solidBound(v(tokens[t].id))];
        swatch.strokes = [solidBound(v('border.default'))];
        row.appendChild(swatch);
      }
      row.appendChild(label(variableName(tokens[t].id) + '  ' + resolvedDefault(publicName(tokens[t].id)), 12, false, v('text.secondary')));
      sheet.appendChild(row);
    }
  }
  return sheet;
}

// ------------------------------------------------------------------ widget component sets

/*
 * A small declarative builder, so each widget below is a description, not drawing code. A value written as a token id
 * ('component.toggle.width', 'text.primary') is bound to its variable; a plain number is a fixed value (used only for
 * sizes the specimen computes, such as the toggle thumb's inset, and for sample widths).
 *   frame: { name, dir: 'H' | 'V', main, cross, gap, padX, padY, pad, w, h, minH, radius, fill, layers: [{ fill, opacity }],
 *            stroke, strokeW, strokeAlign, opacity, grow, stretch, abs: { x, y }, kids: [] }
 *   text:  { text, size, line, strong, color, opacity, grow }
 *   icon:  { icon: 'home', size, color, opacity }: a Material Symbols Rounded glyph when the font is installed, else an
 *          outlined square of the icon's size named icon/<name> (swap it for the glyph).
 */
var ICON_FONT = null;

async function loadIconFont() {
  try {
    await figma.loadFontAsync({ family: 'Material Symbols Rounded', style: 'Regular' });
    ICON_FONT = 'Material Symbols Rounded';
  } catch (err) {
    ICON_FONT = null;
  }
}

function tokenVar(ctx, id) {
  var variable = ctx.byId[id];
  if (!variable && report.missing.indexOf(id) < 0) report.missing.push(id);
  return variable || null;
}

function val(value) {
  if (typeof value === 'number') return value;
  var n = parseFloat(resolvedDefault(publicName(value)));
  return isFinite(n) ? n : 0;
}

function setNum(ctx, node, field, value) {
  node[field] = val(value);
  if (typeof value === 'string') bind(node, field, tokenVar(ctx, value));
}

function paintOf(ctx, id, opacity) {
  var paint = solidBound(tokenVar(ctx, id));
  if (opacity !== undefined) paint.opacity = opacity;
  return paint;
}

function makeText(ctx, s) {
  var t = figma.createText();
  t.fontName = { family: FONT.family, style: s.strong ? FONT.strong : FONT.regular };
  t.characters = s.text;
  t.name = s.name || s.text;
  setNum(ctx, t, 'fontSize', s.size);
  if (s.line) {
    t.lineHeight = { value: val(s.line), unit: 'PIXELS' };
    bind(t, 'lineHeight', tokenVar(ctx, s.line));
  }
  t.fills = [paintOf(ctx, s.color)];
  return t;
}

function makeIcon(ctx, s) {
  if (ICON_FONT) {
    var t = figma.createText();
    t.fontName = { family: ICON_FONT, style: 'Regular' };
    t.characters = s.icon;
    t.name = 'icon/' + s.icon;
    setNum(ctx, t, 'fontSize', s.size);
    t.lineHeight = { value: val(s.size), unit: 'PIXELS' };
    bind(t, 'lineHeight', tokenVar(ctx, s.size));
    t.fills = [paintOf(ctx, s.color)];
    return t;
  }
  var f = figma.createFrame();
  f.name = 'icon/' + s.icon;
  f.resize(val(s.size), val(s.size));
  bind(f, 'width', tokenVar(ctx, s.size));
  bind(f, 'height', tokenVar(ctx, s.size));
  f.fills = [];
  f.strokes = [paintOf(ctx, s.color)];
  f.strokeWeight = 1.5;
  f.strokeAlign = 'INSIDE';
  for (var c = 0; c < CORNERS.length; c++) f[CORNERS[c]] = 4;
  return f;
}

function make(ctx, s, component) {
  var node;
  if (s.text !== undefined) node = makeText(ctx, s);
  else if (s.icon) node = makeIcon(ctx, s);
  else {
    var f = component ? figma.createComponent() : figma.createFrame();
    node = f;
    f.name = s.name || 'frame';
    f.fills = [];
    // resize() fixes both axes: size first, then say which axes hug their content.
    if (s.w !== undefined || s.h !== undefined) {
      f.resize(s.w !== undefined ? val(s.w) : 100, s.h !== undefined ? val(s.h) : 100);
      if (typeof s.w === 'string') bind(f, 'width', tokenVar(ctx, s.w));
      if (typeof s.h === 'string') bind(f, 'height', tokenVar(ctx, s.h));
    }
    if (s.dir) {
      var horizontal = s.dir === 'H';
      f.layoutMode = horizontal ? 'HORIZONTAL' : 'VERTICAL';
      f.primaryAxisAlignItems = s.main || 'MIN';
      f.counterAxisAlignItems = s.cross || (horizontal ? 'CENTER' : 'MIN');
      f.primaryAxisSizingMode = (horizontal ? s.w : s.h) !== undefined ? 'FIXED' : 'AUTO';
      f.counterAxisSizingMode = (horizontal ? s.h : s.w) !== undefined ? 'FIXED' : 'AUTO';
      if (s.gap !== undefined) setNum(ctx, f, 'itemSpacing', s.gap);
      var py = s.padY !== undefined ? s.padY : s.pad;
      var px = s.padX !== undefined ? s.padX : s.pad;
      if (py !== undefined) { setNum(ctx, f, 'paddingTop', py); setNum(ctx, f, 'paddingBottom', py); }
      if (px !== undefined) { setNum(ctx, f, 'paddingLeft', px); setNum(ctx, f, 'paddingRight', px); }
    }
    if (s.minH !== undefined) setNum(ctx, f, 'minHeight', s.minH);
    if (s.radius !== undefined) for (var c = 0; c < CORNERS.length; c++) setNum(ctx, f, CORNERS[c], s.radius);
    var fills = s.fill ? [paintOf(ctx, s.fill)] : [];
    var layers = s.layers || [];
    for (var l = 0; l < layers.length; l++) fills.push(paintOf(ctx, layers[l].fill, layers[l].opacity));
    f.fills = fills;
    if (s.stroke) {
      f.strokes = [paintOf(ctx, s.stroke)];
      f.strokeAlign = s.strokeAlign || 'INSIDE';
      setNum(ctx, f, 'strokeWeight', s.strokeW || 'stroke.border');
    }
    var kids = s.kids || [];
    for (var k = 0; k < kids.length; k++) {
      if (!kids[k]) continue;
      var child = make(ctx, kids[k], false);
      f.appendChild(child);
      if (kids[k].grow) child.layoutGrow = 1;
      if (kids[k].stretch) child.layoutAlign = 'STRETCH';
      if (kids[k].abs) {
        child.layoutPositioning = 'ABSOLUTE';
        child.x = kids[k].abs.x;
        child.y = kids[k].abs.y;
      }
    }
  }
  if (s.opacity !== undefined) setNum(ctx, node, 'opacity', s.opacity);
  return node;
}

/* Every combination of the axes, as 'a=x, b=y' names in the axes' order. */
function combos(axes) {
  var out = [{}];
  var keys = Object.keys(axes);
  for (var i = 0; i < keys.length; i++) {
    var next = [];
    for (var j = 0; j < out.length; j++) {
      for (var k = 0; k < axes[keys[i]].length; k++) {
        var o = {};
        for (var key in out[j]) o[key] = out[j][key];
        o[keys[i]] = axes[keys[i]][k];
        next.push(o);
      }
    }
    out = next;
  }
  return out;
}

function variantName(props) {
  var parts = [];
  for (var key in props) parts.push(key + '=' + props[key]);
  return parts.join(', ');
}

var STATES = ['default', 'pressed', 'focused', 'disabled'];
var STATUS_ICON = { ok: 'check_circle', info: 'info', warning: 'warning', critical: 'error', offline: 'cloud_off' };

function cv(block, path) { return 'component.' + block + '.' + path; }
function pressedLayer(fill) { return [{ fill: fill, opacity: val('opacity.state.pressed') }]; }
function focusRing(s, align) {
  s.stroke = 'focus.ring';
  s.strokeW = 'stroke.focus';
  s.strokeAlign = align || 'INSIDE';
  return s;
}

/* The widgets: each returns { name, note, axes, tree(props) }. Sample copy is English; the specimen pages hold VI. */
var WIDGETS = [
  {
    name: 'Toggle', note: 'checked x state; the hit area is the component frame, the track sits inside it',
    axes: { checked: ['off', 'on'], state: STATES },
    tree: function (p) { return toggleTree(p.checked === 'on', p.state); },
  },
  {
    name: 'Badge', note: 'tone; a count or a short tag',
    axes: { tone: ['neutral', 'accent', 'critical'] },
    tree: function (p) {
      var b = function (x) { return cv('badge', x); };
      return { name: 'badge', dir: 'H', main: 'CENTER', h: b('height'), padX: b('padding-x'), radius: b('radius'), fill: b(p.tone + '.bg'),
        kids: [{ text: p.tone === 'accent' ? 'New' : '3', size: b('font-size'), line: b('height'), strong: true, color: b(p.tone + '.fg') }] };
    },
  },
  {
    name: 'StatusDot', note: 'status; never color alone: the dot always has its words',
    axes: { status: ['ok', 'info', 'warning', 'critical', 'offline'] },
    tree: function (p) {
      var d = function (x) { return cv('status-dot', x); };
      var words = { ok: 'Running', info: 'Updating', warning: 'Filter needs cleaning', critical: 'Above the limit', offline: 'Offline' };
      var strong = p.status === 'warning' || p.status === 'critical';
      return { name: 'status-dot', dir: 'H', gap: d('gap'), kids: [
        { name: 'dot', w: d('size'), h: d('size'), radius: 'radius.pill', fill: d('status.' + p.status) },
        { text: words[p.status], size: d('label-size'), line: d('label-line'), color: strong ? d('status.' + p.status) : d('label-fg') }] };
    },
  },
  {
    name: 'ListItem', note: 'status x state; only the leading icon takes the status color (offline also dims the title)',
    axes: { status: ['none', 'info', 'warning', 'critical', 'offline'], state: ['default', 'pressed', 'focused', 'disabled'] },
    tree: function (p) {
      var li = function (x) { return cv('list-item', x); };
      var none = p.status === 'none';
      var dim = p.state === 'disabled' ? li('disabled-opacity') : undefined;
      var s = { name: 'list-item', dir: 'H', w: 480, minH: li('min-height'), padX: li('padding-x'), padY: li('padding-y'), gap: li('gap'),
        fill: cv('list', 'bg'), layers: p.state === 'pressed' ? pressedLayer('text.primary') : [], kids: [
          { icon: none ? 'thermostat' : STATUS_ICON[p.status], size: li('icon-size'), color: none ? li('icon-fg') : li('status.' + p.status), opacity: dim },
          { name: 'text', dir: 'V', grow: true, opacity: dim, kids: [
            { text: none ? 'Server room' : 'High temperature', size: li('title-size'), line: li('title-line'), color: p.status === 'offline' ? li('status.offline') : 'text.primary' },
            { text: none ? 'Temperature sensor' : 'Server room · 41 °C', size: li('subtitle-size'), line: li('subtitle-line'), color: li('subtitle-fg') }] },
          { text: '14:32', size: li('title-size'), line: li('title-line'), color: li('trailing-fg'), opacity: dim },
          { icon: 'chevron_right', size: li('icon-size'), color: li('trailing-fg'), opacity: dim }] };
      return p.state === 'focused' ? focusRing(s) : s;
    },
  },
  {
    name: 'DeviceCard', note: 'status x control; the surface never changes color, only the status row (ISA-101)',
    axes: { status: ['ok', 'info', 'warning', 'critical', 'offline'], control: ['toggle', 'chevron', 'none'] },
    tree: function (p) {
      var dc = function (x) { return cv('device-card', x); };
      var offline = p.status === 'offline';
      var words = { ok: 'Cooling', info: 'Updating', warning: 'Filter needs cleaning', critical: 'Above the 35 °C limit', offline: 'Offline since 14:30' };
      var strong = p.status === 'warning' || p.status === 'critical';
      var control = p.control === 'toggle' ? toggleTree(true, offline ? 'disabled' : 'default', true)
        : p.control === 'chevron' ? { icon: 'chevron_right', size: dc('chevron-size'), color: dc('meta-fg') } : null;
      return { name: 'device-card', dir: 'V', w: 280, pad: dc('padding'), gap: dc('gap'), radius: dc('radius'), fill: dc('bg'), stroke: dc('border'), kids: [
        { name: 'header', dir: 'H', main: 'SPACE_BETWEEN', stretch: true, gap: dc('gap'), kids: [
          { icon: 'ac_unit', size: dc('icon-size'), color: p.control === 'toggle' && !offline ? dc('icon-on') : dc('icon-off') }, control] },
        { text: 'Air conditioner', size: dc('title-size'), line: dc('title-line'), color: 'text.primary' },
        { name: 'value', dir: 'H', gap: 'space.2xs', cross: 'MAX', kids: [
          { text: '24', size: dc('value-size'), line: dc('value-line'), strong: true, color: offline ? dc('meta-fg') : 'text.primary' },
          { text: '°C', size: dc('unit-size'), line: dc('title-line'), color: dc('meta-fg') }] },
        { name: 'status', dir: 'H', gap: 'space.xs', kids: [
          { name: 'dot', w: dc('dot-size'), h: dc('dot-size'), radius: 'radius.pill', fill: dc('status.' + p.status) },
          { text: words[p.status], size: dc('meta-size'), line: dc('meta-line'), color: strong ? dc('status.' + p.status) : dc('meta-fg') }] }] };
    },
  },
  {
    name: 'SegmentedOption', note: 'selected x state; the parts of a SegmentedControl',
    axes: { selected: ['false', 'true'], state: STATES },
    tree: function (p) { return segmentedOption('Cool', p.selected === 'true', p.state); },
  },
  {
    name: 'SegmentedControl', note: 'a sample: three options on the track, the first selected',
    axes: { options: ['3'] },
    tree: function () {
      var sg = function (x) { return cv('segmented', x); };
      return { name: 'segmented', dir: 'H', pad: sg('inset'), gap: sg('gap'), radius: sg('radius'), fill: sg('track-bg'), stroke: sg('track-border'),
        kids: [segmentedOption('Cool', true, 'default'), segmentedOption('Heat', false, 'default'), segmentedOption('Auto', false, 'default')] };
    },
  },
  {
    name: 'NavItem', note: 'current x state; the parts of a NavRail; the whole item is the tap target',
    axes: { current: ['false', 'true'], state: STATES },
    tree: function (p) { return navItem('home', 'Home', p.current === 'true', p.state, null); },
  },
  {
    name: 'NavRail', note: 'a sample: four destinations, Home current, the alarm count on Alarms',
    axes: { items: ['4'] },
    tree: function () {
      var nr = function (x) { return cv('nav-rail', x); };
      return { name: 'nav-rail', dir: 'V', cross: 'CENTER', pad: nr('padding'), gap: nr('gap'), fill: nr('bg'), stroke: nr('border'), kids: [
        navItem('home', 'Home', true, 'default', null), navItem('notifications', 'Alarms', false, 'default', '3'),
        navItem('devices', 'Devices', false, 'default', null), navItem('settings', 'Settings', false, 'default', null)] };
    },
  },
  {
    name: 'StatusBar', note: 'alarms; the count shows the most severe level, the connection an icon alone while online',
    axes: { alarms: ['none', 'warning', 'critical'] },
    tree: function (p) {
      var sb = function (x) { return cv('status-bar', x); };
      var alarm = p.alarms === 'none' ? null : { name: 'alarms', dir: 'H', gap: sb('item-gap'), padX: sb('item-padding-x'), radius: sb('item-radius'), kids: [
        { icon: p.alarms === 'critical' ? 'error' : 'warning', size: sb('icon-size'), color: sb('status.' + p.alarms) },
        { text: '2', size: sb('text-size'), line: sb('text-line'), color: sb('label-fg') }] };
      return { name: 'status-bar', dir: 'H', w: 1024, h: sb('height'), main: 'SPACE_BETWEEN', padX: sb('padding-x'), fill: sb('bg'), kids: [
        { text: '09:41 · Mon 16 Nov', size: sb('text-size'), line: sb('text-line'), color: sb('fg') },
        { name: 'items', dir: 'H', gap: sb('gap'), kids: [alarm, { icon: 'wifi', size: sb('icon-size'), color: sb('fg') }] }] };
    },
  },
  {
    name: 'Banner', note: 'status; a persistent row at the top of the content',
    axes: { status: ['info', 'warning', 'critical'] },
    tree: function (p) {
      var bn = function (x) { return cv('banner', x); };
      var title = { info: 'Software update ready', warning: 'High humidity · Meeting room A', critical: 'High temperature · Server room' };
      return { name: 'banner', dir: 'H', w: 720, minH: bn('min-height'), padX: bn('padding-x'), padY: bn('padding-y'), gap: bn('gap'), radius: bn('radius'),
        fill: bn('bg'), stroke: bn('border'), kids: [
          { icon: STATUS_ICON[p.status], size: bn('icon-size'), color: bn('status.' + p.status) },
          { text: title[p.status], size: bn('title-size'), line: bn('title-line'), color: bn('fg'), grow: true },
          { text: '14:30', size: bn('meta-size'), line: bn('meta-line'), color: bn('meta-fg') }] };
    },
  },
  {
    name: 'Progress', note: 'state; a determinate bar at 60 %, or its failure',
    axes: { state: ['determinate', 'error'] },
    tree: function (p) {
      var pg = function (x) { return cv('progress', x); };
      var error = p.state === 'error';
      return { name: 'progress', dir: 'V', w: 360, gap: pg('gap'), kids: [
        { name: 'row', dir: 'H', main: 'SPACE_BETWEEN', stretch: true, kids: [
          { text: 'Downloading update', size: pg('label-size'), line: pg('label-line'), color: pg('label-fg') },
          { text: error ? 'Failed' : '60%', size: pg('value-size'), line: pg('value-line'), color: error ? pg('error-fg') : pg('value-fg') }] },
        { name: 'track', dir: 'H', h: pg('track-height'), stretch: true, radius: pg('radius'), fill: pg('track-bg'), stroke: pg('track-border'), kids: [
          { name: 'fill', w: 216, h: pg('track-height'), radius: pg('radius'), fill: error ? pg('error-bg') : pg('fill-bg') }] }] };
    },
  },
  {
    name: 'EmptyState', note: 'kind; empty stays neutral, an error colors the icon only',
    axes: { kind: ['empty', 'error'] },
    tree: function (p) {
      var es = function (x) { return cv('empty-state', x); };
      var error = p.kind === 'error';
      return { name: 'empty-state', dir: 'V', w: 480, cross: 'CENTER', pad: es('padding'), gap: es('gap'), kids: [
        { icon: error ? 'error' : 'devices_off', size: es('icon-size'), color: error ? es('error-fg') : es('icon-fg') },
        { text: error ? 'Could not load the devices' : 'No devices added yet', size: es('title-size'), line: es('title-line'), strong: true, color: es('title-fg') },
        { text: error ? 'Check the connection, then try again.' : 'Add devices from the web app.', size: es('body-size'), line: es('body-line'), color: es('body-fg') }] };
    },
  },
];

/* bare: the track alone (in a card the control's hit area spills into the padding, as in the CSS). */
function toggleTree(on, state, bare) {
  var tg = function (x) { return cv('toggle', x); };
  var side = on ? 'on' : 'off';
  var inset = (val(tg('height')) - val(tg('thumb-size'))) / 2;
  var track = { name: 'track', dir: 'H', main: on ? 'MAX' : 'MIN', w: tg('width'), h: tg('height'), pad: inset, radius: tg('radius'),
    fill: tg(side + '.track-bg'), stroke: tg(side + '.track-border'),
    layers: state === 'pressed' ? pressedLayer(tg(side + '.thumb')) : [], kids: [
      { name: 'thumb', w: tg('thumb-size'), h: tg('thumb-size'), radius: tg('radius'), fill: tg(side + '.thumb') }] };
  if (state === 'focused') focusRing(track, 'OUTSIDE');
  if (bare) { track.opacity = state === 'disabled' ? tg('disabled-opacity') : undefined; return track; }
  return { name: 'toggle', dir: 'H', main: 'CENTER', h: tg('hit-area'), opacity: state === 'disabled' ? tg('disabled-opacity') : undefined, kids: [track] };
}

function segmentedOption(text, selected, state) {
  var sg = function (x) { return cv('segmented', x); };
  var s = { name: 'option', dir: 'H', main: 'CENTER', h: sg('option-height'), padX: sg('padding-x'), gap: sg('icon-gap'), radius: sg('option-radius'),
    fill: selected ? sg('selected.bg') : undefined, layers: state === 'pressed' ? pressedLayer(selected ? sg('selected.state-layer') : sg('state-layer')) : [],
    opacity: state === 'disabled' ? sg('disabled-opacity') : undefined, kids: [
      { text: text, size: sg('font-size'), line: sg('option-height'), color: selected ? sg('selected.fg') : sg('fg') }] };
  return state === 'focused' ? focusRing(s) : s;
}

function navItem(icon, text, current, state, count) {
  var nr = function (x) { return cv('nav-rail', x); };
  var dim = state === 'disabled' ? nr('disabled-opacity') : undefined;
  var badge = count ? { name: 'badge', dir: 'H', main: 'CENTER', h: cv('badge', 'height'), padX: cv('badge', 'padding-x'), radius: cv('badge', 'radius'),
    fill: cv('badge', 'critical.bg'), abs: { x: val(nr('icon-size')) + val(nr('indicator-pad-x')) * 2 - 12, y: -6 }, kids: [
      { text: count, size: cv('badge', 'font-size'), line: cv('badge', 'height'), strong: true, color: cv('badge', 'critical.fg') }] } : null;
  var s = { name: 'nav-item', dir: 'V', main: 'CENTER', cross: 'CENTER', w: val(nr('item-size')) + val(nr('item-extra')), minH: nr('item-size'), gap: nr('gap'), radius: nr('item-radius'), kids: [
    { name: 'indicator', dir: 'H', padX: nr('indicator-pad-x'), padY: nr('indicator-pad-y'), radius: nr('radius'), opacity: dim,
      fill: current ? nr('selected.bg') : undefined, layers: state === 'pressed' ? pressedLayer(current ? nr('selected.state-layer') : nr('state-layer')) : [], kids: [
        { icon: icon, size: nr('icon-size'), color: current ? nr('selected.fg') : nr('fg') }, badge] },
    { text: text, size: nr('label-size'), line: nr('label-line'), strong: current, color: current ? nr('selected.label') : nr('fg'), opacity: dim }] };
  return state === 'focused' ? focusRing(s) : s;
}

/* One component set per widget, laid out in a grid: the first axis down, the others across. */
function widgetSet(ctx, w, parent) {
  var list = combos(w.axes);
  var keys = Object.keys(w.axes);
  var across = 1;
  for (var i = 1; i < keys.length; i++) across *= w.axes[keys[i]].length;
  var nodes = [];
  var widths = [];
  var heights = [];
  for (var n = 0; n < list.length; n++) {
    var c = make(ctx, w.tree(list[n]), true);
    c.name = variantName(list[n]);
    nodes.push(c);
    widths.push(c.width || 0);
    heights.push(c.height || 0);
  }
  var cellW = Math.max.apply(null, widths.concat([40])) + 32;
  var cellH = Math.max.apply(null, heights.concat([24])) + 32;
  for (var m = 0; m < nodes.length; m++) {
    nodes[m].x = (m % across) * cellW;
    nodes[m].y = Math.floor(m / across) * cellH;
  }
  var set = figma.combineAsVariants(nodes, parent);
  set.name = w.name;
  return set;
}

async function renderComponents(ctx) {
  function v(id) { return ctx.byId[id] || null; }
  var page = await freshPage(COMPONENTS_PAGE);
  // New nodes land on the current page: build the components where they will live.
  await figma.setCurrentPageAsync(page);
  var root = autoFrame('NamNam Components', 'VERTICAL', 48, 48);
  root.fills = [solidBound(v('bg.canvas'))];
  page.appendChild(root);

  var header = autoFrame('header', 'VERTICAL', 6, 0);
  header.appendChild(label(NN_DATA.system.name + ' · Components', 28, true, v('text.primary')));
  header.appendChild(label('Generated from tokens/ and the widget specs by the NamNam Figma plugin. Do not edit by hand: change the source and re-run the plugin.', 14, false, v('text.secondary')));
  root.appendChild(header);

  var buttons = section('Button', v);
  buttons.appendChild(label('variant x state (rows) x size (columns); every value bound to a variable', 13, false, v('text.secondary')));
  root.appendChild(buttons);
  var set = figma.combineAsVariants(buttonComponents(ctx), buttons);
  set.name = 'Button';

  await loadIconFont();
  for (var w = 0; w < WIDGETS.length; w++) {
    var holder = section(WIDGETS[w].name, v);
    holder.appendChild(label(WIDGETS[w].note + (ICON_FONT ? '' : '; icons are placeholders: install Material Symbols Rounded and re-run'), 13, false, v('text.secondary')));
    root.appendChild(holder);
    widgetSet(ctx, WIDGETS[w], holder);
  }

  var sheets = section('Widget specs', v);
  var row = autoFrame('sheets', 'HORIZONTAL', 24, 0);
  row.counterAxisAlignItems = 'MIN';
  for (var i = 0; i < NN_DATA.specs.length; i++) row.appendChild(specSheet(NN_DATA.specs[i], v));
  sheets.appendChild(row);
  root.appendChild(sheets);
  return root;
}

// ------------------------------------------------------------------ main

async function run() {
  figma.notify('NamNam: syncing variables…');
  var ctx = await syncVariables();
  await renderFoundations(ctx);
  await renderComponents(ctx);
  var parts = [report.created + ' created', report.updated + ' updated'];
  if (report.retyped) parts.push(report.retyped + ' recreated (type changed)');
  if (report.unresolved.length) parts.push(report.unresolved.length + ' unresolved aliases');
  if (report.fallback.length) parts.push('one collection per mode (plan limit): ' + report.fallback.join(', '));
  if (report.bindingFailures) parts.push(report.bindingFailures + ' bindings fell back to fixed values');
  if (report.missing.length) parts.push(report.missing.length + ' missing tokens: ' + report.missing.slice(0, 5).join(', '));
  return 'NamNam: variables ' + parts.join(', ') + '. Foundations and Components pages regenerated.';
}

if (typeof module !== 'undefined' && module.exports) {
  // Node test harness (tools/figma-plugin/test-sync.mjs) drives the plugin with a fake figma API.
  module.exports = { run: run, report: report };
} else {
  run().then(
    function (message) { figma.closePlugin(message); },
    function (err) { figma.closePlugin('NamNam sync failed: ' + (err && err.message ? err.message : String(err))); }
  );
}
