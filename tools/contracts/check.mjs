/** Checks the schema-derived C model and exercises the specimen transport without browser dependencies. */
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { readFileSync, writeFileSync } from 'node:fs';
import { covers } from '../fonts/glyphs.mjs';
import '../../design/contracts/mock-transport.js';

const schema = JSON.parse(readFileSync(new URL('../../design/contracts/panel-data.schema.json', import.meta.url), 'utf8'));
const header = new URL('../../ui-embedded/core/nn_model.h', import.meta.url);
const refName = (ref) => ref.slice('#/$defs/'.length);
const snake = (name) => name.replace(/([a-z0-9])([A-Z])/g, '$1_$2').toLowerCase();
const modelType = (name) => `nn_model_${snake(name)}_t`;
const constant = (name) => `NN_MODEL_${snake(name).toUpperCase()}`;

function generateHeader() {
  const emitted = new Set();
  function typeOf(rule) {
    if (Array.isArray(rule.type)) return typeOf({ ...rule, type: rule.type[0] });
    if (rule.$ref) {
      const name = refName(rule.$ref);
      assert(emitted.has(name), `C definition must precede its reference to ${name}`);
      return modelType(name);
    }
    if (rule.type === 'integer') return (rule.minimum ?? rule.const ?? -1) >= 0 ? 'uint64_t' : 'int64_t';
    const scalar = { boolean: 'bool', number: 'float', string: 'const char *' }[rule.type];
    assert(scalar, `Unsupported C model type: ${JSON.stringify(rule)}`);
    return scalar;
  }

  const digest = createHash('sha256').update(JSON.stringify(schema)).digest('hex');
  const lines = [
    '/* Generated from design/contracts/panel-data.schema.json by tools/contracts/check.mjs.',
    ` * Schema SHA-256: ${digest}`,
    ' * Text and array storage are borrowed. Optional fields are read only when has_* is true.',
    ' * Adapters enforce schema bounds and cross-field rules before handing records to consumers. */',
    '#ifndef NN_MODEL_H', '#define NN_MODEL_H', '',
    '#include <stdbool.h>', '#include <stddef.h>', '#include <stdint.h>', '',
  ];
  for (const [name, rule] of Object.entries(schema.$defs)) {
    if (rule.enum) {
      lines.push('typedef enum {', ...rule.enum.map((value) => `    ${constant(name + '_' + value)},`),
        `} ${modelType(name)};`, '');
    } else if (rule.type === 'object') {
      const fields = [];
      for (const [key, property] of Object.entries(rule.properties)) {
        const field = snake(key);
        if (!rule.required.includes(key) || property.type?.includes('null')) fields.push(`    bool has_${field};`);
        if ('const' in property) lines.push(`#define ${constant(name + '_' + key)} ${JSON.stringify(property.const)}`);
        if (property.type === 'array') {
          const item = typeOf(property.items);
          fields.push(item.endsWith('*') ? `    ${item}const *${field};` : `    const ${item} *${field};`, `    size_t ${field}_count;`);
        } else {
          const type = typeOf(property);
          fields.push(`    ${type}${type.endsWith('*') ? '' : ' '}${field};`);
        }
      }
      lines.push('typedef struct {', ...fields, `} ${modelType(name)};`, '');
    } else lines.push(`typedef ${typeOf(rule)}${rule.type === 'string' ? '' : ' '}${modelType(name)};`, '');
    emitted.add(name);
  }
  return [...lines, '#endif /* NN_MODEL_H */', ''].join('\n');
}

const expected = generateHeader();
if (process.argv.includes('--write-header')) writeFileSync(header, expected);
assert.equal(readFileSync(header, 'utf8').replaceAll('\r\n', '\n'), expected,
  'C model drifted from the schema. Review the schema change and run node tools/contracts/check.mjs --write-header.');
console.log(`ok   data contract sync: ${Object.keys(schema.$defs).length} schema definitions match nn_model.h`);

