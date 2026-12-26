// Motion lives on the scenery grid. The postcard and portrait layers are still images.
function northWeather(root, name, cleanup) {
  if (matchMedia('(prefers-reduced-motion: reduce)').matches) return;
  const canvas=document.createElement('canvas');
  canvas.width=canvas.height=240;
  canvas.className='weather';
  const c=canvas.getContext('2d');
  root.append(canvas);
  const {advance, dot, water, steam, rain, spray, sky}=northBrushes(c);
  function dust(tick){
    for(let i=0;i<14;i++) dot(40+i*67%164,116-(i*31+tick/3)%95,1,1,'#fff1a185');
  }
  const scenes={
    strait: () => { water(51,21,62,115); water(119,32,4,21); water(148,24,217,21); },
    town: tick => { gulls(c,tick,[90,28]); water(138,17,74,115); },
    port: tick => { gulls(c,tick,[0,46]); water(196,42,61,173); water(129,50,188,50); },
    night: () => { sky(); water(142,68); },
    falls: () => { spray(false); water(141,29); },
    pair: () => spray(true),
    trio: () => water(42,21,85,80),
    drive: () => water(73,16,91,138),
    cabin: () => water(108,6,79,81),
    whales: () => { water(111,43); water(183,40); },
    window: () => water(103,25,162,72),
    cafe: () => { rain(74,40,139,62); steam(116,144); steam(159,144); },
    laugh: () => { rain(118,20,95,39); steam(107,166); steam(161,170); },
    jon: tick => { gulls(c,tick,[167,29]); water(97,16,174,55); },
    passenger: () => water(88,24,180,54),
    jonsnap: () => water(64,32,5,38),
    wheelman: () => water(64,32,5,38),
    sol: () => water(78,7,192,44),
    sunset: () => water(113,95),
    table: tick => { coffeeSteam(c,tick,[51,186]); petals(c,tick,[19,14,35,122]); },
    mail: tick => petals(c,tick,[65,32,100,155]),
    museum: dust,
    ines: dust
  };
  const scene=Object.hasOwn(scenes,name) ? scenes[name] : null;
  function draw(){
    const tick=advance();
    c.clearRect(0,0,240,240);
    scene?.(tick);
  }
  draw();
  const id=setInterval(draw,90);
  cleanup(()=>clearInterval(id));
}

function northBrushes(c) {
  let tick=0;
  const advance=()=>++tick;
  function dot(x,y,w,h,color) {
    c.fillStyle=color;
    c.fillRect(Math.round(x),Math.round(y),w,h);
  }
  function water(y,h,x=0,w=240) {
    for(let i=0;i<34;i++) {
      const phase=(tick+i*7)%31;
      if(phase>14) continue;
      const px=x+(i*137+Math.floor((tick+7*i)/31)*11)%w;
      const py=y+i*23%h;
      dot(px+phase/4,py,2+Math.floor((7-Math.abs(phase-7))/2),1,phase>3 && phase<10?'#fff9cfec':'#fffddf70');
      if(phase===6 && i%3===0) dot(px+3,py-2,1,5,'#fffef7');
    }
  }
  function steam(x,y) {
    for(let i=0;i<2;i++) for(let j=0;j<12;j++) {
      const a=(tick+i*13+j)%30;
      if(a<23) dot(x+Math.sin(a/4+tick/7)*2+i*4,y-a,2,2,'#fffbec42');
    }
  }
  function spray(pair) {
    for(let i=0;i<60;i++) {
      const x=12+i*61%217,y=(pair?29:57)+i*13%10;
      const fall=(tick*3+i*19)%(pair?17:44);
      dot(x,y+fall,1,3,'#f6fdff94');
      if(!pair) dot(x+fall/6,117-fall/3,2,2,'#e6ffff5e');
    }
  }
  function rain(x,y,w,h) {
    for(let i=0;i<34;i++) {
      const dy=(i*19+tick*5)%h,px=x+(i*73)%w;
      dot(px-dy*.04,y+dy,1,5,'#ddfaff75');
    }
  }
  function sky() {
    for(let i=0;i<38;i++) {
      const v=1+Math.round(Math.sin((tick+i*24)/7));
      if(v) dot(i*43%230,9+i*71%57,v,v,'#ffffe2');
    }
    for(let i=0;i<46;i++) {
      const h=Math.round(13+7*Math.sin((i+tick/6)/4));
      dot(22+3*i,5+Math.sin(i/4)*6,3,h,'#70ffca17');
    }
  }
  return {advance, dot, water, steam, rain, spray, sky};
}

// The whales rise through a horizontal waterline. The smaller one surfaces a beat later.
function watchBay({root,backdrop,button,win,cleanup}) {
  backdrop('sunset');
  const layer=document.createElement('canvas');
  layer.width=layer.height=240;
  layer.className='weather';
  root.append(layer);
  const c=layer.getContext('2d');
  const pixel=(x,y,w,h,ink)=>{
    c.fillStyle=ink;
    c.fillRect(Math.round(x),Math.round(y),Math.ceil(w),Math.ceil(h));
  };
  function whale(t,x,y,k){
    if(t<0||t>1)return;
    const arch=Math.sin(Math.PI*t);
    const head=x+28*t;
    for(let i=-54;i<=54;i++){
      const u=i/54;
      const dorsal=Math.max(0,1-Math.abs(i+15+6*t)/6)*7;
      const h=Math.round((19*(arch-.52*u*u-.27)+dorsal)*k);
      if(h<=0)continue;
      const col=head+i*k;
      pixel(col,y-h,1,h,'#13203e');
      pixel(col,y-h,1,1,'#ffd599');
      if(h>3)pixel(col,y-h+1,1,Math.min(3,h-1),'#5a5391');
      if(h>6&&(i*31)%5<=0)pixel(col,y-h+3,1,1,'#3e406d');
    }
    for(let i=0;i<32;i++){
      const a=(i*.618+t*3)%1;
      pixel(head+(i*47%104-52)*k*arch,y+4*a,2+2*arch,1,i%2?'#ace8f5':'#fff7c7');
    }
    if(t<.18||t>.58)return;
    const p=(t-.18)*2.5;
    for(let i=0;i<100;i++){
      const a=(i*59%101)/100;
      const u=(i*73%99)/49-1;
      const height=37*(.55+.45*a)*Math.sin(Math.PI*p);
      pixel(head+k*(23+u*height*.45-18*p),y-k*(height+7),1,2,'#ffefd294');
    }
  }
  const still=matchMedia('(prefers-reduced-motion: reduce)').matches;
  let frame=still?45:0, finishing=false;
  function draw(){
    c.clearRect(0,0,240,240);
    const phase=(frame%158)/110;
    whale(phase+0.16,70,134,1);
    whale(phase,148,149,.69);
    if(finishing && frame>=116)return win();
    frame+=finishing?10:1;
  }
  if(!still){
    const timer=setInterval(draw,55);
    cleanup(()=>clearInterval(timer));
  }
  draw();
  button('Look back at Jón',240,398,222,68,()=>{
    if(finishing)return;
    if(still || frame>=116)return win();
    finishing=true;
  });
}
