// Compile each browser puzzle's actual tap handlers into a finite table for the board.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

const noop=()=>{};
const widget=()=>({style:{},classList:{add:noop}});

function draw(play,id,input) {
  const state=structuredClone(input);
  const buttons=new Map();
  let result;
  const ui={
    state,svg:noop,pic:widget,label:widget,caption:noop,backdrop:noop,
    root:{querySelector:selector=>buttons.get(selector)},
    button(name,...args){
      const click=args[4];
      const selector='[aria-label="'+name+'"]';
      assert.ok(!buttons.has(selector) && typeof click==='function',id+' duplicate or invalid target '+name);
      const node={...widget(),name,click};
      buttons.set(selector,node);
      return node;
    },
    redraw(){result=state;},
    // Seats and binoculars also show a transient hint after changing the board.
    say(message,y=330){result??='say:'+y+':'+message;},
    win(){
      if(id==='group'||id==='send'){
        const choice=id==='group'?state.cover:state.card;
        assert.ok((id==='group'?['port','falls']:['trio','pair','whales']).includes(choice));
        result='win:'+choice;
      } else result='win';
    }
  };
  play(id,ui);
  return {
    names:[...buttons.values()].map(b=>b.name),
    tap(name){
      buttons.get('[aria-label="'+name+'"]').click();
      assert.ok(result,id+' missing result for '+name);
      return result;
    }
  };
}

// Empty choices and explicit defaults render and behave like unset fields.
function canonical(id,s) {
  if(id==='group' && s.printed)return {printed:true};
  if(id==='timer' && String(s.spots)==='1,1' || id==='group' && String(s.spots)==='0,2,2')delete s.spots;
  if(id==='flukes' && s.date===1)delete s.date;
  if(id==='seats' && s.pair)s.pair.sort();
  return Object.fromEntries(Object.keys(s).sort()
    .filter(k=>s[k]!=null && s[k]!==false && s[k]!=='').map(k=>[k,s[k]]));
}

function puzzle(play,id) {
  const index=new Map(),pages=[];
  function add(s){
    const state=canonical(id,s);
    const key=JSON.stringify(state);
    if(!index.has(key)){
      assert.ok(pages.length<256,id+' exceeded the page limit');
      index.set(key,pages.length);
      pages.push({state,actions:{}});
    }
    return index.get(key);
  }
  add({});
  for(const {state,actions} of pages){
    for(const label of draw(play,id,state).names){
      const result=draw(play,id,state).tap(label);
      actions[label]=typeof result==='string'?result:add(result);
    }
  }
  // Every reachable page, including wrong turns, must still have a path to a win.
  const solvable=new Set();
  let size;
  do {
    size=solvable.size;
    pages.forEach(({actions},i)=>{
      if(Object.values(actions).some(to=>solvable.has(to)||/^win(:|$)/.test(to)))solvable.add(i);
    });
  } while(size!==solvable.size);
  assert.equal(solvable.size,pages.length,id+' has a dead end');
  return pages;
}

export function graph(){
  const files=['story','maps','shore','dock','camera','sea'];
  const scripts=files.map(file=>readFileSync(new URL('../north/'+file+'.js',import.meta.url),'utf8'));
  const context={atlasProject:noop,atlasPaint:noop,northWeather:noop,northRelief:noop,paintFluke:noop};
  const story=runInNewContext(scripts.join('\n')+'\nnorthStory',context);
  context.northEarth=()=>({pin:noop});
  const puzzles={};
  for(const [id,kind,...rest] of story){
    if(rest.length || ['globe','road','ducks','quiet','end'].includes(id))continue;
    puzzles[id]=puzzle(context[kind+'Puzzle']||context.shorePuzzle,id);
  }
  return puzzles;
}
