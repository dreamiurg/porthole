import {test} from 'node:test';
import {readFileSync} from 'node:fs';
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
  const bin=fileURLToPath(new URL('../../../build/host/island_bench',import.meta.url));
  const data=execFileSync(bin,{encoding:'utf8',input:commands.join('\n')});
  return data.trim().split('\n').flatMap(line=>JSON.parse(line).batch);
}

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
