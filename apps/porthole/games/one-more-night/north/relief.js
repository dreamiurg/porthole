// The coastline fixes the geography. Relief and sea colours are illustrative.
const reliefMaps=new Map();
function northRelief(root, coast, island) {
  // Rotating a road tile only changes the foreground.
  if(reliefMaps.has(coast)) return root.append(reliefMaps.get(coast));
  const canvas=document.createElement('canvas');
  canvas.className='weather';
  canvas.width=canvas.height=240;
  reliefMaps.set(coast,canvas);
  root.append(canvas);
  const c=canvas.getContext('2d'), outline=new Path2D(coast);
  let seed=8421;
  function random() {
    seed=seed*16807%2147483647;
    return seed/2147483647;
  }
  const noise=Float32Array.from({length:65536},random);
  function swell(x,y,k) {
    x/=k; y/=k;
    const i=Math.floor(y)*256+Math.floor(x), u=x%1, v=y%1;
    return (noise[i]*(1-u)+noise[i+1]*u)*(1-v)+(noise[i+256]*(1-u)+noise[i+257]*u)*v;
  }
  const pixel=(x,y,w,h,color)=>{c.fillStyle=color;c.fillRect(x,y,w,h);};
  const sea=reliefSea(c,outline,island);
  reliefWaves(sea,pixel,random);
  reliefSlopes(sea,pixel,random,swell,island);
  // Slopes start one cell in. Cover the mask that is left where land meets the edge.
  for(let y=1;y<240;y++)if(sea[y*960]>185)c.drawImage(canvas,1,y,1,1,0,y,1,1);
}

function reliefSea(c,outline,island) {
  c.save();
  if(island)c.translate(6,44);
  c.scale(.5,.5);
  c.lineJoin="round";
  c.fillStyle="#071953";
  c.fillRect(-60,-120,600,620);
  // Depth bands double as a mask for breaking waves.
  for(const [w,color] of [[160,"#082774"],[88,"#0a3999"],[48,"#075cc5"],[26,"#0489da"],[14,"#1ac5ee"],[8,"#9cfff6"]]){
    c.strokeStyle=color;
    c.lineWidth=w;
    c.stroke(outline);
  }
  c.fillStyle="#ff0000";
  c.fill(outline);
  c.restore();
  return c.getImageData(0,0,240,240).data;
}

function reliefWaves(sea,pixel,random) {
  for(let y=0;y<240;y++) for(let x=0;x<240;x++){
    const i=(y*240+x)*4;
    if(sea[i]>185)continue;
    const light=sea[i+1];
    if(random()<.06)pixel(x,y,1+Math.floor(random()*6),1,random()<.6?'#62cbff55':'#03105150');
    if(random()<.004 || (light>160 && random()<.13))pixel(x,y,2,1,'#dbfffa');
  }
}

function reliefSlopes(sea,pixel,random,swell,island) {
  const slopes=[
    ['#105574','#108974','#64af46','#a5d43a','#ffed74'],
    ['#194470','#256651','#579434','#9cc72f','#ebe654'],
    ['#132f69','#284e74','#698182','#b7ad77','#f4dc98'],
    ['#192e72','#3456a6','#6588cc','#a1ccea','#fff3c9'],
    ['#2857a2','#5692d8','#96d7ff','#e0faff','#fffdf1']
  ];
  // Light the ridges from the upper left, then paint rows from north to south.
  const heights=new Float32Array(240*240);
  const depth=island?14:19;
  for(let y=1;y<240;y++) for(let x=1;x<240;x++){
    const i=y*240+x;
    if(sea[i*4]<186)continue;
    const ridge=1-Math.abs(swell(x,y,9)*2-1);
    const rough=.43*swell(x,y,21)+.32*ridge+.17*swell(x,y,4)+.08*swell(x,y,2);
    const peak=(a,b,r)=>Math.max(0,1-Math.hypot(x-a,(y-b)*1.27)/r);
    const range=island ? Math.max(peak(155,170,33),peak(112,160,21),peak(134,196,15),peak(61,126,19),peak(178,148,16))
                       : Math.max(peak(47,64,48),peak(194,166,44),peak(70,208,48),peak(21,125,36));
    const z=heights[i]=Math.max(0,rough-.34)*(.45+range*1.55)+range*.42;
    const h=Math.floor(z*depth);
    const light=(z-heights[i-1])*26+(z-heights[i-240])*9+random()*.5-.25;
    const palette=slopes[z>.63?4:z>.46?3:z>.31?2:z>.13?1:0];
    const tint=palette[Math.max(0,Math.min(4,Math.round(2.3+light)))];
    const start=Math.min(y-h,y-Math.floor(heights[i-240]*depth));
    pixel(x,start,1,y-start+5,'#0b2353');
    pixel(x,start,1,y-start+3,'#66505b');
    pixel(x,start,1,y-start+1,'#dfb06d');
    pixel(x,start,1,y-h-start+1,tint);
  }
}
