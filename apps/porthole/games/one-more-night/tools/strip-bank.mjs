// Lossless post-pass over the captured ISL2 strips. The two streams for a
// shared row are independent, so a cold read never follows a chain of deltas.
import assert from 'node:assert/strict';
import {crc32, deflateSync, inflateSync} from 'node:zlib';

const row = 960, bytes = 48 * row, span = 32, spans = bytes / span;
const allSpans = Uint16Array.from({length: spans}, (_, i) => i);
const maskBytes = spans / 8, slots = 22;
const zip = data => deflateSync(data, {level: 9});
const padded = n => Buffer.alloc(Math.ceil(n / row) * row);

function sample(raw) {
  const key = [];
  for (let pos = 16; pos < bytes; pos += 94) key.push(raw.readUInt16LE(pos));
  return Uint16Array.from(key);
}

// Sampled similarity only ranks candidates. Every shared span must match exactly.
function closest(groups, key) {
  let best = key.length * 0.32, winner;
  for (const group of groups) {
    let score = 0;
    for (let i = 0; i < key.length; ++i) if (group.key[i] === key[i]) ++score;
    if (score > best) { winner = group; best = score; }
  }
  return winner;
}

function intersection(group, raw) {
  const common = group.shared.filter(i => {
    const start = i * span;
    return raw.compare(group.raw, start, start + span, start, start + span) === 0;
  });
  // Don't sacrifice an existing group's shared area for a poor match.
  const min = group.members.length === 1 ? spans * 0.40 : group.shared.length * 0.90;
  return common.length >= min ? common : null;
}

function classify(groups, block) {
  const raw = inflateSync(block.zip, {maxOutputLength: bytes});
  assert.equal(raw.length, bytes);
  const key = sample(raw);
  const group = closest(groups, key);
  const shared = group && intersection(group, raw);
  if (shared) {
    group.members.push({block, raw});
    group.shared = shared;
  } else {
    groups.push({key, raw, members: [{block, raw}], shared: allSpans});
  }
}

function variant(raw, mask, count) {
  const data = padded((spans - count) * span);
  let dest = 0;
  for (let i = 0; i < spans; ++i) {
    if (mask[i >> 3] & (1 << (i & 7))) continue;
    raw.copy(data, dest, i * span, i * span + span);
    dest += span;
  }
  return zip(data);
}

function share({members, raw, shared}) {
  if (members.length < 2 || shared.length === spans) return;
  const data = padded(maskBytes + shared.length * span);
  for (const [j, i] of shared.entries()) {
    data[i >> 3] |= 1 << (i & 7);
    raw.copy(data, maskBytes + j * span, i * span, i * span + span);
  }
  const common = {zip: zip(data), meta: shared.length};
  const patches = members.map(m => variant(m.raw, data, shared.length));
  let original = 0, packed = common.zip.length;
  for (const [i, {block}] of members.entries()) {
    // Limit bytes read on a cold miss. Don't split tiny changes across files.
    if (common.zip.length + patches[i].length > block.zip.length * 1.05) return;
    original += block.zip.length;
    packed += patches[i].length;
  }
  // A second read and fewer unchanged bytes for upgrades must pay for themselves.
  if (original - packed < 2048 || packed > original * 0.75) return;
  // Put one variant on each side of the common bytes to allow a single SD read.
  common.neighbor = members[1].block;
  for (const [i, {block}] of members.entries()) {
    block.common = common;
    block.zip = patches[i];
  }
}

function serialize(layout, refs) {
  const streams = [];
  function add(block) {
    if (!block) return 0;
    if (!block.id) {
      block.id = streams.push(block);
      if (block.common) block.meta = add(block.common);
      if (block.neighbor) add(block.neighbor);
    }
    return block.id;
  }
  const ids = refs.map(add);
  const n = streams.length;
  assert(n && n <= 65535, 'too many distinct streams');
  const index = Buffer.alloc(24 + 6 * n + 2 * ids.length);
  index.write('ISL3');
  index.writeUInt32LE(layout, 4);
  index.writeUInt32LE(index.length, 16);
  index.writeUInt32LE(n, 20);
  let end = index.length;
  for (const [i, block] of streams.entries()) {
    end += block.zip.length;
    index.writeUInt32LE(end, 24 + 4 * i);
    index.writeUInt16LE(block.meta, 24 + 4 * n + i * 2);
  }
  for (const [i, id] of ids.entries()) index.writeUInt16LE(id, 24 + 6 * n + 2 * i);
  index.writeUInt32LE(end, 8);
  index.writeUInt32LE(crc32(index.subarray(16)), 12);
  return Buffer.concat([index, ...streams.map(b => b.zip)]);
}

function checkInput(input, count) {
  const end = input.readUInt32LE(16);
  assert(input.toString('latin1', 0, 4) === 'ISL2' && input.readUInt32LE(8) === input.length);
  assert.equal(end, 16 + count * slots * 12);
  assert.equal(input.readUInt32LE(12), crc32(input.subarray(16, end)));
  return end;
}

export function compact(input, boundaries) {
  const end = checkInput(input, boundaries.at(-1));
  const refs = [], seen = new Map();
  let cursor = end;
  for (const last of boundaries) {
    const groups = Array.from({length: 10}, () => []);
    for (let i = refs.length; i < last * slots; ++i) {
      const pos = 16 + i * 12;
      const start = input.readUInt32LE(pos), size = input.readUInt32LE(pos + 4);
      const words = input.readUInt32LE(pos + 8);
      if (!start && !size && !words) { refs.push(null); continue; }
      let block = seen.get(start);
      if (!block) {
        assert(start === cursor && size && start + size <= input.length);
        cursor += size;
        block = {zip: input.subarray(start, cursor), meta: i % slots === 21 ? words / 480 : 0};
        seen.set(start, block);
        if (i % 11 < 10 && words * 2 === bytes && size >= 1024) classify(groups[i % 11], block);
      }
      refs.push(block);
    }
    for (const row of groups) for (const group of row) share(group);
  }
  assert.equal(cursor, input.length);
  return serialize(input.readUInt32LE(4), refs);
}
