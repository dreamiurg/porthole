'use strict';
{
  const el = id => document.getElementById(id);
  const lens = el('lens');
  const slot = 'one-more-night.wrong-island.v1';
  let s;
  try { s = chapter.restore(localStorage.getItem(slot)); }
  catch { s = chapter.start(); }
  const has = key => s.clues.includes(key);
  const icon = id => '<svg aria-hidden="true"><use href="#'+id+'"/></svg>';

  function save() {
    try { localStorage.setItem(slot,JSON.stringify(s)); }
    catch {
      el('saved').textContent = 'Session only';
      document.querySelector('.save svg').hidden = true;
    }
  }

  function journalArt() {
    if (has('boat') || has('balcony')) return 'journal:0';
    return has('letter') ? 'photo:0' : 'photo:1';
  }
  function journal() {
    const options = [['Close journal','back']];
    if (!has('letter')) options.push(s.place==='lisbon' ? ['Open the letter','letter'] : ['Return to Lisbon','@lisbon']);
    else options.push(['Letter','letter'],['Old print','photo']);
    if (has('tile')) options.push(['Tiles','pattern'],['Diary','diary']);
    if (has('boat') || has('balcony')) options.push(['Whale photo','keepsake']);
    if (has('mural')) options.push(['Mural','postcard']);
    if (has('solved')) options.push(['Iceland','north']);
    return {art:journalArt(),tag:'Field journal   /   Current lead',title:'The Wrong Island',
      body:has('letter') ? chapter.leads[chapter.goal(s)] : 'An unopened letter is waiting on the table in Lisbon.',
      note:'Visited  ·  '+s.visited.map(p => chapter.places[p].name).join('  /  '), options};
  }
  function tools() {
    if (s.scene==='journal') return journal();
    const common = {tag:'Field journal   /   Collection', options:[['Back to journal','back']]};
    return {
      menu:{art:journalArt(), tag:'One More Night   /   Chapter 01',title:'Your journey',
        body:'Touch the gold markers in a scene or choose an action. Open the atlas to travel. Your journal keeps the clues and your current lead.',
        options:[['Resume','back'],['Field journal','journal'],['Start over','reset']]},
      reset:{art:journalArt(),tag:'Journey menu', title:'Start a new trip?',
        body:'Starting over clears this chapter’s discoveries and replaces the saved journey in this browser.',
        options:[['Keep my journey','back'],['Erase and restart','erase']]},
      pattern:{...common,art:'alfama:1',title:'The white star',body:'A five-pointed star on the right fluke, painted in blue and white by the potter of Alfama.'},
      keepsake:{...common,art:s.lastShot==='boat'?'water:0':'water:1',title:'The whale off Faial',
        body:s.lastShot==='boat'?'From the skipper’s boat.':'From the hotel balcony, just before nightfall.',
        options:has('balcony') && has('boat') ? [['Other photograph','swap'],...common.options] : common.options},
      postcard:{...common,art:'marina:1',title:'Horta, after dark',body:'Your painting is still there, beside the little red sailboat.'},
    }[s.scene];
  }

  function visit(to) {
    if (to==='swap' && s.scene==='keepsake') s.lastShot=s.lastShot==='boat'?'balcony':'boat';
    else if (to==='erase' && s.scene==='reset') s=chapter.start();
    else if (to==='back') s.scene=s.trail.pop() || (s.scene===s.place ? 'menu' : s.place);
    else if (to.startsWith('@')) chapter.travel(s,to.slice(1));
    else chapter.follow(s,to);
    render();
    el('title').focus({preventScroll:true});
    window.scrollTo(0,0);
  }

  function button(name,action) {
    const b = document.createElement('button');
    b.type='button';
    b.setAttribute('aria-label',name);
    b.onclick=action;
    return b;
  }
  function choices(options) {
    const list = el('choices');
    list.replaceChildren();
    list.classList.toggle('compact',options.length>4);
    for (const [label,to,at] of options) {
      const action = () => to==='+paint' ? paintNext() : visit(to);
      const b = button(label,action);
      if (s.scene==='islands' || s.scene==='report' || s.scene==='explain') b.className='neutral';
      if (to==='erase') b.className='danger';
      if (s.scene==='arrival') b.innerHTML=icon('mail');
      b.append(label);
      b.insertAdjacentHTML('beforeend',icon('right'));
      list.append(b);
      if (!at) continue;
      const spot = button(label,action);
      spot.className='hot';
      spot.style.left=at[0]+'%';
      spot.style.top=at[1]+'%';
      spot.title=label;
      b.onpointerenter = () => spot.classList.add('lit');
      b.onpointerleave = () => spot.classList.remove('lit');
      lens.append(spot);
    }
  }

  function tiles() {
    const panel=document.createElement('div');
    panel.className='tiles';
    for (let i=0;i<4;i++) {
      const tile=document.createElement('span');
      tile.style.backgroundPosition=(i%2 ? '87.5%' : '70.4%')+' '+(i>1 ? '76.5%' : '39.3%');
      const name = ['upper left','upper right','lower left','lower right'][i];
      const b=button('Rotate '+name+' tile',()=>{
        chapter.turn(s,i);
        if (has('tile')) return visit('tiles');
        rotate();
        save();
      });
      function rotate() {
        tile.style.transform='rotate('+s.tiles[i]*90+'deg)';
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
    el('feedback').textContent = (s.paint.toString(2).split('1').length-1)+' / 9 sections painted';
  }
  function mural() {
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

  function showScene(page) {
    lens.replaceChildren();
    const [sheet,half]=(page.art || '').split(':');
    const wide = ['photo','water','port'].includes(sheet);
    lens.style.backgroundImage=sheet ? 'var(--'+sheet+')' : 'none';
    lens.style.backgroundSize=wide?'201% 100.5%':'204% 102%';
    lens.style.backgroundPosition=(half==='1' ? '99.1%' : '.9%')+' center';
    lens.setAttribute('aria-label',page.title);
    sceneControls(sheet);
    exitButton(sheet);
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
    slider.oninput=()=>pair.style.setProperty('--split',slider.value+'%');
    lens.append(pair);
  }
  function sceneControls(sheet) {
    if (!sheet) drawAtlas(lens,s.scene,s.visited,id=>visit(Object.hasOwn(chapter.places,id)?'@'+id:id));
    if (s.scene==='tiles' && !has('tile')) tiles();
    if (s.scene==='paint') mural();
    if (s.scene==='balcony' || s.scene==='boat') drawCamera(lens,s.scene,(success,hint)=>{
      if (!success) { el('feedback').textContent=hint; return; }
      s.lastShot=s.scene;
      chapter.record(s,s.scene);
      visit('caught');
    });
    if (s.scene==='caught' || s.scene==='keepsake') addWhale(lens);
    if (s.scene==='compare') comparePrints();
  }
  function exitButton(sheet) {
    const home = !s.trail.length && (s.scene===s.place || s.scene==='arrival');
    const b=button(home?'Journey menu':'Back',()=>visit(home?'menu':'back'));
    b.innerHTML=icon(home?'more':'right');
    b.className='undo'+(home?' menu-open':'');
    if (sheet && !['photo','port','water'].includes(sheet)) b.style.left='19.7%';
    lens.append(b);
  }
  function progress() {
    const count = [has('letter'),has('tile'),has('boat')||has('balcony'),has('mural'),has('solved')].filter(Boolean).length;
    const bar=el('progress');
    bar.replaceChildren();
    for(let i=0;i<5;i++) {
      const mark=document.createElement('i');
      if(i<count) mark.className='filled';
      bar.append(mark);
    }
    const caption=document.createElement('span');
    caption.textContent=count+' / 5 discoveries';
    bar.append(caption);
  }
  function coordinate(value,positive,negative) {
    const minutes=Math.round(Math.abs(value)*60);
    return Math.floor(minutes/60)+'°'+String(minutes%60).padStart(2,'0')+'′ '+(value<0 ? negative : positive);
  }
  function render() {
    const page=chapter.scenes(s)[s.scene] || tools();
    if (!page) {s.scene=s.place;return render();}
    const {name,region,point:[lon,lat]}=chapter.places[s.place];
    el('where').textContent=name+', '+region;
    el('coords').textContent=coordinate(lat,'N','S')+'  ·  '+coordinate(lon,'E','W');
    el('tag').textContent=page.tag;
    document.querySelector('main').classList.toggle('intro',s.scene==='arrival');
    el('title').textContent=page.title;
    if(s.scene==='arrival') el('title').innerHTML='The Wrong <br><em>Island</em>';
    el('prose').textContent=page.body;
    el('speech').hidden=!page.voice;
    el('voice').textContent=page.voice||'';
    el('note').hidden=!page.note;
    el('note').textContent=page.note||'';
    el('feedback').textContent='';
    for (const btn of document.querySelectorAll('nav button')) btn.setAttribute('aria-pressed',btn.dataset.go===s.scene);
    showScene(page);
    choices(page.options);
    progress();
    save();
  }
  lens.addEventListener('input',()=>{el('feedback').textContent='';});
  lens.addEventListener('click',e=>{
    if(e.target.closest('.fluke')) el('feedback').textContent='';
  });
  for (const btn of document.querySelectorAll('nav button')) {
    btn.onclick=()=>visit(s.scene===btn.dataset.go?'back':btn.dataset.go);
  }
  document.addEventListener('keydown',e=>{if(e.key==='Escape' && s.trail.length) visit('back');});
  render();
}
