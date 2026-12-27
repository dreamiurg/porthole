import {test} from 'node:test';
import {mkdirSync,mkdtempSync,readFileSync,rmSync,writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {execFileSync} from 'node:child_process';
import {runInNewContext} from 'node:vm';
import {fileURLToPath} from 'node:url';
import assert from 'node:assert/strict';
import {review} from './review.mjs';

function exercise() {
  let time=0;
  const commands=[];
  const env={
    localStorage:{getItem:()=>null},performance:{now:()=>time},
    console:{log:(_, ...args)=>commands.push(args.join(' '))},
    addEventListener(){},setInterval(fn){env.tick=fn;},
  };
  runInNewContext(readFileSync(new URL('bench.js',import.meta.url),'utf8'),env);
  const probe=env.islandBench;
  probe.view('globe.0','intro',false,0,'open');
  probe.note('Spin');
  probe.note('Inspect');
  time=31000;
  env.tick();
  probe.view('arrival.0','intro',false,0,'back');
  probe.note('Miss');
  probe.note('Hint');
  probe.view('menu.0','intro',false,0,'choose');
  probe.view('arrival.0','intro',true,0,'replay');
  probe.view('menu.0','intro',true,0,'choose');
  probe.view('arrival.0','intro',false,0,'restore');
  probe.close('rest');
  probe.view('tiles.0','workshop',false,1,'open');
  probe.note('Turn');
  probe.note('Swap');
  probe.view('tiles.0','islands',false,2,'solved');
  return batches(commands);
}

function batches(commands) {
  const bin=fileURLToPath(new URL('../../../build/host/island_bench',import.meta.url));
  const data=execFileSync(bin,{encoding:'utf8',input:commands.join('\n')});
  return data.trim().split('\n').flatMap(line=>JSON.parse(line).batch);
}

test('a later injected action excludes the whole run on that device only',()=>{
  const visit=exercise().find(row=>row.event==='island_visit');
  const other={...visit,properties:{...visit.properties,device:'other'}};
  const mark={columns:['event','device','run','step','playtest'],
    results:[['island_actions',visit.properties.device,visit.properties.run,1,1]]};
  assert.equal(review([{batch:[visit,other]},mark]),review([other]));
  assert.equal(review([mark,visit]),review([]));
});

test('browser decisions survive queue batching, duplicates, reordering and a missing close',()=>{
  const rows=exercise();
  const report=review([{batch:rows.toReversed()},...rows]);
  assert.match(report,/^Runs 2 /);
  assert.match(report,/31s spins=1 inspect=1 stay → globe.0/);
  assert.match(report,/miss=1 hints=1 choose → menu.0/);
  assert.match(report,/replay menu.0 .* restore → arrival.0/);
  assert.match(report,/rest → exit/);
  assert.match(report,/turns=1 swaps=1 solved → tiles.0 2\/5\n  no observed close/);
  assert.doesNotMatch(report,/GAP|conflict|discontinuity|00000000/);
  assert.equal(report.match(/solved/g).length,1);
});

test('the second chapter survives a replay, its last postcard and the trip home',()=>{
  const rows=batches([
    '0 view ntitle.0 iceland resume 0 open',
    '2000 view nducks.0 iceland resume 1 choose',
    '3000 note Turn',
    '7000 view nretry.0 falls replay 2 replay',
    '9000 view nmenu.0 falls resume 2 restore',
    '10000 view nagain.0 passengers resume 4 choose',
    '12000 view nlast.0 passengers resume 4 page',
    '17000 view nend.0 passengers resume 5 page',
    '18000 close home',
  ]);
  const report=review(rows);
  assert.match(report,/nducks\.0 goal=iceland 5s turns=1 replay → nretry\.0/);
  assert.match(report,/replay nretry\.0 goal=falls/);
  assert.match(report,/nend\.0 goal=passengers 1s home → exit 5\/5$/);
  assert.doesNotMatch(report,/GAP|unknown|discontinuity/);
});

test('unknown second chapter scenes, pages and goals remain private',()=>{
  const base={event:'island_visit',rev:1,run:1,scene:'ntart.0',goal:'iceland',mode:'new',
    to:'nreset.0',via:'choose',marks:0,secs:0,miss:0,hints:0};
  const report=review([{...base,step:0,scene:'ntart.1'},{...base,step:1,to:'nprivate.0'},
    {...base,step:2,goal:'private'}]);
  assert.equal(report.match(/unknown or conflicting step/g)?.length,3);
  assert.doesNotMatch(report,/private|ntart/);
});

test('a limited SQL result flags gaps and conflicting data without echoing identifiers or untrusted text',()=>{
  const v={event:'island_visit',rev:1,device:'secret',player:'subject',run:9,step:4,scene:'boat.1',
    goal:'camera',mode:'resume',to:'caught.0',via:'choose',marks:3,secs:20,miss:0,hints:0};
  const result=review([{columns:Object.keys(v),results:[Object.values(v)]},
    {...v,player:'demo',step:1},{...v,step:5,via:'unknown text'},
    {...v,step:6},{...v,step:6,marks:5},{...v,step:7,player:'second',rev:2}]);
  assert.match(result,/Runs 2 .*\nRun 1\n  GAP 0\.\.3\n  #4 resume boat.1/);
  assert.match(result,/#5 unknown or conflicting step\n  #6 unknown or conflicting step/);
  assert.match(result,/#7 unknown or conflicting step/);
  assert.doesNotMatch(result,/secret|subject|demo|second|unknown text/);
});

function simulate(script,pack) {
  const cwd=mkdtempSync(join(tmpdir(),'island-'));
  try {
    mkdirSync(join(cwd,'build/host'),{recursive:true});
    const snap=fileURLToPath(new URL('../../../build/host/snap',import.meta.url));
    writeFileSync(join(cwd,'route.txt'),script);
    const data=execFileSync(snap,['--script','route.txt'],{cwd,encoding:'utf8',
      env:{...process.env,PORTHOLE_ISLAND_PACK:pack||join(cwd,'missing.bin')}});
    return data.trim().split('\n').filter(s=>s.startsWith('{')).flatMap(s=>JSON.parse(s).batch);
  } finally { rmSync(cwd,{recursive:true,force:true}); }
}

test('a missing card, retry and interruption stay with their original run',()=>{
  const rows=simulate('sys telemetry\nprofile Kai 7\napp island\ntap 80 112\nreboot\nprofile Fern 8\napp island\nbatches\n');
  const visits=rows.filter(r=>r.event==='island_visit').map(r=>r.properties);
  assert.deepEqual(visits.map(v=>v.via),['open','retry','open']);
  assert.ok(visits[0].player && visits[0].player!==visits[2].player);
  assert.equal(visits[0].player,visits[1].player);
  assert.match(review(rows),/retries=1 retry → card.0 0\/5\n  no observed close/);
});

if(process.env.ISLAND_VERIFY) test('the packed route reaches five stamps and exits through the shell',()=>{
  const route=readFileSync(new URL('../../../docs/one-more-night/native-direct.txt',import.meta.url),'utf8');
  const rows=simulate(route,process.env.ISLAND_VERIFY);
  const report=review(rows);
  assert.match(report,/^Runs 1 · invalid keys 0/);
  assert.doesNotMatch(report,/GAP|discontinuity|\bunknown\b|no observed close|\bcard\.0/);
  assert.match(report,/swaps=\d+ .*solved → tiles.0 2\/5/);
  assert.match(report,/paint=9 solved → harbour.0 4\/5/);
  assert.match(report,/choose → ending.0 5\/5/);
  assert.match(report,/home → exit 5\/5$/);
  const close=rows.find(r=>r.event==='game_closed'&&r.properties.game==='Island');
  assert.equal(close?.properties.exit,'home');
});

if(process.env.ISLAND_VERIFY) test('the Iceland route reaches the ending, album and launcher',()=>{
  const route=readFileSync(new URL('../../../docs/one-more-night/captain-native.txt',import.meta.url),'utf8');
  const report=review(simulate(route,process.env.ISLAND_VERIFY));
  assert.match(report,/^Runs 1 · invalid keys 0/);
  assert.doesNotMatch(report,/GAP|discontinuity|\bunknown\b|no observed close|\bcard\.0/);
  assert.match(report,/page → nend\.0 5\/5/);
  assert.match(report,/choose → nprint\.0 5\/5/);
  assert.match(report,/home → exit 5\/5$/);
});

if(process.env.ISLAND_VERIFY) test('an excursion keeps both collections apart from the story',()=>{
  const route=readFileSync(new URL('../../../docs/one-more-night/free-play/route.txt',import.meta.url),'utf8');
  const report=review(simulate(route,process.env.ISLAND_VERIFY));
  assert.match(report,/^Runs 1 · invalid keys 0/);
  assert.doesNotMatch(report,/GAP|discontinuity|unknown|no observed close/);
  assert.match(report,/explore hunt\.0 goal=terrace .*miss=1 .*solved → found.0 1\/5/);
  assert.match(report,/swaps=4 .*solved → fixed.0 1\/5/);
  assert.match(report,/fixed\.0 .*choose → repair\.0/);
  assert.match(report,/found\.0 .*choose → hunt\.0/);
  assert.match(report,/goal=husavik .*solved → found.0 1\/5/);
  assert.match(report,/passport\.0 .*choose → hunt.0 1\/5/);
  assert.match(report,/arrival\.0 .*home → exit 0\/5$/);
});
