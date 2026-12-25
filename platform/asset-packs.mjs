// Offline compiler for asset_pack.h. Games supply their own block boundaries.
// Offsets in a part or base are relative to that file, never to a virtual volume.
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';

const sha = bytes => createHash('sha256').update(bytes).digest('hex');

function inspect({name, bytes, blocks}) {
  assert(Buffer.isBuffer(bytes) && bytes.length && bytes.length <= 0x7fffffff, 'invalid asset size');
  let end = 0;
  const records = blocks.map(({offset, length}) => {
    assert(Number.isInteger(offset) && offset >= end && Number.isInteger(length) &&
           length > 0 && offset + length <= bytes.length, 'invalid or overlapping asset block');
    end = offset + length;
    return {offset, length, key: sha(bytes.subarray(offset, end))};
  });
  const digest = sha(bytes);
  return {name, id: digest.slice(0, 16), digest, bytes, records};
}

function indexBase(input) {
  const base = inspect(input);
  base.locations = new Map(base.records.map(r => [r.key, r.offset]));
  return base;
}

function copyRuns(part, base) {
  const runs = [];
  for (const {offset: dest, length, key} of part.records) {
    const source = base.locations.get(key);
    if (source === undefined) continue;
    const prev = runs.at(-1);
    if (prev && prev.dest + prev.bytes === dest && prev.source + prev.bytes === source) {
      prev.bytes += length;
    } else {
      runs.push({dest, source, bytes: length});
    }
  }
  return runs;
}

// Every gap between copy runs is filled from a single sequential download.
function literals(bytes, runs) {
  let cursor = 0;
  const chunks = [];
  for (const run of runs) {
    chunks.push(bytes.subarray(cursor, run.dest));
    cursor = run.dest + run.bytes;
  }
  chunks.push(bytes.subarray(cursor));
  return Buffer.concat(chunks);
}

function verify(part, base, runs, data) {
  const result = Buffer.alloc(part.bytes.length);
  let dest = 0, source = 0;
  for (const run of runs) {
    source += data.copy(result, dest, source, source + run.dest - dest);
    dest = run.dest + base.bytes.copy(result, run.dest, run.source, run.source + run.bytes);
  }
  source += data.copy(result, dest, source);
  assert(source === data.length && result.equals(part.bytes), 'asset reconstruction mismatch');
}

function publish(files, bytes, key = sha(bytes).slice(0, 16)) {
  if (bytes.length) {
    assert(!files.has(key) || files.get(key).equals(bytes), 'asset ID collision');
    files.set(key, bytes);
  }
  return key;
}

function compilePart(part, bases, files) {
  const deltas = [];
  publish(files, part.bytes, part.id);
  for (const base of bases) {
    if (base.id === part.id) continue;  // Already cached by content ID.
    const copies = copyRuns(part, base);
    if (!copies.length) continue;
    const data = literals(part.bytes, copies);
    verify(part, base, copies, data);
    deltas.push({base: base.id, baseBytes: base.bytes.length, id: publish(files, data),
                 bytes: data.length, copies});
  }
  deltas.sort((a, b) => a.bytes - b.bytes || a.base.localeCompare(b.base));
  return {name: part.name, id: part.id, bytes: part.bytes.length, digest: part.digest, deltas};
}

export function compilePacks(inputs, previous = []) {
  assert(inputs.reduce((n, p) => n + p.bytes.length, 0) <= 0x7fffffff, 'bundle exceeds signed SD offsets');
  const files = new Map();
  const bases = previous.map(indexBase);
  assert(new Set(bases.map(b => b.id)).size === bases.length, 'duplicate asset base');
  const parts = inputs.map(input => compilePart(inspect(input), bases, files));
  assert(parts.length && new Set(parts.map(p => p.id)).size === parts.length, 'empty or duplicate parts');
  return {parts, files};
}

function deltaTable(prefix, deltas, lines) {
  const rows = [];
  for (const [i, d] of deltas.entries()) {
    const name = prefix + 'Copies' + i;
    lines.push('inline constexpr assets::Copy ' + name + '[] = {');
    for (const r of d.copies) lines.push(`  {${r.dest}, ${r.source}, ${r.bytes}},`);
    lines.push('};');
    rows.push(`  {"${d.base}", ${d.baseBytes}, "${d.id}", ${d.bytes}, ${name}, ${d.copies.length}},`);
  }
  lines.push('inline constexpr assets::Delta ' + prefix + 'Deltas[] = {', ...rows, '};');
}

export function packHeader(parts, namespace) {
  assert(/^[A-Za-z][A-Za-z0-9_]*$/.test(namespace));
  const lines = ['// Generated with platform/asset-packs.mjs. Do not edit.',
    '#pragma once', '#include "asset_pack.h"', 'namespace ' + namespace + ' {'];
  const rows = [];
  for (const [i, p] of parts.entries()) {
    assert(/^[a-zA-Z0-9_-]+$/.test(p.name));
    const prefix = 'part' + i;
    const count = p.deltas.length;
    if (count) deltaTable(prefix, p.deltas, lines);
    const digest = p.digest.match(/../g).map(h => '0x' + h);
    rows.push(`  // ${p.name}`, `  {{"${p.id}", ${p.bytes}, {`,
              '    ' + digest.slice(0, 16).join(', ') + ',',
              '    ' + digest.slice(16).join(', '),
              `  }}, ${count ? prefix + 'Deltas' : 'nullptr'}, ${count}},`);
  }
  return [...lines, 'inline constexpr assets::Part parts[] = {', ...rows, '};', '}', ''].join('\n');
}
