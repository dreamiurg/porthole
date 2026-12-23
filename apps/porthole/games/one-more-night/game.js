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
    const count=[has('letter'),has('tile'),has('boat')||has('balcony'),has('mural'),has('solved')].filter(Boolean).length;
    const bar=node(deck,'div','progress');
    for (let i=0;i<5;i++) node(bar,'i',i<count?'filled':'');
    node(bar,'span','',count+' / 5');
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
    const letter=has('letter');
    const lead=letter ? chapter.leads[chapter.goal(s)] : 'An unopened letter is waiting on the table in Lisbon.';
    const panel=deck('Journal','Current lead');
    progress(panel);
    node(panel,'p','lead',lead);
    node(panel,'p','visited',s.visited.map(id=>chapter.places[id].name).join('  ·  '));
    if (letter) action(panel,'Collection',()=>show(1),'gold center-action','book');
    else if (s.place==='lisbon') action(panel,'Open the letter','letter','gold center-action','mail');
    else action(panel,'Return to Lisbon','@lisbon','gold center-action');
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
      art:'alfama:1',title:'The white star',body:'A five-pointed star on the right fluke, painted in blue and white by the potter of Alfama.',options};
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
      'Tap the gold markers to explore. The eye reveals the picture. Open the suitcase for the atlas and your journal. The book on a map gives you a clue.';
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
    const one=options.length===1;
    const row=node(hud,'div','choices'+(one?' single':''));
    for (const [label,to] of options) {
      const b=action(row,label,to,to==='erase'?'danger':one?'gold':'');
      if (label==='Next') {
        b.classList.add('read-next');
        b.insertAdjacentHTML('beforeend',icon('more'));
      }
    }
  }
  function read(page,part,options) {
    const note=part==='note', quote=part==='voice';
    const where={arrival:'Lisbon · Portugal',lisbon:'Lisbon · Alfama',horta:'Horta · Faial',madalena:'Madalena · Pico'};
    const heading=quote?'Eugene':note?secondHeading():(where[s.scene] || page.title);
    const panel=node(hud,'section','dialogue'+(quote?' quote':'')+(options.length===2?' two':''));
    const peek=button('View illustration',()=>showPicture(page));
    peek.className='reveal';
    const stamp=node(peek,'span','',heading);
    stamp.insertAdjacentHTML('beforeend',icon('eye'));
    panel.append(peek);
    node(panel,'p','',quote?'“'+page.voice+'”':page[part]);
    choices(options);
  }
  function secondHeading() {
    if (s.scene==='letter') return 'Inês';
    if (s.scene==='compare') return 'The morning ferry';
    if (s.scene==='diary') return 'Field notes';
    if (s.scene==='north') return 'The Wrong Island';
    return 'How to play';
  }
  function showPicture(page) {
    hud.replaceChildren();
    lens.replaceChildren();
    screen.className='viewing';
    illustrate(page,s.scene==='tiles' && !has('tile'));
    key('Back','back',render,lens.dataset.baked);
    key('Read','book',render,'right');
  }
  function routeOptions(page) {
    const panel=deck(page.title);
    const stack=node(panel,'div','stack');
    for (const [label,to] of page.options) action(stack,label,to);
  }
  function explore(page) {
    const places={lisbon:'Alfama',horta:'Horta',madalena:'Madalena'};
    node(hud,'div','area label',places[s.scene]);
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
  function tiles() {
    const panel=document.createElement('div');
    panel.className='tiles';
    for (let i=0;i<4;i++) {
      const tile=document.createElement('span');
      tile.style.backgroundPosition=(i%2 ? '87.5%' : '70.4%')+' '+(i>1 ? '76.5%' : '39.3%');
      const name = ['upper left','upper right','lower left','lower right'][i];
      let turns=s.tiles[i];
      const b=button('Rotate '+name+' tile',()=>{
        chapter.turn(s,i);
        if (has('tile')) return show(0);
        turns++;
        rotate();
        save();
      });
      function rotate() {
        tile.style.transform='rotate('+turns*90+'deg)';
        b.setAttribute('aria-label','Rotate '+name+' tile, flower points '+['northwest','northeast','southeast','southwest'][([0,1,3,2][i]+s.tiles[i])%4]);
      }
      rotate();
      b.append(tile);
      panel.append(b);
    }
    lens.append(panel);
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
    hud.querySelector('.brush').textContent='Paint '+count+' / 9';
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
      case 'tiles':
        node(hud,'div','cue','Tap to turn');
        return tiles();
      case 'paint': return mural();
      case 'compare':
        comparePrints();
        return choices(page.options);
      case 'boat':
        node(hud,'div','cue','Tap a tail');
        return camera();
      case 'balcony': return camera();
      default: return explore(page);
    }
  }
  function activity(page) {
    if (page.options.length && page.options.every(o=>o[2]) && page.options.length>1) return 'Explore';
    if (s.scene==='tiles' && !has('tile')) return 'Turn the tiles';
    return {compare:'Compare prints',paint:'Start painting',boat:'Use the camera',balcony:'Use the camera'}[s.scene];
  }
  function illustrate(page,reading) {
    const art=s.scene==='tiles' && !has('tile') && reading ? 'port:1' : page.art;
    const [sheet,half]=art.split(':');
    const wide=['photo','water','port'].includes(sheet);
    lens.style.backgroundImage='var(--'+sheet+')';
    lens.style.backgroundSize=wide?'201% 100.5%':'204% 102%';
    lens.style.backgroundPosition=(half==='1' ? '99.1%' : '.9%')+' center';
    lens.dataset.baked=wide?'':'baked';
    if (reading && (art==='lisbon:1' || art==='journal:1')) {
      screen.className='portrait';
      lens.style.backgroundPositionY=page.art==='lisbon:1'?'-148px':'-116px';
      lens.dataset.baked='';
    } else if (s.scene==='caught' || s.scene==='keepsake') addWhale(lens);
    else if (s.scene!=='postcard') addAmbience(lens,art);
  }
  function pages(page,task) {
    const frames=['body'];
    if (s.scene==='arrival') frames.unshift('cover');
    if (['photo','caught','ending','north','pattern','keepsake','postcard'].includes(s.scene) ||
        (s.scene==='tiles' && has('tile')) || (s.scene==='harbour' && has('mural'))) frames.unshift('picture');
    if (page.voice) frames.push('voice');
    if (page.note) frames.push('note');
    if (task) frames.push('play');
    else if (page.options.length>2) frames.push('decide');
    return frames;
  }
  function story(page) {
    const task=activity(page);
    const frames=pages(page,task);
    const n=s.pages[s.scene] || 0;
    if (n>=frames.length) return show(frames.length-1);
    const part=frames[n], next=frames[n+1];
    if (part==='decide') {
      routeOptions(page);
      corners();
      return;
    }
    illustrate(page,['body','voice','note'].includes(part));
    if (part==='cover') opening();
    else if (part==='picture') {
      const tiled=s.scene==='tiles'||s.scene==='pattern';
      action(hud,s.scene==='photo'?'Study the print':'Continue',()=>show(n+1),
        'center-action gold '+(tiled?'solved':'continue'));
    }
    else if (part==='play') play(page);
    else {
      const caption=next==='play'?task:next==='decide'?'Choose':'Next';
      read(page,part,next?[[caption,()=>show(n+1)]]:page.options);
    }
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
  document.addEventListener('keydown',e=>{if(e.key==='Escape') back();});
  window.addEventListener('resize',fit);
  fit();
  render();
}
