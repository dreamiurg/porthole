import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

import {crc32, deflateSync, inflateSync} from 'node:zlib';
import {compact} from './tools/strip-bank.mjs';

test('compact strips preserve every pixel, including changes outside the similarity sample', () => {
  const pixels = Buffer.alloc(480 * 48 * 2);
  for (let i = 0; i < pixels.length; i += 4) pixels.writeUInt32LE(Math.imul(i, 2654435761) >>> 0, i);
  const other = Buffer.from(pixels);
  other[0] ^= 255;
  other[other.length - 1] ^= 255;
  const index = Buffer.alloc(16 + 2 * 22 * 12);
  index.write('ISL2');
  let offset = index.length;
  const strips = [pixels, other].map((raw, i) => {
    const zip = deflateSync(raw), at = 16 + i * 22 * 12;
    index.writeUInt32LE(offset, at);
    index.writeUInt32LE(zip.length, at + 4);
    index.writeUInt32LE(raw.length / 2, at + 8);
    offset += zip.length;
    return zip;
  });
  index.writeUInt32LE(offset, 8);
  index.writeUInt32LE(crc32(index.subarray(16)), 12);
  const input = Buffer.concat([index, ...strips]);
  const out = compact(input, [2]);
  assert(out.length < input.length * 0.6);
  const n = out.readUInt32LE(20);
  const meta = id => out.readUInt16LE(24 + 4 * n + 2 * (id - 1));
  const end = id => out.readUInt32LE(id ? 20 + 4 * id : 16);
  const stream = id => inflateSync(out.subarray(end(id - 1), end(id)));
  for (const [i, want] of [pixels, other].entries()) {
    const id = out.readUInt16LE(24 + n * 6 + i * 44);
    const base = stream(meta(id)), patch = stream(id);
    const got = Buffer.alloc(pixels.length);
    let a = 180, b = 0;
    for (let j = 0; j < 1440; ++j) {
      if (base[j >> 3] & (1 << (j & 7))) { base.copy(got, j * 32, a, a + 32); a += 32; }
      else { patch.copy(got, j * 32, b, b + 32); b += 32; }
    }
    assert(got.equals(want));
  }
  assert.equal(compact(input, [1, 2]).readUInt32LE(20), 2, 'chapters can update separately');
  input[20] ^= 1;
  assert.throws(() => compact(input, [2]));
});

const rules = readFileSync(new URL('chapter.js', import.meta.url), 'utf8');
const {start, restore, turn, swap, record, travel, back, goal, leads, scenes, follow, intro} = runInNewContext(rules + '\nchapter', {});

const land=readFileSync(new URL('land.js',import.meta.url),'utf8');
const atlas=readFileSync(new URL('atlas.js',import.meta.url),'utf8');
const {globe,names,atlasHit,atlasGlide}=runInNewContext(land+'\n'+atlas+'\n({...omnLand,atlasHit,atlasGlide})');

test('the street characters change pose on the pixel grid and use only defined ink', () => {
  const draw=runInNewContext(readFileSync(new URL('street.js',import.meta.url),'utf8')+'\nstreetLife');
  function pixels(art,frame) {
    const marks=[];
    draw({
      save(){}, restore(){}, scale(){},
      translate(x,y){marks.push(x,y);},
      fillRect(x,y,w,h){
        assert.match(this.fillStyle,/^#[a-f0-9]{6}([a-f0-9]{2})?$/);
        assert.ok([x,y,w,h].every(Number.isInteger));
        marks.push(x,y,this.fillStyle);
      },
    },art,frame);
    return marks;
  }
  for (const art of ['alfama:0','coast:0','port:0']) {
    assert.notDeepEqual(pixels(art,14),pixels(art,40));
  }
});

test('a flick turns the globe on a very little, at any frame rate', () => {
  for (const frame of [8,16,68]) {
    const glide=atlasGlide();
    for (let i=0;i<20;i++) glide.follow(-frame,0,frame);
    let turned=0, ms=0;
    for (;glide.moving();ms+=frame) turned+=glide.step(frame)[0];
    assert.ok(Math.abs(turned-10.1)<.1, frame+' ms frames: '+turned);
    assert.ok(ms<500+frame);
    for (let i=0;i<20;i++) glide.follow(-frame,0,frame);
    for (let still=0;still<200;still+=frame) glide.follow(0,0,frame);
    assert.ok(!glide.fast() && glide.step(1000)[0]<.2);
  }
});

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
  assert.equal(goal(trip), 'window');
  assert.equal(scenes(trip).caught.options[0][1], 'balcony');
  assert.ok(scenes(trip).harbour.options.every(([,to])=>to!=='paint'));
  follow(trip,leads[goal(trip)][2]);
  assert.equal(trip.scene,'balcony');
  record(trip, 'balcony');
  assert.equal(goal(trip), 'mural');
  assert.equal(scenes(trip).harbour.options[0][1], 'paint');
  record(trip, 'mural');
  travel(trip, 'lisbon');
  const next = restore(JSON.stringify(trip));
  assert.equal(next.visited.join(), 'lisbon,madalena,horta');
  assert.equal(next.clues.join(), 'letter,tile,boat,balcony,mural');
  assert.equal(goal(next), 'report');
});

