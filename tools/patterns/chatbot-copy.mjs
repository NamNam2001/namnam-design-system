// Mirror the web catalog with ASCII dots for Montserrat's missing ellipsis. Run with --write after editing bot.* strings.
import { readFileSync, writeFileSync } from 'node:fs';
import assert from 'node:assert/strict';
import vm from 'node:vm';

const window = {};
vm.runInNewContext(readFileSync(new URL('../../design/specimen/components/widgets.js', import.meta.url), 'utf8'), {
  window,
});
const { en, vi } = window.NN.MESSAGES;
// Native-only setup copy, kept in the same generated EN/VI catalog.
const setup = {
  'scanning': { en: 'Scanning for Wi-Fi...', vi: 'Đang quét Wi-Fi...' },
  'networks': { en: 'Wi-Fi networks', vi: 'Mạng Wi-Fi' },
  'none': { en: 'No networks found', vi: 'Không tìm thấy mạng' },
  'refresh': { en: 'Refresh', vi: 'Làm mới' },
  'advanced': { en: 'Advanced', vi: 'Nâng cao' },
  'other': { en: 'Other network', vi: 'Mạng khác' },
  'name': { en: 'Network name', vi: 'Tên mạng' },
  'secret': { en: 'Password', vi: 'Mật khẩu' },
  'server': { en: 'Server URL', vi: 'URL máy chủ' },
  'show': { en: 'Show', vi: 'Hiện' },
  'hide': { en: 'Hide', vi: 'Ẩn' },
  'connect': { en: 'Connect', vi: 'Kết nối' },
  'next': { en: 'Next', vi: 'Tiếp' },
  'apply': { en: 'Save', vi: 'Lưu' },
  'open': { en: 'Open', vi: 'Mở' },
  'secured': { en: 'Secured', vi: 'Bảo mật' },
  'optional': { en: 'Password (optional)', vi: 'Mật khẩu (tùy chọn)' },
  'space': { en: 'Space', vi: 'Dấu cách' },
};
for (const [key, pair] of Object.entries(setup)) {
  en['bot.' + key] = pair.en;
  vi['bot.' + key] = pair.vi;
}
const keys = Object.keys(en).filter((k) => k.startsWith('bot.'));
const literal = (text) =>
  'u8' +
  JSON.stringify(text.replaceAll('…', '...')).replace(/[^\x00-\x7f]/g, (c) => '\\u' + c.charCodeAt(0).toString(16).padStart(4, '0'));
const name = (key) => 'BOT_' + key.slice(4).toUpperCase();
const out = [
  '/* Generated from widgets.js by tools/patterns/chatbot-copy.mjs --write. */',
  '#pragma once',
  'typedef enum {',
  ...keys.map((k) => '    ' + name(k) + ','),
  '} bot_key_t;',
  'static const char *const bot_copy[][2] = {',
  ...keys.map((k) => '    {' + literal(en[k]) + ', ' + literal(vi[k]) + '},'),
  '};',
  '',
].join('\n');
const file = new URL('../../ui-embedded/app/nn_chat_copy.h', import.meta.url);
if (process.argv.includes('--write')) writeFileSync(file, out);
assert.equal(readFileSync(file, 'utf8').replaceAll('\r\n', '\n'), out, 'Regenerate chatbot copy');
console.log('ok   chatbot copy: ' + keys.length + ' EN/VI pairs');