// Validate fixtures and event examples against the keywords used by this contract.
function matches(rule, data) {
  if (rule.$ref) {
    const name = refName(rule.$ref);
    const valid = matches(schema.$defs[name], data);
    if (valid && name === 'LocalizedText') {
      return Object.values(data).every((value) => value === value.normalize('NFC') && [...value].every(covers));
    }
    return valid;
  }
  if (Array.isArray(rule.type)) {
    return rule.type.some((type) => matches({ ...rule, type }, data));
  }
  if (rule.type === 'null') return data === null;
  if (rule.type === 'string' && ([...String(data)].length < rule.minLength ||
      [...String(data)].length > rule.maxLength)) return false;
  if (rule.type === 'array' && data?.length > rule.maxItems) return false;
  if ('const' in rule && rule.const !== data) return false;
  if (rule.enum && !rule.enum.includes(data)) return false;
  if (rule.type === 'integer' && !Number.isSafeInteger(data)) return false;
  if (rule.type === 'number' && !Number.isFinite(data)) return false;
  if ((rule.type === 'boolean' || rule.type === 'string') && typeof data !== rule.type) return false;
  if (rule.pattern && !new RegExp(rule.pattern).test(data)) return false;
  if (data < rule.minimum || data > rule.maximum) return false;
  if (rule.type === 'array' && (!Array.isArray(data) || !data.every((item) => matches(rule.items, item)))) return false;
  if (rule.type === 'object' && (!data || typeof data !== 'object' || Array.isArray(data))) return false;
  if (rule.properties) {
    const keys = Object.keys(data);
    if (keys.length < rule.minProperties || keys.length > rule.maxProperties) return false;
    if (rule.required?.some((key) => !Object.hasOwn(data, key))) return false;
    for (const key of keys) {
      if (Object.hasOwn(rule.properties, key)) {
        if (!matches(rule.properties[key], data[key])) return false;
      } else if (rule.additionalProperties === false) return false;
      if (rule.dependentRequired?.[key]?.some((other) => !Object.hasOwn(data, other))) return false;
    }
  }
  return !rule.oneOf || rule.oneOf.filter((option) => matches(option, data)).length === 1;
}

let checks = 0;
function equal(actual, expected, label) {
  assert.deepEqual(actual, expected, label);
  checks++;
}
function valid(record) {
  equal(matches(schema, record), true, `Invalid contract record: ${JSON.stringify(record)}`);
}

let clock = 1800000000000;
const jobs = new Map();
const events = [];
const log = [];
const confirmed = {};
const options = {
  now: () => clock, receive: (event) => { valid(event); events.push(event); }, log, confirmed,
  schedule: (callback, delay) => { jobs.set(callback, clock + delay); return callback; },
  cancel: (callback) => jobs.delete(callback),
};
function advance(ms) {
  clock += ms;
  for (const [job, at] of [...jobs]) {
    if (at <= clock && jobs.delete(job)) job();
  }
}
const mock = globalThis.NNMockTransport.create(options);
valid(mock.snapshot);
const ids = mock.snapshot.areas.flatMap(({ devices }) => devices.map(({ id }) => id));
equal(new Set(ids).size, ids.length, 'device IDs unique across areas');
for (const area of mock.snapshot.areas) {
  equal(area.devices.some(({ id, reported }) => id === area.primaryDeviceId && !!reported.reading), true, 'primary reading exists');
}
const id = 'warehouse.fan';
const fan = mock.snapshot.areas.at(-1).devices.find((device) => device.id === id);
valid(mock.command(id, { power: true }));
equal(mock.commandView(id), { desired: { power: true }, state: 'pending' }, 'pending intent');
equal(fan.reported.controls.power, false, 'pending preserves reported value');
equal(mock.command(id, { power: false }), null, 'same-device command is serialized');
advance(900);
equal(events.at(-1).state, 'ack', 'acknowledgment');
equal(fan.reported.controls.power, true, 'ack updates latest report');
for (const [outcome, delay] of [['error', 900], ['timeout', 2700]]) {
  valid(mock.command(id, { power: false }, outcome));
  advance(delay - 1);
  equal(mock.commandView(id).state, 'pending', `${outcome} waits for its deadline`);
  advance(1);
  equal(events.at(-1).state, outcome, `${outcome} recorded`);
  equal(fan.reported.controls.power, true, `${outcome} preserves reported value`);
}
valid(mock.command(id, { power: false }));
mock.simulate({ type: 'link', up: false, at: clock });
mock.setControllerLocked(true);
equal(events.at(-1).state, 'offline', 'loss cancels pending');
mock.simulate({ type: 'link', up: true, at: clock });
mock.setControllerLocked(false);
advance(2700);
equal(fan.reported.controls.power, true, 'late completion cannot commit after offline');
mock.setDeviceAvailable(id, false);
valid(mock.command(id, { power: false }));
equal(events.at(-1).state, 'offline', 'device outage rejects new requests');
mock.setDeviceAvailable(id, true);
valid(mock.command(id, { level: 30 }));
equal(events.at(-1).state, 'error', 'unsupported property rejected');
equal(mock.command(id, { power: 2 }), null, 'invalid property type rejected');
equal(mock.command(id, { power: false, level: 20 }), null, 'one property per command');