test('the balcony works without the boat and a completed chapter stays complete', () => {
  const trip = start();
  for (const id of ['tile', 'balcony', 'mural', 'letter', 'solved']) record(trip,id);
  travel(trip, 'horta');
  assert.equal(goal(restore(JSON.stringify(trip))), 'finished');
  assert.equal(restore('{"tiles":null}').scene, 'arrival');
  assert.equal(restore('{').scene, 'arrival');
});

test('people met again after the end know that the story is over', () => {
  const trip = start();
  for (const id of ['letter','tile','boat','balcony','mural']) record(trip,id);
  follow(trip,'report');
  follow(trip,'ending');
  assert.match(scenes(trip).ending.body,/^“Horta! We saw Pico/);
  travel(trip,'horta');
  assert.match(scenes(trip).boat.body,/^“Welcome back!/);
  assert.match(scenes(trip).harbour.body,/^“Here she is!/);
  assert.match(scenes(trip).madalena.body,/^“Hello, Pico!/);
  assert.match(scenes(trip).deckhand.body,/^“Hello, sailors!/);
  travel(trip,'lisbon');
  follow(trip,'studio');
  follow(trip,'ending');
  assert.match(scenes(trip).ending.body,/^“You came back!/);
  // Not even after the gift has been seen twice from the journal.
  for (const id of ['gift','north','journal','ending','gift']) follow(trip,id);
  back(trip);
  assert.equal(trip.scene,'ending');
  assert.match(scenes(trip).ending.body,/^“You came back!/);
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
  trip.trail=['photo','menu'];
  const resumed=restore(JSON.stringify(trip));
  assert.equal(resumed.scene,'menu');
  back(resumed);
  assert.equal(resumed.scene,'photo');
  trip.pages={help:1e20,menu:1,globe:52,journal:3,photo:1,letter:1e12};
  assert.deepEqual({...restore(JSON.stringify(trip)).pages},{photo:1});
});

test('sightseeing before opening the letter neither spoils nor skips the case', () => {
  const trip = start();
  travel(trip,'madalena');
  const pages = scenes(trip);
  const spoiler = /photograph|Inês|\bstars?\b|father|letter/i;
  assert.doesNotMatch(leads[goal(trip)][0], spoiler);
  for (const id of ['madalena','ferry','horta','harbour']) {
    const {body,voice,note}=pages[id];
    assert.doesNotMatch([body,voice,note].join(' '), spoiler);
  }
  assert.match(pages.madalena.body,/story starts in Lisbon/);
  assert.equal(pages.madalena.options.map(([,to])=>to).join(),'@lisbon,ferry');
  travel(trip,'horta');
  assert.match(scenes(trip).horta.body,/story starts in Lisbon/);
  assert.equal(scenes(trip).horta.options[0][0],'Start the story');
  const reading=start();
  reading.pages.arrival=2;
  for (const page of ['menu','globe','atlantic']) follow(reading,page);
  for (const port of ['madalena','horta']) {
    travel(reading,port);
    const page=scenes(restore(JSON.stringify(reading)))[port];
    assert.match(page.body,/middle of our story/);
    assert.equal(page.options[0].join(),'Back to the story,@lisbon');
  }
  // An older save can hold a second title page above the one that was being read.
  const twice=structuredClone(reading);
  twice.stops.push({place:'lisbon',scene:'arrival',trail:[],pages:{}});
  for (const trip of [reading,twice]) {
    travel(trip,'lisbon');
    assert.equal(trip.pages.arrival,2);
  }
  // A page kept without its stops, or with a damaged one, still opens in place.
  for (const stops of [undefined,[null],[{place:'lisbon',scene:'arrival'}]]) {
    const old=restore(JSON.stringify({...start(),pages:{arrival:3},stops}));
    assert.equal(old.pages.arrival,3);
    const away=restore(JSON.stringify({...start(),place:'madalena',scene:'madalena',visited:['lisbon','madalena'],stops}));
    assert.equal(away.scene,'madalena');
  }
  travel(trip,'horta');
  travel(trip,'lisbon');
  assert.equal(trip.scene,'arrival');
  assert.equal(trip.clues.length,0);
});

