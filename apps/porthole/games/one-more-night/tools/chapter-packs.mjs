// Run after pack-card.mjs. Arguments are retained releases (ISL2 files or
// individual chapter data files). They only affect download size on upgrades.
import assert from 'node:assert/strict';
import {readFileSync, mkdirSync, writeFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {crc32, inflateSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import {compilePacks, packHeader} from '../../../../../platform/asset-packs.mjs';
import {cards} from './cards.mjs';
import {pages} from './north-pages.mjs';

const app = fileURLToPath(new URL('../../../', import.meta.url));
const out = app + 'build/host/island-parts/';
const stride = 22 * 12;

// The first strip starts immediately after the index. The writer emits each
// compressed block once, at its first reference, even across chapter boundaries.
function index(bytes) {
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
  return {blocks, end, cut};
}

function split(bytes) {
  const {blocks, end, cut} = index(bytes);
  const header = readFileSync(new URL('../cards.h', import.meta.url), 'utf8');
  assert(header.includes('LAYOUT = ' + bytes.readUInt32LE(4) + 'u;'), 'stale card layout');
  assert.equal(end, 16 + (cards.length + pages.length) * stride);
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
  const blocks = bytes.toString('latin1', 0, 4) === 'ISL2' ? index(bytes).blocks : streams(bytes);
  return {name, bytes, blocks};
}

const bytes = readFileSync(app + 'build/host/island.bin');
const inputs = split(bytes);
assert(Buffer.concat(inputs.map(p => p.bytes)).equals(bytes));
const {parts, files} = compilePacks(inputs, process.argv.slice(2).map(previous));
const digest = createHash('sha256').update(bytes).digest('hex');
const id = digest.slice(0, 16);
const tag = 'island-parts-' + id;
const header = packHeader(parts, 'island') + `namespace island {
inline constexpr uint32_t PACK_BYTES = ${bytes.length};
inline constexpr char PACK_ID[] = "${id}";
inline constexpr char RELEASE_TAG[] = "${tag}";
inline constexpr assets::Blob combined{PACK_ID, PACK_BYTES, {
  ${digest.match(/../g).map(h => '0x' + h).join(', ')}
}};
}
`;
mkdirSync(out, {recursive: true});
for (const [id, data] of files) writeFileSync(out + id + '.bin', data);
writeFileSync(app + 'os/island_parts.h', header);
console.log(tag);
for (const p of parts) {
  console.log('%s %s.bin %d', p.name, p.id, p.bytes);
  for (const d of p.deltas) console.log('  from', d.base, d.bytes ? d.id + '.bin' : 'local', d.bytes);
}
