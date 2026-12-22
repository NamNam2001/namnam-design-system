// Mirror the web catalog with ASCII dots for Montserrat's missing ellipsis. Run with --write after editing bot.* strings.
import { readFileSync, writeFileSync } from 'node:fs';
import assert from 'node:assert/strict';
import vm from 'node:vm';

const window = {};
vm.runInNewContext(readFileSync(new URL('../../design/specimen/components/widgets.js', import.meta.url), 'utf8'), {
  window,
});
const { en, vi } = window.NN.MESSAGES;
const keys = Object.keys(en).filter((k) => k.startsWith('bot.') || k.startsWith('desk.'));
const literal = (text) =>
  'u8' +
  JSON.stringify(text.replaceAll('…', '...')).replace(/[^\x00-\x7f]/g, (c) => '\\u' + c.charCodeAt(0).toString(16).padStart(4, '0'));
const name = (key) => key.replace('.', '_').toUpperCase();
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
