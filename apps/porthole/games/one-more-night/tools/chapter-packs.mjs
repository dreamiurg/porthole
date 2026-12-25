// Run after pack-card.mjs. Arguments are retained releases (ISL2/ISL3 files or
// individual chapter data files). They only affect download size on upgrades.
import assert from 'node:assert/strict';
import {readFileSync, mkdirSync, writeFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {crc32, inflateSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import {compilePacks, packHeader} from '../../../../../platform/asset-packs.mjs';
import {cards} from './cards.mjs';
import {pages} from './north-pages.mjs';
import {compact} from './strip-bank.mjs';

const app = fileURLToPath(new URL('../../../', import.meta.url));
const args = process.argv.slice(2);
const compress = args[0] === '--compact';
// The published pictures under a new layout ID, for a change to message text or positions alone.
const restamp = args[0] === '--restamp';
if (compress || restamp) args.shift();
const out = app + (compress || restamp ? 'build/host/island-compact-parts/' : 'build/host/island-parts/');
const stride = 22 * 12;

// The first strip starts immediately after the index. The writer emits each
// compressed block once, at its first reference, even across chapter boundaries.
function index(bytes) {
  if (bytes.toString('latin1', 0, 4) === 'ISL3') return directory(bytes);
  const end = bytes.readUInt32LE(16);
  assert(bytes.toString('latin1', 0, 4) === 'ISL2' && bytes.readUInt32LE(8) === bytes.length &&
         end > 16 && end < bytes.length && (end - 16) % stride === 0, 'invalid ISL2 container');
  assert.equal(bytes.readUInt32LE(12), crc32(bytes.subarray(16, end)), 'damaged ISL2 index');
  const blocks = [], seen = new Map();
  let cursor = end, cut;
  for (let i = 16; i < end; i += 12) {
    if (i === 16 + cards.length * stride) cut = cursor;
    const offset = bytes.readUInt32LE(i), length = bytes.readUInt32LE(i + 4);
    if (!offset && !length) continue;
    if (seen.has(offset)) {
      assert.equal(seen.get(offset), length);
      continue;
    }
    assert(length && offset === cursor && offset + length <= bytes.length, 'invalid ISL2 block');
    blocks.push({offset, length});
    seen.set(offset, length);
    cursor += length;
  }
  assert.equal(cursor, bytes.length);
  return {blocks, end, cut, count: (end - 16) / stride};
}

// The first chapter refers only to its own contiguous prefix of the streams.
function directory(bytes) {
  const end = bytes.readUInt32LE(16), n = bytes.readUInt32LE(20);
  const refs = 24 + 6 * n, count = (end - refs) / 44;
  assert(n && n <= 65535 && Number.isInteger(count) && count >= cards.length &&
         bytes.readUInt32LE(8) === bytes.length && end < bytes.length, 'invalid ISL3 directory');
  assert.equal(bytes.readUInt32LE(12), crc32(bytes.subarray(16, end)), 'damaged ISL3 index');
  let last = 0;
  for (let pos = refs; pos < refs + 44 * cards.length; pos += 2)
    last = Math.max(last, bytes.readUInt16LE(pos));
  assert(last && last <= n);
  const blocks = [];
  let offset = end;
  for (let i = 0; i < n; ++i) {
    const next = bytes.readUInt32LE(24 + 4 * i);
    assert(next > offset && next <= bytes.length);
    blocks.push({offset, length: next - offset});
    offset = next;
  }
  assert.equal(offset, bytes.length);
  return {blocks, end, count, cut: bytes.readUInt32LE(20 + last * 4)};
}

const layout = Number(readFileSync(new URL('../cards.h', import.meta.url), 'utf8').match(/LAYOUT = (\d+)u;/)[1]);

function split(bytes) {
  const {blocks, end, cut, count} = index(bytes);
  assert.equal(bytes.readUInt32LE(4), layout, 'stale card layout');
  assert.equal(count, cards.length + pages.length);
  const data = (name, start, stop) => ({
    name, bytes: bytes.subarray(start, stop),
    blocks: blocks.filter(b => b.offset >= start && b.offset < stop)
                  .map(b => ({offset: b.offset - start, length: b.length})),
  });
  return [{name: 'index', bytes: bytes.subarray(0, end), blocks: []},
          data('Portugal', end, cut), data('Iceland', cut, bytes.length)];
}

// A standalone data file is a sequence of zlib streams without the ISL2
// offsets. Walk the streams, but compare their original compressed bytes.
function streams(bytes) {
  const blocks = [];
  for (let offset = 0; offset < bytes.length;) {
    const {engine} = inflateSync(bytes.subarray(offset), {info: true, maxOutputLength: 480 * 480 * 2});
    const length = engine.bytesWritten;
    assert(length > 0);
    blocks.push({offset, length});
    offset += length;
  }
  return blocks;
}

function previous(name) {
  const bytes = readFileSync(name);
  const blocks = /^ISL[23]$/.test(bytes.toString('latin1', 0, 4)) ? index(bytes).blocks : streams(bytes);
  return {name, bytes, blocks};
}

// The original capture and its split files depict exactly the same pages.
const capture = readFileSync(app + 'build/host/island.bin');
if (restamp) {
  assert.equal(capture.toString('latin1', 0, 4), 'ISL3', 'join the published parts first');
  capture.writeUInt32LE(layout, 4);   // outside the index CRC
}
const bytes = compress ? compact(capture, [cards.length, cards.length + pages.length]) : capture;
const key = data => createHash('sha256').update(data).digest('hex').slice(0, 16);
const fallback = compress ? split(capture).map(p =>
  `  {{"${key(p.bytes)}", ${p.bytes.length}, {}}, nullptr, 0},`).join('\n') : '';
const inputs = split(bytes);
assert(Buffer.concat(inputs.map(p => p.bytes)).equals(bytes));
const {parts, files} = compilePacks(inputs, args.map(previous));
const digest = createHash('sha256').update(bytes).digest('hex');
const id = digest.slice(0, 16);
const tag = 'island-parts-' + id;
const header = packHeader(parts, 'island') + `namespace island {
${fallback ? `inline constexpr assets::Part original[] = {
${fallback}
};
inline constexpr assets::Bundle prior{"island", original, ${inputs.length}};
inline constexpr char PRIOR_ID[] = "${key(capture)}";` : `inline constexpr assets::Bundle prior{};
inline constexpr char PRIOR_ID[] = "";`}
inline constexpr uint32_t PACK_BYTES = ${bytes.length};
inline constexpr char PACK_ID[] = "${id}";
inline constexpr char RELEASE_TAG[] = "${tag}";
inline constexpr assets::Blob combined{PACK_ID, PACK_BYTES, {
  ${digest.match(/../g).map(h => '0x' + h).join(', ')}
}};
}
`;
mkdirSync(out, {recursive: true});
if (compress || restamp) writeFileSync(app + 'build/host/island-compact.bin', bytes);
for (const [id, data] of files) writeFileSync(out + id + '.bin', data);
writeFileSync(app + 'os/island_parts.h', header);
console.log(tag);
for (const p of parts) {
  console.log('%s %s.bin %d', p.name, p.id, p.bytes);
  for (const d of p.deltas) console.log('  from', d.base, d.bytes ? d.id + '.bin' : 'local', d.bytes);
}
