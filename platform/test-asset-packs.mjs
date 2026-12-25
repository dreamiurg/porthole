import {test} from 'node:test';
import assert from 'node:assert/strict';
import {compilePacks, packHeader} from './asset-packs.mjs';

function bank(name, ...entries) {
  let offset = 0;
  const blocks = entries.map(text => {
    const length = Buffer.byteLength(text);
    const block = {offset, length};
    offset += length;
    return block;
  });
  return {name, blocks, bytes: Buffer.from(entries.join(''))};
}

test('reordered sprites and edits produce sorted runs and sequential literals', () => {
  const old = bank('old', 'oak', 'trunk', 'pine', 'sun', 'cloud');
  const forest = bank('forest', 'fog', 'sun', 'cloud', 'fir', 'oak', 'tree', 'pine', 'rain');
  const {parts: [p], files} = compilePacks([forest], [old]);
  const [d] = p.deltas;
  assert.deepEqual(d.copies, [
    {dest: 3, source: 12, bytes: 8},
    {dest: 14, source: 0, bytes: 3},
    {dest: 21, source: 8, bytes: 4},
  ]);
  assert.equal(files.get(d.id).toString(), 'fogfirtreerain');
  assert(files.get(p.id).equals(forest.bytes));
  assert.equal(d.baseBytes, old.bytes.length);
  assert.equal(files.size, 2);
});

test('a split from an installed bundle needs no download for reusable parts', () => {
  const old = bank('old', 'header', 'bird', 'egg', 'nest');
  const animals = bank('animals', 'nest', 'bird', 'egg');
  const {parts, files} = compilePacks([animals], [old]);
  const [d] = parts[0].deltas;
  assert.equal(d.bytes, 0);
  assert.deepEqual(d.copies, [{dest: 0, source: 13, bytes: 4}, {dest: 4, source: 6, bytes: 7}]);
  assert(!files.has(d.id));
  assert.match(packHeader(parts, 'forest'), /, 0, part0Copies0, 2}/);
});

test('adding a level preserves cached IDs and chooses the smallest available delta first', () => {
  const ocean = bank('ocean', 'reef', 'boat');
  const desert = bank('desert', 'sand', 'sun', 'wind');
  const dune = bank('dune', 'sand', 'sunrise');
  const oldDesert = bank('older', 'sand', 'sun', 'cloud');
  const {parts: [first]} = compilePacks([ocean]);
  const {parts: [same, next]} = compilePacks([ocean, desert], [ocean, dune, oldDesert]);
  assert.deepEqual(same, first);
  assert.deepEqual(next.deltas.map(d => d.bytes), [4, 7]);
  assert.equal(next.id, next.digest.slice(0, 16));
});

test('out-of-bounds and overlapping ranges cannot become trusted firmware instructions', () => {
  const bad = bank('tiles', 'left', 'right');
  const good = bank('level', 'top', 'right');
  bad.blocks[1].offset++;
  assert.throws(() => compilePacks([good], [bad]), /asset block/);
  bad.blocks[1].offset -= 2;
  assert.throws(() => compilePacks([bad]), /overlapping/);
});
