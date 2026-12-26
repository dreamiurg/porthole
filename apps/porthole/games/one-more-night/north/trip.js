'use strict';
{
  const dial=document.querySelector('#dial'),root=document.querySelector('#scene'),nav=document.querySelector('#nav');
  const toast=document.querySelector('#toast');
  const slot='one-more-night.captain.v1';
  const number=id=>northStory.findIndex(b=>b[0]===id);
  const book={pages:{},at:0,far:0};
  let writing=true, overlay='title', cleanupList=[], message, pulse, replay, skip;
  try {
    const saved=JSON.parse(localStorage.getItem(slot));
    if(saved?.pages && typeof saved.pages==='object') {
      const at=number(saved.at),far=number(saved.far);
      if(at>=0 && at<=far && !Array.isArray(saved.pages)) {
        book.at=at;
        book.far=far;
        book.pages=saved.pages;
        book.pictureSeen=saved.pictureSeen===true;
      }
    }
  } catch { writing=false; }
  function save() {
    try { localStorage.setItem(slot,JSON.stringify({at:northStory[book.at][0],far:northStory[book.far][0],pages:book.pages,pictureSeen:book.pictureSeen})); }
    catch { writing=false; }
  }
  function fit(){dial.style.setProperty('--fit',Math.min(innerWidth,innerHeight)/480);}
  addEventListener('resize',fit);
  fit();
  function node(name,cls,text,parent=root) {
    const e=document.createElement(name);
    e.className=cls;
    if(text)e.textContent=text;
    parent.append(e);
    return e;
  }
  function box(e,x,y,w,h){
    Object.assign(e.style,{left:x-w/2+'px',top:y-h/2+'px',width:w+'px',height:h+'px'});
    return e;
  }
  const sheets={
    places:['town','falls','port','night'],sea:['drive','cabin','whales','fluke'],
    past:['wheelman','jonsnap','passenger','sunset'],friends:['jon','sol','museum','cafe'],album:['pair','trio','window','laugh'],
    actor:['cup','mapman','rain','camera'],marina:['wall','mural'],visit:['table','ines'],travel:['tram','mail'],family:['eugene','gift']
  };
  function pic(name,x=240,y=240,w=480,h=480) {
    const [sheet,frames]=Object.entries(sheets).find(([,names])=>names.includes(name));
    const i=frames.indexOf(name);
    const e=box(node('div','pic '+sheet+' '+(frames.length===2?'wide':'sheet')),x,y,w,h);
    e.style.setProperty('--x',i%2?'99.5%':'.5%');
    e.style.setProperty('--y',i>=2?'99.5%':'.5%');
    if(name==='window'||name==='passenger')e.classList.add(name);
    if(name==='port')e.innerHTML='<svg viewBox="0 0 480 480" class="flag"><g transform="translate(272 110)">'+dockScenes.duckFlag()+'</g></svg>';
    return e;
  }
  function cleanup(fn){cleanupList.push(fn);}
  function backdrop(name){
    root.dataset.art=name;
    pic(name);
    northWeather(root,name,cleanup);
  }
  function svg(str){
    const el=document.createElementNS('http://www.w3.org/2000/svg','svg');
    el.setAttribute('viewBox','0 0 480 480');
    el.setAttribute('class','page');
    el.setAttribute('shape-rendering','crispEdges');
    el.innerHTML=str;
    root.append(el);
    return el;
  }
  function button(label,...args) {
    const [x,y,w,h,fn,kind='gold']=args;
    const el=box(node('button',kind,label),x,y,w,h);
    el.type='button';
    el.setAttribute('aria-label',label);
    el.onclick=fn;
    return el;
  }
  function label(txt,x,y) {
    const e=node('div','label',txt);
    Object.assign(e.style,{left:x+'px',top:y+'px',whiteSpace:'nowrap'});
    return e;
  }
  function caption(title,body) {
    const panel=node('div','mission');
    node('b','',title,panel);
    node('span','',body,panel);
  }
  // Each puzzle passes the middle of a band clear of the names, dates and task on its page.
  function say(txt,y=330) {
    toast.hidden=false;
    toast.textContent=txt;
    toast.style.top=y+'px';
    toast.classList.toggle('between',y<150);
    clearTimeout(message);
    message=setTimeout(()=>toast.hidden=true,1750);
  }
  function jump(n) {
    replay=null;
    const previous=root.dataset.art;
    const forward=overlay==='title' ? !book.far : !overlay && n===book.at+1;
    book.at=n;
    book.far=Math.max(n,book.far);
    overlay='';
    save();
    render();
    if(forward && root.dataset.art!==previous && root.querySelector('.talk'))
      root.classList.add('arriving');
  }
  function open(key){overlay=key;render();}
  let albumReturn;
  function memories(){albumReturn=overlay;open('album');}
  function back(){
    if(overlay==='album') return open(albumReturn);
    if(overlay) return open(overlay==='menu'?'':'menu');
    if(book.at===0) return open('title');
    jump(book.at-1);
  }
  function pad(label,x,action,path) {
    const talk=root.querySelector('.talk');
    let y=overlay==='title'?350:116;
    if(talk) {
      // The group picture has faces right against both edges of the caption.
      const group=root.dataset.art==='trio';
      const inset=group?109:48;
      x=x<240?inset:480-inset;
      y=group?91:talk.offsetTop-19;
    }
    const globe=!overlay && northStory[book.at][0]==='globe';
    if(globe) { x=x<240?88:392; y=120; }
    // At the top they would hide two rocks that stop the ducks.
    if(!overlay && northStory[book.at][0]==='ducks') { x=x<240?146:334; y=406; }
    const el=button(label,x,y,68,68,action,globe?'round raised':'round');
    el.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true"><path fill="currentColor" d="'+path+'"/></svg>';
    nav.append(el);
  }
  function controls() {
    if(overlay!=='title') pad('Back',80,back,'M2 11h2V9h2V7h2V5h2V3h3v6h9v6h-9v6h-3v-2H8v-2H6v-2H4v-2H2Z');
    if(!overlay || overlay==='title') pad('Journal',overlay==='title'?390:400,()=>open('menu'),'M1 4h9v2h4V4h9v16h-9v2h-4v-2H1ZM4 7v10h6V7zm10 0v10h6V7z');
  }
  function title() {
    backdrop('night');
    const tag=label('ONE MORE NIGHT   /   II',240,57);
    tag.classList.add('subtitle');
    for(const [text,y,w] of [["THE",85,120],["CAPTAIN'S",138,390],["FIRST TRIP",201,390]]) {
      const line=titleLine(text,y===201);
      line.className='title';
      Object.assign(line.style,{width:w+'px',top:y+'px'});
      root.append(line);
    }
    label('I C E L A N D',240,305);
    const started=book.far>0;
    button(started?'Continue':'Start Iceland',240,391,202,68,()=>jump(book.at));
    if(started) controls();
    if(!writing) node('div','no-store','Saving is unavailable');
  }
  function menu() {
    backdrop('night');
    node('div','scrim');
    if(overlay==='reset'){
      caption('New trip','Clear this chapter’s progress?');
      button('Keep my trip',240,217,235,69,()=>open('menu'));
      button('Start over',240,318,209,68,()=>{book.pages={};book.pictureSeen=false;book.far=0;jump(0);},'navy');
    } else if(overlay==='album'){
      const page=book.pages.group;
      caption('Trip memories','Tap a photo to look closer.');
      const prints=[['portrait','pair'],['harbour','port'],['watch','window'],['party','trio']];
      if(page?.cover==='port')prints.reverse();
      prints.forEach(([id,name],i)=>{
        const x=168+i%2*144,y=i<2?185:326;
        if(number(id)<=book.far){
          pic(name,x,y,126,126).classList.add('framed');
          button('View '+name,x,y,132,132,()=>open('print-'+name),'clear');
        } else label('?',x,y);
      });
    } else if(overlay.startsWith('print-')){
      backdrop(overlay.slice(6));
      button('Return to photos',240,240,480,480,()=>open('album'),'view');
    } else {
      const [,act]=northActs.filter(([id])=>number(id)<=book.at).pop();
      caption('My trip',act);
      button('Continue',240,164,220,67,()=>open(''));
      button('Trip memories',240,244,220,67,memories,'navy');
      button('Title screen',240,324,210,67,()=>open('title'),'navy');
      button('Start over',240,401,162,66,()=>open('reset'),'navy').classList.add('small');
    }
  }
  function storyArt(art) {
    if(art==='cover') {
      root.dataset.art=art;
      pic('night');
      node('div','scrim');
      node('div','book-cover','JÓN  ·  HÚSAVÍK');
      pic(book.pages.group?.cover==='port'?'trio':'pair',245,166,194,194).classList.add('framed');
    } else if(art==='wheelman' || art==='snapshot') {
      root.dataset.art=art;
      pic(art==='wheelman'?'town':'falls');
      const print=pic(art==='wheelman'?'wheelman':'pair',240,163,art==='snapshot'?212:235,235);
      print.classList.add('framed');
      if(art==='snapshot')print.classList.add('solo');
    } else if(art==='timerDial') {
      root.dataset.art=art;
      pic('falls');
      svg(cameraScenes.timer);
    } else if(art==='dusk') {
      root.dataset.art=art;
      pic('port').classList.add('dusk');
    } else backdrop(art);
  }
  function story([id,art,who,words,next,actor]){
    if(id==='last' && ['pair','trio','whales'].includes(book.pages.send?.card)) art=book.pages.send.card;
    storyArt(art);
    // Anchor the frame at the bottom so revealing it never moves the scene.
    const zoom={whales:1.34,cafe:1.36,port:1.16,dusk:1.16,pair:1.06,trio:1.12}[art];
    if(zoom){
      const origin=art==='whales'?'65% bottom':'center bottom';
      for(const layer of root.children) Object.assign(layer.style,{transformOrigin:origin,transform:'scale('+zoom+')'});
    }
    // The figures are cut off a little above the foot of their sheet. Keep that edge past the glass.
    if(actor) pic(actor,160,259,486,486);
    const talk=node('div','talk');
    const p=node('p','',' '+words,talk);
    if(p.offsetHeight<28)p.classList.add('short');
    p.prepend(node('span','speaker',who,p));
    if(p.offsetHeight>52)talk.classList.add('long');
    const advance=button(next,240,410,Math.min(242,Math.max(162,next.length*11+34)),68,()=>jump(book.at+1));
    if(next.length>19) advance.classList.add('small');
    const hint=book.pictureSeen ? null : label('Tap for full picture',240,48);
    hint?.classList.add('picture-hint');
    const view=button('View full picture',240,talk.offsetTop/2,480,talk.offsetTop,()=>{
      // While the picture is already unobstructed, a tap should bring the words back.
      const preview=wordless();
      root.classList.remove('arriving');
      if(preview)return;
      const hidden=root.classList.toggle('viewing');
      if(hint?.isConnected) {
        hint.remove();
        book.pictureSeen=true;
        save();
      }
      view.setAttribute('aria-label',hidden?'Show dialogue':'View full picture');
    },'view');
  }
  function puzzle(beat){
    const [id,kind]=beat;
    const state=replay || (book.pages[id]||={});
    // Early pages reopen in place. Later chapters share a neutral journal card.
    if(state.done && book.at>number('flight')) {
      backdrop('night');
      node('div','scrim');
      caption('In the journal','You’ve done this part.');
      button('Continue',240,223,206,68,()=>jump(book.at+1));
      button('Try again',240,316,180,68,()=>{replay={};render();},'navy');
      return;
    }
    function win(){state.done=true;book.pages[id]=state;jump(book.at+1);}
    const play={wild:duckPuzzle,sea:seaPuzzle,camera:cameraPuzzle,map:mapPuzzle,dock:dockPuzzle}[kind]||shorePuzzle;
    play(id,{root,state,svg,button,caption,label,pic,backdrop,say,redraw,win,save,cleanup,glow,show,render});
  }
  function redraw(){save();render();}
  // A short scene that a tap can cut short. What it leads to is already saved.
  function show(ms,done,wait=0) {
    const from=performance.now()+wait;
    const end=()=>{clearTimeout(timer);skip=null;done();};
    // Keep a pressed navigation button alive through the nest timeout.
    const finish=()=>{
      if(navHeld)timer=setTimeout(finish,80);
      else end();
    };
    let timer=setTimeout(finish,ms);
    skip=e=>e.timeStamp>=from && end();
    cleanup(()=>{clearTimeout(timer);skip=null;});
  }
  function render() {
    cleanupList.splice(0).forEach(fn=>fn());
    root.className='';
    delete root.dataset.art;
    root.replaceChildren();
    nav.replaceChildren();
    toast.hidden=true;
    const beat=northStory[book.at];
    dial.dataset.land=!overlay&&book.at<number('globe')?'lisbon':'iceland';
    if(overlay==='title')return title();
    if(overlay)menu();
    else if(beat[0]==='end') {
      backdrop('night');
      caption('The End','The Captain’s First Trip');
      button('Trip memories',240,307,207,67,memories);
      button('Home',240,393,156,67,()=>open('title'),'navy');
    } else if(beat.length>=5) story(beat);
    else puzzle(beat);
    if(!overlay.startsWith('print-')) controls();
  }
  function glow() {
    root.classList.remove('pulse');
    void root.offsetWidth;
    root.classList.add('pulse');
    clearTimeout(pulse);
    pulse=setTimeout(()=>root.classList.remove('pulse'),900);
  }
  root.addEventListener('click',e=>{if(e.target===root)glow();});
  // The second tap of a double tap must not press what has just appeared under it. Back, Back is deliberate.
  // A third tap in the same burst belongs to it too. A fourth gets through, so steady tapping turns pages.
  let last,down,skipped,navHeld=false;
  for(const type of ['pointerup','pointercancel','blur'])addEventListener(type,()=>{navHeld=false;},true);
  const soon=(e,ms)=>last && e.timeStamp-last.time<ms && Math.hypot(e.clientX-last.x,e.clientY-last.y)<12;
  const page=()=>book.at+overlay;
  const wordless=()=>getComputedStyle(root.querySelector('.talk')).visibility==='hidden';
  const view=()=>[page(),!!replay,root.matches('.viewing'),root.matches('.arriving')].join();
  dial.addEventListener('pointerdown',e=>{
    down=page();
    navHeld=nav.contains(e.target);
    skipped=!!skip && !navHeld;
    if(skipped && !soon(e,260)) {
      skip(e);
      last={view:view(),time:e.timeStamp,x:e.clientX,y:e.clientY};  // Its click can go missing right after a swipe.
    }
  },true);
  dial.addEventListener('click',e=>{
    if(!e.detail)return;
    const now=view(),back=nav.contains(e.target),label=e.target.closest('button')?.ariaLabel;
    if(skipped) {  // The tap that skips a scene does nothing else.
      last={view:now,time:e.timeStamp,x:e.clientX,y:e.clientY};
      return e.stopPropagation();
    }
    // Only a pause ends the burst where a tap takes the words off the picture.
    const calm=label==='View full picture' && !wordless();
    const again=soon(e,calm?800:450) && (last.view!==now || last.label!==label) && !(back && last.back);
    if(again && (calm || !last.echoed)) Object.assign(last,{time:e.timeStamp,echoed:true});
    if(again || down!==page()) return e.stopPropagation();  // A map can turn the page before its click arrives.
    last={view:now,time:e.timeStamp,x:e.clientX,y:e.clientY,back,label};
  },true);
  addEventListener('keydown',e=>{
    if(e.key!=='Escape')return;
    if(root.classList.contains('viewing'))root.querySelector('.view').click();
    else if(overlay.startsWith('print-'))open('album');
    else if(overlay!=='title')back();
  });
  render();
}
