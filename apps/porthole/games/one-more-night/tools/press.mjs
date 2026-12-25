// Run only inside the packing browser. Ask the chapter renderer for the artwork,
// actual touch shapes and destinations, without shipping an HTML engine on the board.
export function stage(c) {
  const state=chapter.start();
  state.scene=c.scene;
  if(['horta','caught','harbour','balcony','boat','paint'].includes(c.scene))state.place='horta';
  if(['madalena','ferry','deckhand'].includes(c.scene))state.place='madalena';
  state.pages={[c.scene]:c.page};
  state.trail=c.title?['arrival']:['arrival','letter'];
  if(c.name==='Cover'||c.name==='ReplayTitle')state.trail=[];
  state.clues=c.clues.slice();
  if(c.opening)state.stops=[{place:'lisbon',scene:'letter',trail:['arrival'],pages:{arrival:5}}];
  if(c.flag)state.clues.push('pennant');
  if(c.print)state.clues.push('print');
  if(c.stage===3&&c.shot==='balcony')state.clues.splice(2,1,'balcony');
  if(c.visited&1)state.visited.push('madalena');
  if(c.visited&2)state.visited.push('horta');
  state.lastShot=c.shot;
  if(state.clues.includes('tile')){state.order=[0,1,2,3];state.tiles.fill(0)}
  window.setCard(state,c);
}
export function prepare(c) {
  const find=selector=>document.querySelector(selector);
  const hide=selector=>document.querySelectorAll(selector).forEach(e=>e.style.visibility='hidden');
  if(c.inspect)find('[aria-label="'+c.inspect+'"]').click();
  if(c.name==='Sea')hide('.whale-camera .fluke');
  if(c.name==='Dawn')hide('.whale-camera .light,.whale-camera .thumb,.whale-camera .finder');
  if(c.name==='Compare'){
    hide('.compare span');
    find('.compare').style.setProperty('--split','100%');
  }
  if(c.scene==='atlantic')hide('#lens svg');
  if(['Cover','Menu','MenuEarly'].includes(c.name)){
    const b=document.createElement('button');
    b.className='action center-action';
    b.textContent='II · Iceland';
    b.onclick=()=>{window.route='iceland'};
    if(c.name==='Menu'){
      find('.menu .grid').style.top='157px';
      for(const key of document.querySelectorAll('.menu .grid button'))key.style.cssText='height:92px;gap:2px';
      for(const icon of document.querySelectorAll('.menu .grid svg'))icon.style.height='42px';
      find('.menu .center-action').style.top='332px';
      b.style.top='258px';
    }else b.style.top=c.name==='Cover'?'280px':'330px';
    find('#hud').append(b);
  }
  if(c.name==='NorthText'){
    const b=find('.choices button:last-child');
    b.textContent='Go to Iceland';
    b.onclick=()=>{window.route='iceland'};
  }
  if(c.scene==='menu'||c.name==='Cover'){
    const b=document.createElement('button');
    b.className='key right';
    b.ariaLabel='Home';
    b.innerHTML='<i><svg viewBox="0 0 24 24"><path fill="#fff1ce" d="M1 11L12 2 23 11V14H20V22H14V15H10V22H4V14H1Z"/></svg></i>';
    b.onclick=()=>{window.route='home'};
    find('#hud').append(b);
    if(c.name==='Cover'){b.style.left='395px';b.style.top='135px'}
  }
}
export function composition(c) {
  const find=selector=>document.querySelector(selector);
  const p=c.scene==='arrival'?chapter.intro[c.page-1]||window.pageInfo:window.pageInfo;
  const art=c.scene==='arrival'&&!c.page?'lisbon:1':c.page&&p?.playArt?p.playArt:p?.art;
  const full=!!(find('.dialogue,.note,.continue') && art && p.layout!=='invite' &&
    ['family','visit','photo','travel','clues','coast'].includes(art.split(':')[0]));
  return {art,full,crop:c.name==='Mural'?0:p?.crop||0,moving:!!find('.ambience')};
}

