import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

const rules = readFileSync(new URL('chapter.js', import.meta.url), 'utf8');
const {start, restore, turn, record, travel, goal, scenes} = runInNewContext(rules + '\nchapter', {});

test('tile turns survive a break, and solving the panel fixes the pattern', () => {
  const trip = start();
  turn(trip, 0);
  const next = restore(JSON.stringify(trip));
  assert.deepEqual(next.tiles, trip.tiles);
  for (let i = 0; i < 4; i++) for (let j = 0; j < 4 && next.tiles[i]; j++) turn(next, i);
  assert.ok(next.clues.includes('tile'));
  turn(next, 2);
  assert.equal(next.tiles.join(''), '0000');
});

test('a detour and the return crossing preserve the evidence and do not duplicate the stamp', () => {
  const trip = start();
  record(trip, 'letter');
  record(trip, 'tile');
  travel(trip, 'madalena');
  travel(trip, 'horta');
  record(trip, 'boat');
  record(trip, 'boat');
  assert.equal(goal(trip), 'mural');
  record(trip, 'mural');
  travel(trip, 'lisbon');
  const next = restore(JSON.stringify(trip));
  assert.equal(next.visited.join(), 'lisbon,madalena,horta');
  assert.equal(next.clues.join(), 'letter,tile,boat,mural');
  assert.equal(goal(next), 'report');
});

test('balcony is an equal route and a completed chapter stays complete', () => {
  const trip = start();
  for (const id of ['tile', 'balcony', 'mural', 'letter', 'solved']) record(trip,id);
  travel(trip, 'horta');
  assert.equal(goal(restore(JSON.stringify(trip))), 'finished');
  assert.equal(restore('{"tiles":null}').scene, 'arrival');
  assert.equal(restore('{').scene, 'arrival');
});

test('a damaged page or back link never prevents loading a valid trip', () => {
  const trip = start();
  record(trip,'letter');
  trip.scene='constructor';
  trip.trail=['journal','__proto__'];
  const next=restore(JSON.stringify(trip));
  assert.equal(next.scene,'lisbon');
  assert.equal(next.clues.join(),'letter');
  trip.scene='photo';
  assert.equal(restore(JSON.stringify(trip)).trail.join(),'journal');
});

test('sightseeing before opening the letter neither spoils nor skips the case', () => {
  const trip = start();
  travel(trip,'madalena');
  const pages = scenes(trip);
  for (const id of ['madalena','ferry','horta','harbour']) {
    const {body,voice,note}=pages[id];
    assert.doesNotMatch([body,voice,note].join(' '), /photograph|Inês|star|father/i);
  }
  assert.ok(!pages.madalena.options.some(([,to])=>to==='deckhand'));
  travel(trip,'horta');
  travel(trip,'lisbon');
  assert.equal(trip.scene,'arrival');
  assert.equal(trip.clues.length,0);
});

test('every story choice has a destination, both before and after discoveries', () => {
  const trip=start();
  for (const clue of ['','letter','tile','pennant','boat','balcony','mural','solved']) {
    if (clue) record(trip,clue);
    const pages=scenes(trip);
    for (const [id,page] of Object.entries(pages)) {
      for (const [label,to] of page.options) {
        if (['journal','back','+paint'].includes(to)) continue;
        const key=to.startsWith('@') ? to.slice(1) : to;
        assert.ok(Object.hasOwn(pages,key), id+' / '+label+' goes nowhere');
        if (to.startsWith('@')) {
          const next={...trip,visited:[...trip.visited]};
          travel(next,key);
          assert.equal(restore(JSON.stringify(next)).place,key);
        }
      }
    }
  }
});