mock.report(id, { at: clock, controls: { power: false } });
mock.report(id, { at: clock - 1, controls: { power: true } });
equal(fan.reported.controls.power, false, 'stale report ignored');
const sensor = mock.snapshot.areas[0].devices[0];
mock.simulate({ type: 'raise', key: 'temperature', at: clock });
const raise = events.at(-1);
equal([raise.areaId, raise.deviceId, sensor.reported.reading.temperature],
  ['server-room', sensor.id, 41], 'typed alarm location and reading');
mock.simulate({ type: 'raise', key: 'filter', at: clock });
mock.simulate({ type: 'info', title: { en: 'Fan resumed', vi: 'Quạt chạy lại' }, icon: 'mode_fan', at: clock });
equal(events.at(-1).kind, 'info', 'informational record follows the alarm boundary');
mock.simulate({ type: 'clear', key: 'temperature', at: clock });
equal(sensor.reported.reading.temperature, 24, 'reading recovers independently of alarm acknowledgment');
mock.noteAcknowledgment(raise.id, clock);
const restored = globalThis.NNMockTransport.create(options);
for (const event of restored.history()) valid(event);
valid(restored.snapshot);
equal(restored.snapshot.areas[2].devices[1].reported.reading.text.en, 'Clogged', 'reload restores a text reading');
equal(restored.snapshot.areas.at(-1).devices.at(-1).reported.controls.power, false, 'reload restores confirmed control');
const legacy = globalThis.NNMockTransport.create({ now: () => clock, on: { 'server-room.crac': false } });
equal(legacy.snapshot.areas[0].devices[2].reported.controls.power, false, 'legacy power override, including false');
valid(mock.command('server-room.crac', { mode: 'cool' }));
valid(mock.command('meeting-a.light', { level: 50 }));
advance(900);
equal(confirmed['server-room.crac'].controls.mode, 'cool', 'HVAC mode updates the report');
equal(confirmed['meeting-a.light'].controls.level, 50, 'light dimmer updates the report');
valid({ type: 'report', deviceId: 'meeting-a.co2', reported: { at: clock, reading: { co2: 800 } } });
equal(matches(schema, { ...raise, deviceId: undefined }), false, 'device ID must be a string when present');
equal(matches(schema, { type: 'alarm', kind: 'raise', at: clock, id: raise.id }), false, 'raise requires alarm detail');
equal(matches(schema.$defs.Reading, { humidity: 101 }), false, 'percentage limit enforced');
const video = { id: 'coffeeVN001', title: 'Coffee', channel: 'Kitchen Notes', duration_s: 213, live: false, thumb: 'video-1' };
equal(matches(schema.$defs.VideoItem, video), true, 'VOD item with a HAL image handle');
equal(matches(schema.$defs.VideoItem, { ...video, duration_s: null, live: true }), true, 'Live item has nullable duration');
equal(matches(schema.$defs.VideoItem, { ...video, id: 'short' }), false, 'Video ID length is enforced');
valid({ type: 'MEDIA_OPEN', kind: 'yt', id: video.id, source_rect: { x: 16, y: 120, width: 240, height: 135 } });
valid({ type: 'MEDIA_SEEK_REL', delta_ms: -10000 });
equal(matches(schema, { type: 'MEDIA_SEEK_REL', delta_ms: -1000 }), false, 'Relative seek uses 10 second steps');
valid({ type: 'MEDIA_CHANNEL_STEP', step: 1 });
equal(matches(schema, { type: 'MEDIA_CHANNEL_STEP', step: 0 }), false, 'Channel step uses a signed direction');
const channel = { id: 'vtv1', name: 'VTV1', group: 'VTV', number: 1, logo: 'logo-1', now: 'News' };
equal(matches(schema.$defs.Channel, channel), true, 'Programme times are optional');
equal(matches(schema.$defs.Channel, { ...channel, now_start_s: 1792850000, now_end_s: null }), true, 'A programme may have an unknown end');
equal(matches(schema.$defs.Channel, { ...channel, now_start_s: '21:15' }), false, 'Programme times are UTC seconds');
const programme = { title: 'News', start_s: 1792850000, end_s: null };
equal(matches(schema.$defs.TvSchedule, { id: 'vtv1', items: [programme] }), true, 'The last programme may have no end');
equal(matches(schema.$defs.TvSchedule, { id: 'vtv1', items: Array(13).fill(programme) }), false, 'A schedule has at most 12 items');
const level = { ready: true, value: 35, min: 0, max: 100, step: 5, pending: false };
equal(matches(schema.$defs.MediaDevice, { now_s: null, utc_offset_minutes: 420, online: true, volume: level, muted: false,
  brightness: { ...level, ready: false } }), true, 'The clock may be unknown');
