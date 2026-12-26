'use strict';
{
  const el = id => document.getElementById(id);
  const lens = el('lens');
  const hud = el('hud');
  const screen = el('screen');
  // Only the host rehearsal installs this. The offline game has no recorder.
  const probe = globalThis.islandBench;
  const slot = 'one-more-night.wrong-island.v1';
  const has = key => s.clues.includes(key);
  const icon = id => '<svg aria-hidden="true"><use href="#'+id+'"/></svg>';
  let s, pausedTrip;
  let persistent = true;
  try { s = chapter.restore(localStorage.getItem(slot)); }
  catch { s = chapter.start(); }

  function fit() {
    screen.style.setProperty('--zoom',Math.min(innerWidth,innerHeight)/480);
  }
  function save() {
    try { localStorage.setItem(slot,JSON.stringify(pausedTrip || s)); }
    catch { persistent=false; }
  }
  function show(n,via='page') {
    s.pages[s.scene]=n;
    render(true,via);
  }
  function back() {
    chapter.back(s);
    render(false,'back');
  }
  function replay() {
    seenArt.clear();
    if (pausedTrip) {
      s=pausedTrip;
      pausedTrip=null;
    } else {
      chapter.back(s);
      pausedTrip=s;
      s=chapter.start();
    }
    render(false,pausedTrip?'replay':'restore');
  }
  function visit(to,source) {
    if (to==='back') return back();
    if (to==='swap' && s.scene==='keepsake') {
      s.lastShot=s.lastShot==='boat'?'balcony':'boat';
      return show(0);
    }
    else if (to==='erase' && s.scene==='reset') { seenArt.clear(); s=chapter.start(); }
    else if (to.startsWith('@')) chapter.travel(s,to.slice(1));
    else chapter.follow(s,to);
    if (to==='rethink') probe?.note('Retry');
    const via=to.startsWith('@')?'travel':to==='erase'?'reset':'choose';
    render(to!=='resume',source || via);
  }
  function node(parent,tag,css,text) {
    const child=document.createElement(tag);
    child.className=css;
    if (text) child.textContent=text;
    parent.append(child);
    return child;
  }
  function button(name,action) {
    const b=document.createElement('button');
    b.type='button';
    b.setAttribute('aria-label',name);
    b.onclick=action;
    return b;
  }
  function action(parent,label,go,css='',picture='') {
    const b=button(label,typeof go==='function'?go:()=>visit(go));
    b.className='action '+css;
    if (picture) b.innerHTML=icon(picture);
    b.append(label);
    parent.append(b);
    return b;
  }
  function key(label,picture,go,css='') {
    const b=button(label,go);
    b.innerHTML='<i>'+icon(picture)+'</i>';
    b.className='key '+css;
    hud.append(b);
  }
  function corners(baked=false,right='menu') {
    const home=!s.pages[s.scene] && !s.trail.length && !s.stops.length && (s.scene===s.place || s.scene==='arrival');
    const side=baked?'baked':'';
    if (home) {
      if (s.scene==='arrival' && !pausedTrip) key('Globe','world',()=>visit('globe'),side);
      else key('Journey menu','case',back,side);
      return;
    }
    key('Back','back',back,side);
    if (right==='notes') key('Map notes','book',()=>show(1),'right');
    if (right==='menu') key('Journey menu','case',()=>visit('menu'),'right');
  }
  function journalStamps() {
    return [['letter',has('letter'),'letter'],['pattern',has('tile'),'pattern'],
      ['whale',has('boat')||has('balcony'),'keepsake'],['mural',has('mural'),'postcard'],['window',has('solved'),'ending']];
  }
  function progress(deck,label,to) {
    const stamps=journalStamps();
    const bar=node(deck,'div','progress');
    const next=stamps.find(([,found])=>!found);
    for (const item of stamps) {
      const [picture,done,open]=item;
      const active=item===next && label;
      const parent=done||active ? button(done?'Review '+picture:'Next: '+label,()=>visit(done?open:to)) : document.createElement('span');
      bar.append(parent);
      const stamp=node(parent,'i','stamp '+picture+(done?' got':''));
      stamp.setAttribute('role','img');
      stamp.setAttribute('aria-label',picture+(done?' collected':' to find'));
      if (picture==='letter') stamp.innerHTML=icon('mail');
      if (picture==='whale') stamp.append(whaleStrip('star'));
    }
    node(deck,'p','status',stamps.filter(([,done])=>done).length+' / 5');
  }
  function deck(title,status) {
    const panel=node(hud,'section','deck');
    node(panel,'h1','',title);
    if (status) node(panel,'p','status',status);
    return panel;
  }
  function menu() {
    const panel=deck(pausedTrip?'Replay':'My trip');
    panel.classList.add('menu');
    const grid=node(panel,'div','grid');
    action(grid,'Globe','globe','','world');
    action(grid,'Journal','journal','','book');
    if (pausedTrip || has('letter')) action(panel,pausedTrip?'End replay':'Replay story',replay,'center-action');
    node(panel,'p','saved',persistent?'':'Session only');
    corners(false,'');
  }
  function journal() {
    const goal=chapter.goal(s);
    const [lead,label,to]=chapter.leads[goal];
    const panel=deck('Journal');
    progress(panel,label,to);
    node(panel,'p','lead',goal==='ashore' && has('pennant') ? 'Flag packed. Next stop, Horta!' : lead);
    node(panel,'p','visited',s.visited.map(id=>chapter.places[id].name).join('  ·  '));
    const options=label ? [[label,to]] : [];
    if (has('letter')) options.push(['Collection',()=>show(1)]);
    if (has('solved') && !pausedTrip) options.push(['Start over','reset']);
    choices(options);
    corners(false,'menu');
  }
  function collection() {
    const panel=deck('Collection');
    const grid=node(panel,'div','grid collection');
    action(grid,'Letter','letter');
    if (has('print')||has('tile')) action(grid,'Old print','photo');
    if (has('tile')) {
      action(grid,'Tiles','pattern');
      action(grid,'Diary','diary');
    }
    if (has('boat')||has('balcony')) action(grid,'Whale photo','keepsake');
    if (has('mural')) action(grid,'Mural','postcard');
    if (has('solved')) action(grid,'Iceland','north');
    corners();
  }
  function bookPage() {
    const options=[['Back to journal','journal']];
    if (s.scene==='pattern') return {
      art:'alfama:1',title:'The white star',body:'Inês’s dad painted a white star on the whale’s tail.',options};
    if (s.scene==='postcard') return {
      art:'marina:1',title:'Horta, after dark',body:'Your painting is still there, beside the little red sailboat.',options};
    if (has('balcony') && has('boat')) options.unshift(['Other photograph','swap']);
    return {art:s.lastShot==='boat'?'water:0':'water:1',title:'The whale off Faial',
      body:s.lastShot==='boat'?'From the skipper’s boat.':'From the hotel balcony at sunrise.',options};
  }
  function confirmReset() {
    const panel=deck('Start over?');
    node(panel,'p','detail','This erases your saved trip.');
    // A second tap on Start over lands on the safe choice.
    choices([['Erase trip','erase'],['Keep my trip','back']]);
    corners(false,'');
  }

  function atlas(page) {
    if (s.pages[s.scene]) {
      const panel=deck(page.title);
      node(panel,'p','detail',page.body);
      const [label,to]=page.options.at(-1);
      choices([['See map','back'],[label,()=>{s.pages[s.scene]=0;visit(to);}]]);
      corners();
    } else {
      screen.classList.add('map');
      drawAtlas(lens,s.scene,s.visited,(id,source)=>visit(Object.hasOwn(chapter.places,id)?'@'+id:id,source));
      corners(false,'notes');
    }
  }
  function opening() {
    const title=node(hud,'h1','logo');
    title.setAttribute('aria-label','One More Night. The Wrong Island');
    node(title,'span','',pausedTrip?'Replay':'One More Night');
    title.append(titleLine('THE WRONG',false),titleLine('ISLAND',true));
    action(hud,pausedTrip?'Replay Portugal':'I · Portugal',()=>show(1),'center-action begin gold');
  }
  function choices(options) {
    const row=node(hud,'div','choices'+(options.length===1?' single':''));
    for (const [i,[label,to]] of options.entries()) {
      action(row,label,to,to==='erase'?'danger':i===0?'gold':'');
    }
  }
  function read(page,options) {
    const panel=node(hud,'section','dialogue'+(options.length===2?' two':''));
    if (page.portrait) {
      screen.className='guide';
      const portrait=node(panel,'div','eugene '+page.portrait);
      portrait.setAttribute('role','img');
      portrait.setAttribute('aria-label','Eugene');
    }
    node(panel,'h1','',page.title);
    const text=node(panel,'p','',page.body);
    if (page.clues) {
      text.setAttribute('aria-live','polite');
      for (const [name,clue] of page.clues) spot(name,()=>{
        probe?.note('Inspect');
        text.textContent=clue;
      },name,'');
    }
    // These destinations are already visible in the close-up before Explore.
    const detail={lisbon:'sign',madalena:has('tile')?'deck':'',tram:'shop',deckhand:'flag',horta:has('tile')?'balcony':''}[s.scene];
    if (detail) {
      const [label,to]=s.scene==='tram' ? chapter.scenes(s).lisbon.options[0] : page.options[0];
      spot(label,()=>visit(to),detail,'');
    }
    choices(options);
  }
  function letterScene(page,id,options) {
    if (page.layout==='paper') {
      const paper=node(hud,'section','paper');
      node(paper,'h1','',page.title);
      node(paper,'p','',page.body);
      node(paper,'p','',page.post);
      if (s.scene==='favor') node(paper,'b','','Inês');
      return choices(options);
    }
    const note=node(hud,'section','note '+id);
    node(note,'h1','',page.title);
    node(note,'p','',page.body);
    const [label,to]=options[0];
    spot(label,typeof to==='function'?to:()=>visit(to),id,label);
  }
  function matchViews(page) {
    const panel=node(hud,'section','windows');
    node(panel,'h1','',page.title);
    const cards=node(panel,'div','views');
    for (const [name,to] of page.options.slice(0,2)) {
      const card=button(name,()=>visit(to));
      node(card,'span','',name);
      cards.append(card);
    }
    action(panel,...page.options[2],'center-action');
  }
  // Only the label and the shape on the 480px illustration hit the button.
  const objects={
    card:[232,397,'M171 269 L288 249 305 338 186 357Z'],
    arrival:[255,330,'M197 388 L369 368 398 416 345 448 230 460 210 461Z'],
    studio:[240,416,'M191 315 L205 314 203 299 281 288 286 304 305 304 318 421 190 430Z'],
    flag:[316,192,'M285 119 L412 224 224 236Z'],
    shop:[253,158,'M218 130 H291 V196 H218Z M300 216 V169 H317 Q358 121 399 169 H415 V216Z'],
    Stripes:[224,72,'M145 34 L304 15 307 83 Q291 109 263 100 Q235 120 206 108 Q174 123 147 110Z'],
    Mountain:[273,155,'M168 184 L256 147 290 124 315 125 373 164 416 180 318 171 244 186Z'],
    sign:[300,151,'M269 130 L324 124 325 170 269 176Z M331 265 V180 H342 Q379 137 417 180 H427 V265Z'],
    deck:[355,204,'M241 224 L343 211 351 189 412 182 415 195 464 197 471 241 241 241Z'],
    door:[282,130,'M308 162 L352 158 352 196 308 199Z M358 284 V202 H368 Q395 169 421 202 H432 V285Z'],
    cafe:[181,130,'M75 115 L166 96 220 124 230 174 146 231 65 207 64 145Z'],
    tram:[101,278,'M119 342 Q120 319 159 319 H281 Q321 318 321 342 V408 H276 V417 H253 V408 H187 V417 H161 V409 H119Z'],
    balcony:[204,127,'M109 180 L203 161 242 178 245 226 150 257 115 245Z'],
    wall:[159,298,'M170 356 L182 334 188 312 264 284 299 277 377 262 377 280 306 305 203 337Z'],
    boat:[356,232,'M310 362 L338 337 351 309 433 292 465 330 449 352 327 391 309 387Z'],
    ferry:[293,176,'M224 236 L258 222 259 215 342 205 359 192 442 193 473 227 459 316 392 339 263 315 224 290Z'],
    chart:[115,190,'M14 230 L188 217 224 391 74 403 16 306Z'],
    deckhand:[278,374,'M221 282 L266 268 292 291 264 306 266 341 225 341Z'],
  };
  function highlightObjects() {
    const shapes=hud.querySelectorAll('.spot path');
    if (!shapes.length) return;
    probe?.note('Hint');
    lens.querySelector('.highlight')?.remove();
    // Reuse the scenery and the exact touch shapes. Labels stay untouched.
    const light=node(lens,'div','highlight');
    lens.prepend(light);
    light.style.clipPath='path("'+Array.from(shapes,p=>p.getAttribute('d')).join(' ')+'")';
    light.onanimationend=()=>light.remove();
  }
  function spot(label,go,id,caption) {
    const [x,y,path]=objects[id];
    const b=button(label,go);
    b.className='spot';
    b.style.setProperty('--x',x+'px');
    b.style.setProperty('--y',y+'px');
    if (path) b.innerHTML='<svg aria-hidden="true"><path d="'+path+'"/></svg>';
    if (caption) node(b,'span','',caption);
    hud.append(b);
  }
  function explore(page) {
    const places={lisbon:'Alfama',horta:'Horta',madalena:'Madalena'};
    const sign=node(hud,'div','area label',places[s.scene]);
    node(sign,'small','',page.hint);
    for (const [label,to,id,short] of page.options) spot(label,()=>visit(to),id,short || label);
  }
  function moveTile(from,to) {
    probe?.note(from===to?'Turn':'Swap');
    if (from===to) chapter.turn(s,from);
    else chapter.swap(s,from,to);
    if (has('tile')) return show(0,'solved');
    if (from!==to) render();
    else save();
  }
  function dab(index) {
    if (s.paint & (1<<index)) return;
    probe?.note('Paint');
    s.paint |= 1<<index;
    el('ink'+index).hidden=false;
    if (s.paint===511) {
      chapter.record(s,'mural');
      s.scene='harbour';
      delete s.pages.harbour;
      if (s.trail.at(-1)==='harbour') s.trail.pop();
      render(false,'solved');
    } else {
      paintCount();
      save();
    }
  }
  function paintNext() {
    for (let i=0;i<9;i++) if (!(s.paint & (1<<i))) return dab(i);
  }
  function paintCount() {
    const count = s.paint.toString(2).split('1').length-1;
    hud.querySelector('.brush').textContent=count ? 'Paint '+count+' / 9' : 'Swipe the wall';
  }
  function mural() {
    action(hud,'Paint a section',paintNext,'brush gold');
    paintCount();
    const mask=document.createElement('div');
    mask.className='paint';
    for(let i=0;i<9;i++){
      const piece=document.createElement('span');
      const x=22+19*(i%3), y=57+7.65*Math.floor(i/3);
      piece.style.clipPath='inset('+y+'% '+(81-x)+'% '+(92.25-y)+'% '+x+'%)';
      piece.id='ink'+i;
      piece.hidden=!(s.paint & (1<<i));
      mask.append(piece);
    }
    let previous, beforeStroke;
    function brush(e) {
      const r=mask.getBoundingClientRect();
      const x=Math.floor(((e.clientX-r.left)*100/r.width-22)/19);
      const y=Math.floor(((e.clientY-r.top)*100/r.height-57)/7.65);
      if (x<0 || x>=3 || y<0 || y>=3) { previous=null; return; }
      // A fast swipe can cross the whole three-cell wall in one event.
      if (previous && Math.max(Math.abs(x-previous.x),Math.abs(y-previous.y))===2) {
        dab(3*Math.floor((previous.y+y)/2)+Math.floor((previous.x+x)/2));
      }
      previous={x,y};
      dab(3*y+x);
    }
    mask.onpointerdown=e=>{
      if (!e.isPrimary) return;
      beforeStroke=s.paint;
      previous=null;
      mask.setPointerCapture(e.pointerId);
      brush(e);
    };
    mask.onpointermove=e=>{if(mask.hasPointerCapture(e.pointerId)) brush(e);};
    mask.onpointerup=e=>{
      if (!mask.hasPointerCapture(e.pointerId) || s.paint!==beforeStroke) return;
      const r=mask.getBoundingClientRect();
      const x=(e.clientX-r.left)*480/r.width, y=(e.clientY-r.top)*480/r.height;
      if (x>=189 && x<339 && y>=384 && y<429) paintNext();
      else probe?.note('Miss');
    };
    lens.append(mask);
  }

  function addWhale(parent) {
    const still=whaleStrip('star');
    still.className='print';
    parent.append(still);
  }
  function comparePrints() {
    const pair=document.createElement('div');
    pair.className='compare';
    pair.innerHTML='<div></div><span></span><input type="range" min="0" max="100" value="50" aria-label="Show more of the old photograph">';
    const today=pair.firstChild;
    addWhale(today);
    const slider=pair.lastChild;
    slider.oninput=()=>{
      // The 64px thumb travels from x=40 to 440. Pan the last strip of each
      // photo past the thumb at the ends so a finger never has to leave the dial.
      const x=40+4*slider.valueAsNumber;
      const edge=x<72 ? (x-40)*2.25 : x>408 ? 480-(440-x)*2.25 : x;
      pair.style.setProperty('--grip',Math.min(456,Math.max(24,edge))+'px');
      pair.style.setProperty('--split',edge+'px');
    };
    lens.append(pair);
  }
  function camera() {
    drawCamera(lens,s.scene,(success,hint)=>{
      if (!success) { probe?.note('Retry'); el('feedback').textContent=hint; return; }
      s.lastShot=s.scene;
      chapter.record(s,s.scene);
      visit('caught');
    });
  }
  function play(page) {
    switch (s.scene) {
      case 'tiles': {
        const cue=node(hud,'div','cue tile-guide','Tap to turn\nDrag to swap');
        const target=node(cue,'i','stamp pattern got');
        target.setAttribute('role','img');
        target.setAttribute('aria-label','A whale tail with a star on the right, above horizontal waves.');
        return drawTiles(lens,s,moveTile);
      }
      case 'paint': return mural();
      case 'report':
      case 'rethink': return matchViews(page);
      case 'compare':
        comparePrints();
        return choices(page.options);
      case 'boat':
        node(hud,'div','cue','Tap the star ★\nThen tap red');
        return camera();
      case 'balcony': return camera();
      default: return explore(page);
    }
  }
  function framePortrait(art,half) {
    // Frame the detail beside Eugene.
    lens.dataset.baked='';
    lens.style.backgroundSize='256% 128%';
    const y=art==='alfama:1' ? -118 : art==='alfama:0' ? -80 : -40;
    lens.style.backgroundPosition=(half==='1' ? '99.1%' : '16.8%')+' '+y+'px';
  }
  function illustrate(page,reading) {
    const art=page.art;
    const [sheet,half]=art.split(':');
    const wide=!['alfama','lisbon','marina'].includes(sheet);
    lens.style.backgroundImage='var(--'+sheet+')';
    lens.style.backgroundSize=wide?'201% 100.5%':'204% 102%';
    lens.style.backgroundPosition=(half==='1' ? '99.1%' : '.9%')+' center';
    lens.dataset.baked=sheet==='marina' || art==='alfama:1' ? 'baked' : '';
    const crop=reading && page.crop;
    if (crop) {
      lens.style.backgroundPositionY=-crop+'px';
      lens.dataset.baked='';
    } else if (reading && page.portrait && !wide) return framePortrait(art,half);
    if ((s.scene==='caught' && !reading) || s.scene==='keepsake') addWhale(lens);
    else if (s.scene!=='postcard') addAmbience(lens,art,crop,
      !reading && page.options?.some(([,to])=>to==='deckhand'));
  }
  function pages(page) {
    if (!page.body) return ['play'];
    if (s.scene==='arrival') return ['cover',...chapter.intro.map(()=>'intro'),'body'];
    if (['caught','gift','north','pattern','keepsake','postcard','tiles'].includes(s.scene) ||
        (s.scene==='harbour' && has('mural'))) return ['picture','body'];
    if ((page.hint && page.options[0][2]) || ['boat','balcony'].includes(s.scene)) return ['body','play'];
    return ['body'];
  }
  function introduce(n) {
    const page=chapter.intro[n-1];
    lens.setAttribute('aria-label',page.title);
    illustrate(page,true);
    const options=[[page.next,()=>show(n+1)]];
    if (page.layout==='card') letterScene(page,'card',options);
    else read(page,options);
    screen.className=page.layout || (n===1?'welcome':'flight');
    corners(lens.dataset.baked);
  }
  function artwork(page,part) {
    if (part==='cover') return {art:'lisbon:1'};
    if (part==='play' && page.playArt) return {art:page.playArt};
    return page;
  }
  function story(page) {
    const frames=pages(page);
    const n=s.pages[s.scene] || 0;
    if (n>=frames.length) return show(frames.length-1);
    const part=frames[n];
    const letter=part==='body' && ['note','paper'].includes(page.layout);
    if (part==='intro') return introduce(n);
    illustrate(artwork(page,part),part==='body' && !letter);
    if (part==='cover') opening();
    else if (letter) letterScene(page,s.scene,page.options);
    else if (part==='picture') {
      const tiled=s.scene==='tiles'||s.scene==='pattern';
      action(hud,'Continue',()=>show(n+1),'center-action gold '+(tiled?'solved':'continue'));
    }
    else if (part==='play') play(page);
    else if (frames[n+1]==='play') read(page,[[page.hint?'Explore':'Use the camera',()=>show(n+1)]]);
    else read(page,page.options);
    corners(lens.dataset.baked);
  }
  // Give each new illustration a moment before its caption covers the foreground.
  const seenArt=new Set();
  let preview;
  function revealControls() {
    clearTimeout(preview);
    preview=undefined;
    screen.classList.remove('full-art');
  }
  function firstLook(page) {
    if (!hud.querySelector('.dialogue,.note,.continue')) return;
    if (s.scene==='arrival') page=chapter.intro[s.pages.arrival-1] || page;
    if (!page || page.layout==='invite' || seenArt.has(page.art)) return;
    if (!['family','visit','photo','travel','clues','coast'].includes(page.art.split(':')[0])) return;
    seenArt.add(page.art);
    if (matchMedia('(prefers-reduced-motion: reduce)').matches) return;
    screen.classList.add('full-art');
    preview=setTimeout(revealControls,1250);
  }
  function render(forward=false,via) {
    revealControls();
    if (s.scene==='paint' && has('mural')) s.scene='harbour';
    screen.className='';
    screen.dataset.scene=s.scene;
    screen.dataset.page=s.pages[s.scene] || 0;
    lens.replaceChildren();
    lens.style.backgroundImage='none';
    hud.replaceChildren();
    el('feedback').textContent='';
    save();
    const page=chapter.scenes(s)[s.scene];
    lens.setAttribute('aria-label',page?.title || s.scene);
    if (s.scene==='menu') menu();
    else if (s.scene==='journal') s.pages.journal?collection():journal();
    else if (s.scene==='reset') confirmReset();
    else if (page && !page.art) atlas(page);
    else story(page || bookPage());
    if (forward) firstLook(page);
    if (via) probe?.view(s.scene+'.'+screen.dataset.page,chapter.goal(s),!!pausedTrip,
      journalStamps().filter(([,done])=>done).length,via);
    screen.focus({preventScroll:true});
  }
  lens.addEventListener('input',()=>{el('feedback').textContent='';});
  lens.addEventListener('click',e=>{
    if(e.target.closest('.fluke')) el('feedback').textContent='';
  });
  // A touch held across a scene change can synthesize a click on the new controls.
  let pressed,lastAdvance;
  screen.addEventListener('pointerdown',e=>{
    if (!e.isPrimary || e.button!==0) return;
    if (preview) {
      probe?.note('Reveal');
      revealControls();
      pressed=null;
      lastAdvance={button:new Image,time:e.timeStamp,x:e.clientX,y:e.clientY};  // Guard what this reveals.
      return;
    }
    pressed=hud.firstElementChild;
    if (!e.target.closest('button,input')) {
      if (!e.target.closest('canvas[aria-label],.paint,.hours')) probe?.note('Miss');
      highlightObjects();
    }
  },true);
  screen.addEventListener('click',e=>{
    if (!e.detail) return;
    if (pressed===null || (pressed && !pressed.isConnected)) return e.stopPropagation();
    // The next story button can appear under the second tap of a double-tap.
    // A photo's Continue replaces the shutter, so leave the picture up a little longer.
    const next=e.target.closest('.begin,.choices button,.spot,.continue,.solved,.shutter');
    const [wait,near]=lastAdvance?.button.matches('.shutter') ? [600,120] : [450,12];
    if (next && lastAdvance && !lastAdvance.button.isConnected && e.timeStamp-lastAdvance.time<wait &&
        Math.hypot(e.clientX-lastAdvance.x,e.clientY-lastAdvance.y)<near) {
      // A third tap in the same burst belongs to it too. A fourth gets through.
      if (!lastAdvance.echoed) Object.assign(lastAdvance,{time:e.timeStamp,echoed:true});
      return e.stopPropagation();
    }
    lastAdvance=next && {button:next,time:e.timeStamp,x:e.clientX,y:e.clientY};
  },true);
  document.addEventListener('keydown',e=>{if(e.key==='Escape') back();});
  window.addEventListener('resize',fit);
  fit();
  render(false,'open');
}