test('Lisbon on the title globe begins the story, and later returns to the page left there', () => {
  const trip=start();
  for (const page of ['globe','atlantic']) follow(trip,page);
  travel(trip,'lisbon');
  assert.equal(trip.scene,'arrival');
  assert.equal(trip.pages.arrival,1);
  assert.equal(trip.trail.length+trip.stops.length,0);
  const next=restore(JSON.stringify(trip));
  next.pages.arrival=2;
  for (const page of ['menu','globe','atlantic']) follow(next,page);
  travel(next,'lisbon');
  assert.equal(next.scene,'arrival');
  assert.equal(next.pages.arrival,2);
  for (const page of ['menu','globe','atlantic','islands']) follow(next,page);
  travel(next,'madalena');
  travel(next,'horta');
  follow(next,'harbour');
  travel(next,'lisbon');
  assert.equal(next.scene,'arrival');
  assert.equal(next.pages.arrival,2);
  assert.equal(next.trail.length+next.stops.length,0);
  follow(next,'letter');
  for (const page of ['menu','globe','atlantic']) follow(next,page);
  travel(next,'lisbon');
  assert.equal(next.scene,'letter');
  const favor=restore(JSON.stringify(next));
  follow(favor,'favor');
  for (const page of ['menu','globe','atlantic','islands']) follow(favor,page);
  travel(favor,'horta');
  travel(favor,'lisbon');
  assert.equal(favor.scene,'favor');   // the page the player left, not the street past it
  const late=restore(JSON.stringify(favor));
  record(late,'tile');
  travel(late,'horta');
  travel(late,'lisbon');
  assert.equal(late.scene,'lisbon');   // read again after the tiles, it no longer holds the way home
  travel(favor,'horta');
  for (const page of ['journal','letter','favor']) follow(favor,page);
  travel(favor,'lisbon');
  assert.equal(favor.scene,'lisbon');   // its own button goes on, on an island too
  back(next);
  assert.equal(next.pages.arrival,2);
  back(next);
  back(next);
  for (const page of ['globe','atlantic']) follow(next,page);
  travel(next,'lisbon');
  assert.equal(next.pages.arrival,1);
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
  follow(trip,'favor');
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

test('the journal cannot skip the invitation or the reason for the trip', () => {
  const trip = start();
  trip.pages.arrival=1;
  for (const page of ['menu','journal']) follow(trip,page);
  follow(trip,leads[goal(trip)][2]);
  assert.equal(trip.scene,'arrival');
  assert.equal(trip.pages.arrival,1);
  trip.pages.arrival=intro.length+1;
  assert.equal(goal(trip),'letter');
  for (const page of ['letter','menu','journal']) follow(trip,page);
  assert.equal(trip.clues.length,0);
  follow(trip,leads[goal(trip)][2]);
  assert.equal(trip.scene,'favor');
  assert.equal(trip.clues.join(),'letter');
  for (const page of ['menu','journal']) follow(trip,page);
  follow(trip,leads[goal(trip)][2]);
  assert.equal(trip.scene,'studio');
  for (const page of ['tiles','menu','resume']) follow(trip,page);
  assert.equal(trip.scene,'tiles');
});

test('reviewing a journal stamp keeps the current story page one Back away from the menu', () => {
  const trip=start();
  for (const page of ['letter','favor','photo','menu','journal','letter']) follow(trip,page);
  back(trip);
  assert.equal(trip.scene,'journal');
  back(trip);
  assert.equal(trip.scene,'menu');
  follow(trip,'resume');
  assert.equal(trip.scene,'photo');
});

test('visiting the journal from a collected card returns to the main journal', () => {
  const trip = start();
  follow(trip,'journal');
  trip.pages.journal=1;
  follow(trip,'north');
  follow(trip,'journal');
  assert.equal(trip.scene,'journal');
  assert.equal(trip.pages.journal,undefined);
});

test('a second successful photo opens its own full picture before dialogue', () => {
  const trip=start();
  for (const id of ['boat','caught']) follow(trip,id);
  trip.pages.caught=1;
  follow(trip,'balcony');
  follow(trip,'caught');
  assert.equal(trip.pages.caught,undefined);
  back(trip);
  assert.equal(trip.scene,'balcony');
});

test('the tram gives a local lead until the islands matter', () => {
  const trip=start();
  follow(trip,'favor');
  travel(trip,'lisbon');
  assert.equal(scenes(trip).tram.options[0][1],'studio');
  record(trip,'tile');
  assert.equal(scenes(trip).tram.options[0][1],'atlantic');
});

test('the street and the wall say what their buttons do at every step', () => {
  const trip=start();
  follow(trip,'favor');
  travel(trip,'lisbon');
  const street=()=>{const {hint,options}=scenes(trip).lisbon; return [hint,options[0][1]].join()};
  assert.equal(street(),'Find the shop,studio');
  record(trip,'tile');
  assert.equal(street(),'Where next?,studio');
  record(trip,'balcony');
  assert.ok(scenes(trip).harbour.options.some(([label,to])=>label==='Back to town' && to==='@horta'));
  record(trip,'mural');
  assert.equal(street(),'Find the shop,report');
  record(trip,'solved');
  assert.equal(street(),'Where next?,ending');
});

test('Back from the town selected on its own map goes straight back to that map', () => {
  const trip=start();
  follow(trip,'favor');
  travel(trip,'lisbon');
  trip.pages.lisbon=1;
  follow(trip,'atlantic');
  travel(trip,'lisbon');
  const again=restore(JSON.stringify(trip));
  back(again);
  assert.equal(again.scene,'atlantic');
  back(again);
  assert.equal(again.pages.lisbon,1);
});

test('walking out of a shop returns to the street without replaying its introduction', () => {
  const trip = start();
  follow(trip,'favor');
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

test('Back recovers a missed clue across a trip and a reload without undoing discoveries', () => {
  const trip=start();
  trip.pages.arrival=intro.length+1;
  for (const name of ['arrival','letter','favor']) {
    assert.equal(trip.scene,name);
    const to=scenes(trip)[name].options[0][1];
    if (to.startsWith('@')) travel(trip,to.slice(1));
    else follow(trip,to);
  }
  for (const name of ['lisbon','studio','photo','diary','pieces']) {
    assert.equal(trip.scene,name);
    follow(trip,scenes(trip)[name].options[0][1]);
  }
  assert.equal(trip.scene,'tiles');
  record(trip,'tart');
  const next=restore(JSON.stringify(trip));
  for (const scene of ['pieces','diary','photo','studio','lisbon','favor','letter','arrival']) {
    back(next);
    assert.equal(next.scene,scene);
  }
  assert.equal(next.pages.arrival,intro.length+1);
  assert.equal(next.clues.join(),'letter,print,tart');
  for (let i=intro.length;i>=0;i--) {
    back(next);
    assert.equal(next.pages.arrival,i);
  }
});

test('Back across a ferry can revisit the map, including with a legacy save', () => {
  const trip=start();
  delete trip.stops;
  const next=restore(JSON.stringify(trip));
  for (const clue of ['letter','tile']) record(next,clue);
  follow(next,'islands');
  travel(next,'madalena');
  follow(next,'ferry');
  follow(next,'menu');
  follow(next,'journal');
  assert.equal(goal(next),'ashore');
  follow(next,'resume');
  travel(next,'horta');
  back(next);
  assert.equal(next.scene,'ferry');
  assert.equal(next.place,'madalena');
  back(next);
  back(next);
  assert.equal(next.scene,'islands');
  assert.equal(next.visited.join(),'lisbon,madalena,horta');
});

test('the globe on the cover returns to the title without promising a resume', () => {
  const trip=start();
  follow(trip,'globe');
  const [label,to]=scenes(trip).globe.options.at(-1);
  assert.equal(label,'Back to title');
  follow(trip,to);
  assert.equal(trip.scene,'arrival');
  assert.equal(trip.pages.arrival,undefined);
});

test('resuming from map notes goes straight to the interrupted story page', () => {
  for (const route of [['menu','globe'],['atlantic','globe']]) {
    const trip = start();
    follow(trip,'letter');
    trip.pages.arrival = 1;
    for (const stop of route) follow(trip,stop);
    trip.pages.globe = 1;
    assert.equal(scenes(trip).globe.options.at(-1)[0],'Resume the journey');
    follow(trip,scenes(trip).globe.options.at(-1)[1]);
    assert.equal(trip.scene,'letter');
    assert.equal(trip.pages.arrival,1);
    assert.deepEqual([...trip.trail],['arrival']);
  }
});

test('a saved boat-only mural still allows the final picture match and retry', () => {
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
    for (const [id,page] of Object.entries({...scenes(trip),...intro})) {
      for (const paragraph of [page.body,page.post].filter(Boolean)) {
        const words=paragraph.split(/\s+/);
        assert.ok(words.length<=18,id+' requires '+words.length+' words');
      }
    }
  }
});
