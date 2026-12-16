#!/usr/bin/env node
/**
 * The characters every embedded text font must contain (PLAYBOOK §13.1).
 *
 * This is the subset handed to lv_font_conv when the product font is converted for LVGL, and the set that
 * `npm run lint` (rule: glyphs) checks UI copy against, so a string never shows a missing glyph on the panel.
 * Vietnamese ships at launch, so all 134 precomposed Vietnamese letters are included, not only the ones today's
 * copy happens to use: device and room names are typed by users.
 *
 *   node tools/fonts/glyphs.mjs      prints the set as lv_font_conv ranges (-r)
 */
import { fileURLToPath } from 'node:url';

// Material Symbols Rounded, FILL 0, GRAD 0, wght 500. PUA glyphs belong to the icon face.
export const WEATHER_ICONS = {
  'clear-day': 0xf157,
  'clear-night': 0xf159,
  'partly-cloudy': 0xf172,
  cloudy: 0xf15c,
  fog: 0xe818,
  rain: 0xf176,
  'heavy-rain': 0xf61f,
  thunderstorm: 0xebdb,
  snow: 0xe2cd,
};

export const GLYPH_GROUPS = [
  { name: 'Basic Latin', ranges: [[0x20, 0x7e]] },
  {
    name: 'Vietnamese letters',
    // Latin-1 (32) + Latin Extended-A (8) + Latin Extended-B (4) + Latin Extended Additional (90) = 134
    chars: 'ÀÁÂÃÈÉÊÌÍÒÓÔÕÙÚÝàáâãèéêìíòóôõùúýĂăĐđĨĩŨũƠơƯư',
    ranges: [[0x1ea0, 0x1ef9]],
  },
  // Only what UI copy uses (plus typographic quotes for names in messages); every glyph costs flash.
  { name: 'Symbols in UI copy', chars: '°·…–—×−‘’“”' },
];

/** Every code point in the set, sorted. */
export function codepoints() {
  const set = new Set();
  for (const group of GLYPH_GROUPS) {
    for (const [from, to] of group.ranges ?? []) for (let cp = from; cp <= to; cp++) set.add(cp);
    for (const ch of group.chars ?? '') set.add(ch.codePointAt(0));
  }
  return [...set].sort((a, b) => a - b);
}

const COVERED = new Set(codepoints());

/** True when the embedded font subset has this character. */
export const covers = (ch) => COVERED.has(ch.codePointAt(0));

/** The set as lv_font_conv ranges: consecutive code points merged, e.g. "0x20-0x7E,0xB0,0xB7". */
export function lvFontConvRanges() {
  const hex = (cp) => `0x${cp.toString(16).toUpperCase()}`;
  const out = [];
  const cps = codepoints();
  for (let i = 0; i < cps.length; ) {
    let j = i;
    while (j + 1 < cps.length && cps[j + 1] === cps[j] + 1) j++;
    out.push(i === j ? hex(cps[i]) : `${hex(cps[i])}-${hex(cps[j])}`);
    i = j + 1;
  }
  return out.join(',');
}

if (process.argv[1] && fileURLToPath(import.meta.url) === process.argv[1]) {
  if (process.argv[2] === '--weather-icons') {
    console.log(Object.values(WEATHER_ICONS).map(cp => `0x${cp.toString(16)}`).join(','));
  } else {
    console.log(`${codepoints().length} glyphs`);
    console.log(lvFontConvRanges());
  }
}
