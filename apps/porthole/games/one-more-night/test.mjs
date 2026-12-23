import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

const rules = readFileSync(new URL('chapter.js', import.meta.url), 'utf8');
const {start, restore, turn, swap, record, travel, goal, leads, scenes, follow} = runInNewContext(rules + '\nchapter', {});

const land=readFileSync(new URL('land.js',import.meta.url),'utf8');
const atlas=readFileSync(new URL('atlas.js',import.meta.url),'utf8');
const {globe,names,atlasHit}=runInNewContext(land+'\n'+atlas+'\n({...omnLand,atlasHit})');

test('Crimea and the mainland select Ukraine on the globe', () => {
  const runs=Buffer.from(globe.runs,'base64');
  const map=new Uint8Array(globe.width*globe.height);
  let p=0;
  for (let i=0;i<runs.length;i+=2) {
    map.fill(runs[i+1],p,p+runs[i]);
    p+=runs[i];
  }
  assert.equal(p,map.length);
  function country(lon,lat) {
    const row=Math.floor((90-lat)*globe.height/180);
    const column=Math.floor((180+lon)*globe.width/360);
    const id=map[row*globe.width+column];
    assert.equal(atlasHit([id],0,0),names[id] ? id : 0);
    return names[id];
  }
  for (const [lon,lat] of [[30.52,50.45],[34.10,44.95],[33.52,44.61],[36.47,45.36],[34.17,44.50],[37.80,48.0],[39.3,48.5]]) {
    assert.equal(country(lon,lat),'Ukraine',lon+', '+lat);
  }
  assert.equal(country(34,43),'Ocean');
  assert.equal(country(40,56),null);
});

test('a surf tap follows a single shore and never wraps onto another row', () => {
  const ids=new Uint8Array(240*240);
  const ua=names.indexOf('Ukraine');
  ids[239]=ua;
  assert.equal(atlasHit(ids,0,1),0);
  assert.equal(atlasHit(ids,239,1),ua);
  ids[478]=names.indexOf('Poland');
  assert.equal(atlasHit(ids,239,1),0);
});

test('a turned tile keeps its angle through a swap and a break', () => {
  const trip = start();
  const piece=trip.order[0];
  turn(trip, 0);
  const angle=trip.tiles[0];
  swap(trip,0,2);
  const next = restore(JSON.stringify(trip));
  assert.equal(next.order[2],piece);
  assert.equal(next.tiles[2],angle);
});

test('the whale needs correct positions and angles, then the picture stays put', () => {
  const next = start();
  for (let i = 0; i < 4; i++) for (let j = 0; j < 4 && next.tiles[i]; j++) turn(next, i);
  assert.ok(!next.clues.includes('tile'));
  for (let i=0;i<4;i++) swap(next,i,next.order.indexOf(i));
  assert.ok(next.clues.includes('tile'));
  turn(next, 2);
  swap(next,0,3);
  assert.equal(next.tiles.join(''), '0000');
  assert.equal(next.order.join(''), '0123');
});

test('a legacy puzzle keeps its positions and a bad order cannot strand a trip', () => {
  const trip=start();
  record(trip,'letter');
  trip.scene='tiles';
  trip.tiles=[0,1,2,0];
  delete trip.order;
  assert.equal(restore(JSON.stringify(trip)).order.join(''),'0123');
  trip.order=[0,0,2,9];
  const next=restore(JSON.stringify(trip));
  assert.equal(next.clues.join(),'letter');
  assert.equal(next.order.join(''),'0123');
  assert.equal(next.tiles.join(''),'0120');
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
  trip.scene='help';
  trip.pages={help:1e20,menu:1,globe:52,journal:3,photo:1,letter:1e12};
  assert.deepEqual({...restore(JSON.stringify(trip)).pages},{photo:1});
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
        if (['journal','resume','+paint'].includes(to)) continue;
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

test('round story pages resume across the journal and an old save still opens', () => {
  const before = start();
  delete before.pages;
  const trip = restore(JSON.stringify(before));
  follow(trip,'letter');
  travel(trip,'lisbon');
  trip.pages.lisbon = 1;
  follow(trip,'menu');
  follow(trip,'journal');
  const next = restore(JSON.stringify(trip));
  follow(next,'resume');
  assert.equal(next.scene,'lisbon');
  assert.equal(next.pages.lisbon,1);
  assert.equal(next.clues.join(),'letter');
  travel(next,'horta');
  assert.equal(Object.keys(next.pages).length,0);
  assert.equal(next.clues.join(),'letter');
});

test('a journal lead opens the workshop and Resume returns to its puzzle', () => {
  const trip = start();
  for (const page of ['letter','menu','journal']) follow(trip,page);
  follow(trip,leads[goal(trip)][2]);
  assert.equal(trip.scene,'studio');
  for (const page of ['tiles','menu','resume']) follow(trip,page);
  assert.equal(trip.scene,'tiles');
});

test('walking out of a shop returns to the street without replaying its introduction', () => {
  const trip = start();
  follow(trip,'letter');
  travel(trip,'lisbon');
  trip.pages.lisbon = 1;
  follow(trip,'cafe');
  trip.pages.cafe = 1;
  travel(trip,'lisbon');
  assert.deepEqual({...trip.pages},{lisbon:1});
  travel(trip,'horta');
  travel(trip,'lisbon');
  assert.deepEqual(Object.keys(trip.pages),[]);
});

test('resuming from map notes goes straight to the interrupted story page', () => {
  for (const route of [['menu','globe'],['atlantic','globe']]) {
    const trip = start();
    follow(trip,'letter');
    trip.pages.arrival = 1;
    for (const stop of route) follow(trip,stop);
    trip.pages.globe = 1;
    follow(trip,scenes(trip).globe.options.at(-1)[1]);
    assert.equal(trip.scene,'letter');
    assert.equal(trip.pages.arrival,1);
    assert.deepEqual([...trip.trail],['arrival']);
  }
});

test('the picture match can be retried and solved without reading the diary', () => {
  const trip = start();
  for (const id of ['letter','tile','boat','mural']) record(trip,id);
  follow(trip,'report');
  const choose = town => follow(trip,scenes(trip)[trip.scene].options.find(([name])=>name===town)[1]);
  choose('Madalena');
  assert.equal(goal(trip),'report');
  choose('Horta');
  assert.equal(goal(trip),'finished');
  assert.equal(trip.clues.length,5);
});

test('saves on the old ferry question resume at the photo match with their evidence', () => {
  const trip = start();
  trip.clues=['letter','tile','balcony','mural'];
  trip.trail=['lisbon','report','explain'];
  trip.scene='revisit';
  const next=restore(JSON.stringify(trip));
  assert.equal(next.scene,'report');
  assert.deepEqual([...next.trail],['lisbon']);
  assert.equal(goal(next),'report');
  assert.equal(next.clues.length,4);
});

test('each story card fits one short reading break including revisits', () => {
  const trip = start();
  for (const clue of ['','letter','tile','pennant','boat','balcony','mural','solved','tart']) {
    if (clue) record(trip,clue);
    for (const [id,page] of Object.entries(scenes(trip))) {
      const words = [page.body,page.voice,page.note].filter(Boolean).join(' ').split(/\s+/);
      assert.ok(words.length <= 18, id+' requires '+words.length+' words');
    }
  }
});
