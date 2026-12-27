// Compact board events for a session review. Never echo backend ids, arbitrary
// properties, or unknown codes. Use only known vocabulary from these chapters.
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

const rules=readFileSync(new URL('../chapter.js',import.meta.url),'utf8');
const chapter=runInNewContext(rules+'\nchapter');
const scenes=new Set([...Object.keys(chapter.scenes(chapter.start())),
  'world','places','passport','hunt','found','repair','peek','fixed',
  'card','menu','journal','pattern','keepsake','postcard','reset']);
const story=runInNewContext(readFileSync(new URL('../north/story.js',import.meta.url),'utf8')+'\nnorthStory');
const north=new Set([...story.map(([id])=>id),'title','menu','album','print','reset','retry'].map(id=>'n'+id+'.0'));
const goals=new Set([...Object.keys(chapter.leads),'iceland','falls','passengers',
  'explore','terrace','alfama','horta','akureyri','husavik']);
const modes=['new','resume','replay','explore'];
const routes=['open','page','back','choose','travel','replay','restore','solved','reset','stay',
  'retry','insert','download','home','reload','rest','time_up','idle','island','pin','port'];
const counts=['turns','swaps','spins','retries','inspect','paint','cancel','reveal'];
const inRange=(n,max)=>Number.isInteger(n) && n>=0 && n<=max;
const view=name=>north.has(name) || typeof name==='string' && /^[a-z]+\.[0-5]$/.test(name) && scenes.has(name.slice(0,-2));

function visit(p) {
  if (p.rev!==1 || !view(p.scene) || !(p.to==='exit'||view(p.to)) ||
      !goals.has(p.goal) ||
      !modes.includes(p.mode) || !routes.includes(p.via) ||
      !inRange(p.marks,5) || !inRange(p.secs,4294967) ||
      !inRange(p.miss,65535) || !inRange(p.hints,65535)) return null;
  return {scene:p.scene,goal:p.goal,mode:p.mode,to:p.to,via:p.via,marks:p.marks,
    secs:p.secs,miss:p.miss,hints:p.hints};
}
function actions(p) {
  if (!counts.every(key=>inRange(p[key],65535))) return null;
  return Object.fromEntries(counts.map(key=>[key,p[key]]));
}

function steps(run) {
  const out=[];
  let expected=0, last, closed=false;
  for (const [i,entry] of [...run].sort(([a],[b])=>a-b)) {
    const v=entry.visit;
    if (i!==expected) out.push('  GAP '+expected+'..'+(i-1));
    expected=i+1;
    if (!v || entry.conflict) {
      out.push('  #'+i+' unknown or conflicting step');
      last=undefined;
      continue;
    }
    if (closed || last && last.to!==v.scene || (i===0)!==(v.via==='open')) out.push('  discontinuity');
    const data={miss:v.miss,hints:v.hints,...entry.actions};
    const metrics=Object.entries(data).filter(([,n])=>n).map(([k,n])=>k+'='+n);
    out.push(['  #'+i,v.mode,v.scene,'goal='+v.goal,v.secs+'s',...metrics,v.via,'→',v.to,v.marks+'/5'].join(' '));
    last=v;
    closed=v.to==='exit';
  }
  if (!closed) out.push('  no observed close');
  return out;
}

function collect(run,p,kind) {
  if (!run.has(p.step)) run.set(p.step,{});
  const entry=run.get(p.step);
  const data=kind==='visit'?visit(p):actions(p);
  if (!data || (entry[kind] && JSON.stringify(entry[kind])!==JSON.stringify(data))) entry.conflict=true;
  entry[kind]=data;
}

// Accept each firmware /batch/ request, flat projected rows or a SQL response.
function rows(source) {
  if (Array.isArray(source.batch)) return source.batch;
  if (Array.isArray(source.columns) && Array.isArray(source.results)) {
    return source.results.map(row=>Object.fromEntries(source.columns.map((key,i)=>[key,row[i]])));
  }
  return [source];
}

// A serial injection can start mid-run. Its records omit the player ID.
const runKey=p=>JSON.stringify([p.device,p.run]);
function markedRuns(events) {
  const tests=new Set();
  for (const row of events) {
    const p=row.properties ?? row;
    if ((row.event==='island_visit'||row.event==='island_actions') && Number(p.playtest)===1)
      tests.add(runKey(p));
  }
  return tests;
}

export function review(sources) {
  const events=sources.flatMap(rows);
  const tests=markedRuns(events);
  const runs=new Map();
  let rejected=0;
  for (const row of events) {
    const p=row.properties ?? row;
    if (p.player==='demo'||tests.has(runKey(p))) continue;
    const kind=row.event==='island_visit'?'visit':row.event==='island_actions'?'actions':null;
    if (!kind) continue;
    if (!p.run || !inRange(p.run,2147483647) || !inRange(p.step,2147483647)) { rejected++; continue; }
    const key=JSON.stringify([p.device,p.player,p.run]);
    if (!runs.has(key)) runs.set(key,new Map());
    collect(runs.get(key),p,kind);
  }
  const lines=['Runs '+runs.size+' · invalid keys '+rejected];
  let n=0;
  for (const run of runs.values()) lines.push('Run '+(++n),...steps(run));
  return lines.join('\n');
}

function parseInput(data) {
  if (!data) return [];
  try { return [JSON.parse(data)]; }
  catch { return data.split(/\r?\n/).map(line=>JSON.parse(line)); }
}

if (import.meta.main) {
  try {
    const data=readFileSync(0,'utf8').trim();
    console.log(review(parseInput(data)));
  } catch {
    console.error('Expected one JSON request or event per line.');
    process.exitCode=1;
  }
}