equal(matches(schema.$defs.TvState, { favorites: ['vtv1'], last_id: null, sleep_minutes: 30, sleep_end_s: 1792852000 }), true, 'TV state');
for (const intent of [{ type: 'MEDIA_TUNE', id: 'vtv1' }, { type: 'MEDIA_LAST_CHANNEL', id: 'vtv1' },
  { type: 'MEDIA_FAVORITE', id: 'vtv1', favorite: true }, { type: 'MEDIA_VOLUME', value: 40 }, { type: 'MEDIA_MUTE', muted: true },
  { type: 'MEDIA_BRIGHTNESS', value: 80 }, { type: 'MEDIA_SLEEP', minutes: 30 }, { type: 'MEDIA_SCHEDULE', id: 'vtv1' },
  { type: 'MEDIA_QUICK_CONTROLS' }]) valid(intent);
equal(matches(schema.$defs.VideoTopics, { topics: [{ id: 'music', title: 'Music' }] }), true, 'The host names the topics');
equal(matches(schema.$defs.VideoTopics, { topics: Array(9).fill({ id: 'music', title: 'Music' }) }), false, 'At most 8 topics');
equal(matches(schema.$defs.VideoTopic, { id: '@recent', title: 'Recent' }), false, 'The recent list is not a topic of the host');
equal(matches(schema.$defs.VideoState, { autoplay: true, previous: false, next: true }), true, 'State of the queue');
const notice = { kind: 'next', title: 'Coffee', position_ms: 0, seconds: 5 };
equal(matches(schema.$defs.MediaNotice, notice), true, 'A notice counts down');
equal(matches(schema.$defs.MediaNotice, { ...notice, kind: 'later' }), false, 'Kinds of notice are fixed');
for (const intent of [{ type: 'MEDIA_TOPIC', topic: '' }, { type: 'MEDIA_TOPIC', topic: '@recent' }, { type: 'MEDIA_TOPIC', topic: 'music' },
  { type: 'MEDIA_VIDEO_STEP', step: -1 }, { type: 'MEDIA_PLAY', id: video.id }, { type: 'MEDIA_NEXT_LIST', id: video.id },
  { type: 'MEDIA_AUTOPLAY', on: false }, { type: 'MEDIA_CANCEL_NEXT' }, { type: 'MEDIA_STILL_WATCHING' }]) valid(intent);
equal(matches(schema, { type: 'MEDIA_VIDEO_STEP', step: 2 }), false, 'One video at a time');
equal(matches(schema, { type: 'MEDIA_PLAY', id: '' }), false, 'A video is played by its id');
equal(matches(schema, { type: 'MEDIA_TUNE', id: '' }), false, 'A channel is tuned by its id');
equal(matches(schema, { type: 'MEDIA_VOLUME', value: 101 }), false, 'Volume is a percentage');
valid({ kind: 'tv', id: 'vtv1', state: 'playing', position_ms: 0, duration_ms: null, buffering: false, error_code: null });

console.log(`ok   data contract transport: ${checks} fixture, lifecycle and validation checks`);
