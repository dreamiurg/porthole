'use strict';
{
  const el = id => document.getElementById(id);
  const lens = el('lens');
  const hud = el('hud');
  const screen = el('screen');
  const slot = 'one-more-night.wrong-island.v1';
  const has = key => s.clues.includes(key);
  const icon = id => '<svg aria-hidden="true"><use href="#'+id+'"/></svg>';
  let s;
  let persistent = true;
  try { s = chapter.restore(localStorage.getItem(slot)); }
  catch { s = chapter.start(); }

  function fit() {
    screen.style.setProperty('--zoom',Math.min(innerWidth,innerHeight)/480);
  }
  function save() {
    try { localStorage.setItem(slot,JSON.stringify(s)); }
    catch { persistent=false; }
  }
  function show(n) {
    s.pages[s.scene]=n;
    render();
  }
  function back() {
    if (screen.classList.contains('viewing')) return render();
    const n=s.pages[s.scene] || 0;
    if (n) return show(n-1);
    if (!s.trail.length && (s.scene===s.place || s.scene==='arrival')) return visit('menu');
    s.scene=s.trail.pop() || s.place;
    render();
  }
  function visit(to) {
    if (to==='back') return back();
    if (to==='swap' && s.scene==='keepsake') {
      s.lastShot=s.lastShot==='boat'?'balcony':'boat';
      return show(0);
    }
    else if (to==='erase' && s.scene==='reset') s=chapter.start();
    else if (to.startsWith('@')) chapter.travel(s,to.slice(1));
    else chapter.follow(s,to);
    render();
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
    const home=!s.pages[s.scene] && !s.trail.length && (s.scene===s.place || s.scene==='arrival');
    key(home?'Journey menu':'Back',home?'case':'back',back,baked?'baked':'');
    if (right==='notes') key('Map notes','book',()=>show(1),'right');
    if (right==='menu' && !home) key('Journey menu','case',()=>visit('menu'),'right');
  }
  function coordinate(value,positive,negative) {
    const minutes=Math.round(Math.abs(value)*60);
    return Math.floor(minutes/60)+'°'+String(minutes%60).padStart(2,'0')+'′ '+(value<0 ? negative : positive);
  }
  function progress(deck) {
    const stamps=[['letter',has('letter')],['pattern',has('tile')],['whale',has('boat')||has('balcony')],
      ['mural',has('mural')],['window',has('solved')]];
    const bar=node(deck,'div','progress');
    for (const [picture,done] of stamps) {
      const stamp=node(bar,'i','stamp '+picture+(done?' got':''));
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
    const {name,region,point:[lon,lat]}=chapter.places[s.place];
    const panel=deck(name,region);
    node(panel,'div','coordinates',coordinate(lat,'N','S')+'   '+coordinate(lon,'E','W'));
    const grid=node(panel,'div','grid');
    action(grid,'Atlas','globe','','world');
    action(grid,'Journal','journal','','book');
    action(grid,'How to play','help');
    action(grid,'Start over','reset');
    action(panel,'Resume','resume','gold center-action');
    node(panel,'p','saved',persistent?'Saved':'Session only');
    corners(false,'');
  }
  function journal() {
    const [lead,label,to]=chapter.leads[chapter.goal(s)];
    const panel=deck('Journal');
    progress(panel);
    node(panel,'p','lead',lead);
    node(panel,'p','visited',s.visited.map(id=>chapter.places[id].name).join('  ·  '));
    const options=label ? [[label,to]] : [];
    if (has('letter')) options.push(['Collection',()=>show(1)]);
    choices(options);
    corners(false,'menu');
  }
  function collection() {
    const panel=deck('Collection');
    const grid=node(panel,'div','grid collection');
    action(grid,'Letter','letter');
    action(grid,'Old print','photo');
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
      body:s.lastShot==='boat'?'From the skipper’s boat.':'From the hotel balcony, just before nightfall.',options};
  }
  function instructions() {
    const reset=s.scene==='reset';
    const panel=deck(reset?'Start over?':'How to play');
    const text=reset ? 'Starting over erases your trip and all five discoveries. Keep this journey or begin a new one?' :
      'Tap gold markers to explore. The eye shows the whole picture. The suitcase holds your map and journal.';
    node(panel,'p','detail',text);
    if (reset) choices([['Keep my journey','back'],['Erase and restart','erase']]);
    else action(panel,'Got it','back','gold center-action');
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
      drawAtlas(lens,s.scene,s.visited,id=>visit(Object.hasOwn(chapter.places,id)?'@'+id:id));
      corners(false,'notes');
    }
  }
  function opening() {
    const title=node(hud,'h1','logo');
    title.setAttribute('aria-label','One More Night. The Wrong Island');
    node(title,'span','','One More Night');
    title.append(titleLine('THE WRONG',false),titleLine('ISLAND',true));
    action(hud,'Begin',()=>show(1),'center-action begin gold','mail');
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
    const peek=button('View illustration',()=>showPicture(page));
    peek.className='reveal';
    const stamp=node(peek,'span','',page.title);
    stamp.insertAdjacentHTML('beforeend',icon('eye'));
    panel.append(peek);
    node(panel,'p','',page.body);
    choices(options);
  }
  function showPicture(page) {
    hud.replaceChildren();
    lens.replaceChildren();
    screen.className='viewing';
    illustrate(page,false);
    key('Back','back',render,lens.dataset.baked);
    key('Read','book',render,'right');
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
  function explore(page) {
    const places={lisbon:'Alfama',horta:'Horta',madalena:'Madalena'};
    const sign=node(hud,'div','area label',places[s.scene]);
    node(sign,'small','',page.hint);
    for (const [label,to,[x,y,area=''],short] of page.options) {
      const b=button(label,()=>visit(to));
      b.className='spot '+area;
      b.style.left=x+'%';
      b.style.top=y+'%';
      node(b,'span','',short || label);
      node(b,'i','');
      hud.append(b);
    }
  }
  function moveTile(from,to) {
    if (from===to) chapter.turn(s,from);
    else chapter.swap(s,from,to);
    if (has('tile')) return show(0);
    if (from!==to) render();
    else save();
  }
  function dab(index) {
    if (s.paint & (1<<index)) return;
    s.paint |= 1<<index;
    el('ink'+index).hidden=false;
    if (s.paint===511) {
      chapter.record(s,'mural');
      s.scene='harbour';
      delete s.pages.harbour;
      if (s.trail.at(-1)==='harbour') s.trail.pop();
      render();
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
    hud.querySelector('.brush').textContent=count ? 'Paint '+count+' / 9' : 'Swipe to paint';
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
    function brush(e) {
      const r=mask.getBoundingClientRect();
      const x=Math.floor(((e.clientX-r.left)*100/r.width-22)/19);
      const y=Math.floor(((e.clientY-r.top)*100/r.height-57)/7.65);
      if(x>=0 && x<3 && y>=0 && y<3) dab(3*y+x);
    }
    mask.onpointerdown=e=>{mask.setPointerCapture(e.pointerId);brush(e);};
    mask.onpointermove=e=>{if(mask.hasPointerCapture(e.pointerId)) brush(e);};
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
    if (s.lastShot==='balcony') today.style.backgroundPosition='99.1% center';
    addWhale(today);
    const slider=pair.lastChild;
    slider.oninput=()=>{
      // The 64px thumb travels from x=80 to 400. Pan the last strip of each
      // photo past the thumb at the ends so a finger never has to leave the dial.
      const x=80+3.2*slider.valueAsNumber;
      const edge=x<120 ? (x-80)*3 : x>360 ? 480-(400-x)*3 : x;
      pair.style.setProperty('--grip',x+'px');
      pair.style.setProperty('--split',edge+'px');
    };
    lens.append(pair);
  }
  function camera() {
    drawCamera(lens,s.scene,(success,hint)=>{
      if (!success) { el('feedback').textContent=hint; return; }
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
        node(hud,'div','cue','Tap the star ★');
        return camera();
      case 'balcony': return camera();
      default: return explore(page);
    }
  }
  function framePortrait(art,half) {
    // Frame the detail beside Eugene and crop the old painted arrow.
    lens.dataset.baked='';
    if (art==='lisbon:1' || art==='journal:1') {
      screen.className='portrait';
      lens.style.backgroundSize='216% 108%';
      lens.style.backgroundPositionY=art==='lisbon:1'?'-138px':'-110px';
    } else {
      lens.style.backgroundSize='256% 128%';
      const y=art==='alfama:1' ? -118 : art==='alfama:0' ? -80 : -40;
      lens.style.backgroundPosition=(half==='1' ? '99.1%' : '16.8%')+' '+y+'px';
    }
  }
  function illustrate(page,reading) {
    const art=page.art;
    const [sheet,half]=art.split(':');
    const wide=['photo','water','port'].includes(sheet);
    lens.style.backgroundImage='var(--'+sheet+')';
    lens.style.backgroundSize=wide?'201% 100.5%':'204% 102%';
    lens.style.backgroundPosition=(half==='1' ? '99.1%' : '.9%')+' center';
    lens.dataset.baked=wide?'':'baked';
    if (reading && !wide && (page.portrait || art==='lisbon:1' || art==='journal:1')) framePortrait(art,half);
    else if ((s.scene==='caught' && !reading) || s.scene==='keepsake') addWhale(lens);
    else if (s.scene!=='postcard') addAmbience(lens,art);
  }
  function pages(page) {
    if (!page.body) return ['play'];
    if (s.scene==='arrival') return ['cover','body'];
    if (['caught','north','pattern','keepsake','postcard','tiles'].includes(s.scene) ||
        (s.scene==='harbour' && has('mural'))) return ['picture','body'];
    if ((page.hint && page.options[0][2]) || ['boat','balcony'].includes(s.scene)) return ['body','play'];
    return ['body'];
  }
  function story(page) {
    const frames=pages(page);
    const n=s.pages[s.scene] || 0;
    if (n>=frames.length) return show(frames.length-1);
    const part=frames[n];
    illustrate(page,part==='body');
    if (part==='cover') opening();
    else if (part==='picture') {
      const tiled=s.scene==='tiles'||s.scene==='pattern';
      action(hud,'Continue',()=>show(n+1),'center-action gold '+(tiled?'solved':'continue'));
    }
    else if (part==='play') play(page);
    else if (frames[n+1]==='play') read(page,[[page.hint?'Explore':'Use the camera',()=>show(n+1)]]);
    else read(page,page.options);
    corners(lens.dataset.baked);
  }
  function render() {
    screen.className='';
    lens.replaceChildren();
    lens.style.backgroundImage='none';
    hud.replaceChildren();
    el('feedback').textContent='';
    save();
    const page=chapter.scenes(s)[s.scene];
    lens.setAttribute('aria-label',page?.title || s.scene);
    if (s.scene==='menu') menu();
    else if (s.scene==='journal') s.pages.journal?collection():journal();
    else if (s.scene==='reset' || s.scene==='help') instructions();
    else if (page && !page.art) atlas(page);
    else story(page || bookPage());
    screen.focus({preventScroll:true});
  }
  lens.addEventListener('input',()=>{el('feedback').textContent='';});
  lens.addEventListener('click',e=>{
    if(e.target.closest('.fluke')) el('feedback').textContent='';
  });
  // A touch held across a scene change can synthesize a click on the new controls.
  let pressed;
  screen.addEventListener('pointerdown',e=>{if (e.isPrimary) pressed=e.target;},true);
  screen.addEventListener('click',e=>{
    if (e.detail && pressed && !pressed.isConnected) e.stopPropagation();
  },true);
  document.addEventListener('keydown',e=>{if(e.key==='Escape') back();});
  window.addEventListener('resize',fit);
  fit();
  render();
}