export function targets({commands,scene,page}) {
  window.targetsByElement=new Map();
  const id=name=>{
    const k=commands.indexOf(name);
    if(k<0)throw Error('Unknown route '+name+' on '+scene);
    return k+1;
  };
  for(const b of document.querySelectorAll('button')){
    if(b.closest('.tiles,.whale-camera')||b.classList.contains('brush'))continue;
    if(scene==='globe'&&!page&&!b.classList.contains('key'))continue;
    window.route='';
    if(['Stripes','Mountain'].includes(b.ariaLabel))window.route=b.ariaLabel.toLowerCase();
    else b.onclick();
    window.targetsByElement.set(b,id(window.route));
  }
}
export function touchMap({commands,scene,page}) {
  const buttons=window.targetsByElement;
  const cells=[];
  const map=page===0&&['atlantic','islands'].includes(scene)?document.querySelector('#lens canvas'):null;
  for(let y=1;y<480;y+=3){
    for(let x=1;x<480;x+=3){
      const e=document.elementFromPoint(x,y);
      let code=buttons.get(e?.closest('button'))||0;
      if(map && e===map){
        window.route='';
        map.onclick({clientX:x,clientY:y});
        if(window.route){
          code=commands.indexOf(window.route)+1;
          if(!code)throw Error('Unknown map route '+window.route);
        }
      }
      if(code&&e.matches('.spot path'))code|=128;
      cells.push(code);
    }
  }
  for(const code of buttons.values())if(!cells.includes(code)&&!cells.includes(code|128))throw Error('Unreachable '+commands[code-1]);
  return btoa(String.fromCharCode(...cells));
}

// Record moving 2x pixels only. Anything under a label or below a caption
// is hidden, just as it was behind the HUD in the original composition.
export async function occlusion() {
  const size=240;
  const blocked=window.blocked=new Uint8Array(size*size);
  for(const el of document.querySelectorAll('#hud > :not(.spot),.spot span')){
    if(el.classList.contains('paint'))continue;
    const b=el.getBoundingClientRect();
    for(let y=Math.max(0,Math.floor(b.top/2)-2);y<=b.bottom/2+2;y++)
      blocked.fill(1,y*size+Math.max(0,Math.floor(b.left/2)-2),y*size+Math.min(size,Math.ceil(b.right/2)+3));
  }
  // A portrait stands above its caption. Hide only the motion behind the figure.
  const portrait=document.querySelector('.eugene');
  if(!portrait)return;
  const art=new Image(),b=portrait.getBoundingClientRect(),css=getComputedStyle(portrait);
  art.src=css.backgroundImage.split('"')[1];
  await art.decode();
  const w=b.width*2,h=w*art.height/art.width;
  const [x,y]=css.backgroundPosition.split(' ').map(parseFloat);
  const c=document.createElement('canvas').getContext('2d',{willReadFrequently:true});
  c.canvas.width=c.canvas.height=480;
  c.beginPath();c.rect(b.left,b.top,b.width,b.height);c.clip();
  c.drawImage(art,b.left+(b.width-w)*x/100,b.top+(b.height-h)*y/100,w,h);
  const pixels=c.getImageData(0,0,480,480).data;
  for(let i=3;i<pixels.length;i+=4)if(pixels[i]>48){
    const n=(i-3)/4;
    blocked[Math.floor(n/960)*size+Math.floor(n%480/2)]=1;
  }
}
export function motion({art,crop,crew}) {
  const v=ambience[art],size=240,blocked=window.blocked;
  const ctx=document.createElement('canvas').getContext('2d',{willReadFrequently:true});
  ctx.canvas.width=ctx.canvas.height=size;
  const frames=[];
  for(let n=0;n<172;n++){
    ctx.setTransform(1,0,0,1,0,0);ctx.clearRect(0,0,size,size);
    ctx.translate(0,-crop/2);
    if(v.people||crew)streetLife(ctx,art,n);
    if(v.steam)coffeeSteam(ctx,n,v.steam);
    if(v.leaves)branches(ctx,n,v.leaves);
    v.sea?.forEach(r=>ripples(ctx,n,r,false));
    v.gold?.forEach(r=>ripples(ctx,n,r,true));
    if(v.birds)gulls(ctx,n,v.birds);
    if(v.petals)petals(ctx,n,v.petals);
    v.lights?.forEach(([x,y],i)=>{
      const r=Math.max(0,3-Math.floor(Math.abs(6-(n+11*i)%53)/2));
      ctx.fillStyle='#fff9d7';ctx.fillRect(x-r,y,r*2,1);ctx.fillRect(x,y-r,1,r*2);
    });
    const pixels=ctx.getImageData(0,0,size,size).data,frame=[];
    for(let i=0;i<size*size;i++) {
      const k=4*i;
      if(blocked[i]||pixels[k+3]<48)continue;
      const rgb=((pixels[k]>>3)<<11)|((pixels[k+1]>>2)<<5)|(pixels[k+2]>>3);
      frame.push(i,rgb);
    }
    frames.push(frame);
  }
  let step=1;
  while(frames.filter((_,i)=>!(i%step)).reduce((sum,a)=>sum+a.length+2,2)>480*480)step++;
  const selected=frames.filter((_,i)=>!(i%step)),out=[selected.length,80*step];
  for(const row of selected)out.push(row.length/2,...row);
  const bytes=new Uint8Array(new Uint16Array(out).buffer),parts=[];
  for(let i=0;i<bytes.length;i+=8192)parts.push(String.fromCharCode(...bytes.subarray(i,i+8192)));
  return btoa(parts.join(''));
}
