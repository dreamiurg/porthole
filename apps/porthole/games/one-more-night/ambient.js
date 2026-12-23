// Coordinates on the 240px art grid. Water rectangles follow the shoreline, even in the night views.
const ambience = {
  'lisbon:1': {
    birds:[143,80], petals:[94,24,31,171],
    leaves:[[56,36,-1],[217,174,1],[208,179,-1]],
    sea:[[155,64,32,6],[162,76,48,5],[199,64,24,5]],
  },
  'alfama:0': {
    birds:[120,20], petals:[92,45,30,101],
    people:true,leaves:[[135,89,1],[128,77,-1],[166,198,-1],[182,194,1],[172,194,-1],[147,149,-1],[100,118,1]],
    sea:[[131,40,34,8],[153,54,51,6]],
  },
  'visit:0': {steam:[50,185],leaves:[[46,36,1],[34,78,-1],[212,171,-1]]},
  'photo:1': {steam:[151,141],leaves:[[51,50,1],[90,49,1],[119,119,1],[215,137,-1]]},
  'visit:1': {leaves:[[14,91,1],[21,75,1],[195,84,1],[201,156,-1],[217,157,1]]},
  'coast:0': {
    people:true,leaves:[[10,120,1],[139,101,-1],[147,125,1],[40,185,1],[26,154,1],[56,171,1],[72,205,1]],
    sea:[[154,67,47,27],[182,103,46,27],[116,213,42,6],[179,193,21,12]],
  },
  'port:0': {
    leaves:[[64,26,-1],[8,102,1],[53,209,1],[95,229,1]],
    birds:[76,41], petals:[70,37,18,76],
    sea:[[48,87,78,13],[98,101,26,8],[160,173,50,12]],
  },
  'water:0': {birds:[0,23], sea:[[11,106,171,82]], gold:[[192,106,29,61]]},
  'water:1': {sea:[[30,109,146,78]], gold:[[187,105,37,77]]},
  'marina:0': {birds:[44,27], sea:[[86,114,131,15]],leaves:[[8,110,1],[7,133,1],[69,203,-1],[85,222,1],[178,204,-1]]},
  'marina:1': {
    gold:[[82,116,13,14],[122,115,14,15],[151,116,12,13],[203,115,16,15]],
    lights:[[92,23],[131,12],[147,19],[100,11],[213,76]],
  },
};

function gulls(ctx, frame, [edge, height]) {
  const wings = [[0,-1,-2,-3,-4,-5,-5,-5], [0,-1,-2,-3,-3,-3,-2,-2],
    [0,-1,-1,-1,-1,-1,0,0], [0,0,1,2,3,3,4,4]];
  const lead = 240 - (Math.round((240 - edge) / 2) + frame) % (290 - edge);
  for (let i = 0; i < 3; i++) {
    const x = lead + [0,18,32][i];
    const y = height + [0,-6,3][i] + Math.round(3 * Math.sin((frame + i * 7) / 12));
    const pose = [0,0,1,2,3,2,1,0,1,2,2,2,2,2,2,2][(frame + i * 5) % 16];
    const span = 7 - i;
    for (let dx = -span; dx <= span; dx++) {
      if (x + dx < edge) continue;
      const tip = Math.abs(dx) === span;
      const top = y + wings[pose][Math.abs(dx)];
      ctx.fillStyle = '#273952';
      ctx.fillRect(x + dx, top + 1, 1, 1);
      ctx.fillStyle = tip ? '#41597a' : '#fff9df';
      ctx.fillRect(x + dx, top, 1, 1);
    }
    if (x - 3 < edge) continue;
    ctx.fillStyle = '#273952';
    ctx.fillRect(x - 1, y + 2, 3, 1);
    ctx.fillStyle = '#fff9df';
    ctx.fillRect(x - 2, y, 4, 2);
    ctx.fillStyle = '#ffab31';
    ctx.fillRect(x - 3, y + 1, 1, 1);
  }
}

function petals(ctx, frame, [x, y, width, fall]) {
  for (let i = 0; i < 3; i++) {
    const t = (frame + i * 47) % 149;
    if (t > 115) continue;
    const left = x + Math.round(width * t / 115 + Math.sin(t / 8 + i) * 6);
    const top = y + Math.round(fall * t / 115 + Math.cos(t / 4) * 2);
    const turn = Math.floor(t / 3) % 4;
    ctx.fillStyle = '#ab1656';
    ctx.fillRect(left, top, turn % 2 ? 3 : 2, 2);
    ctx.fillStyle = '#ff5389';
    ctx.fillRect(left + (turn < 2 ? 0 : -1), top - 1, turn % 2 ? 3 : 2, 2);
    ctx.fillStyle = '#ffb1a8';
    ctx.fillRect(left - 1 + turn, top, 1, 1);
  }
}

function ripples(ctx, frame, [x,y,w,h], gold) {
  for (let i = 0; i < 2 + w * h / 420; i++) {
    const t = frame + x + y + i * 11;
    const age = t % 24;
    const cycle = Math.floor(t / 24);
    const length = Math.floor(Math.min(age, 24 - age) / 2);
    const left = x + (13 * i + 17 * cycle) % (w - 7);
    const top = y + (7 * i + 5 * cycle) % (h - 1);
    ctx.fillStyle = gold ? '#ffae49' : '#59c8ea';
    ctx.fillRect(left, top + 1, length, 1);
    if (length < 3) continue;
    ctx.fillStyle = gold ? '#fff4b5' : '#d7fbff';
    ctx.fillRect(left + 2, top, length - 1, 1);
  }
}

function branches(ctx,frame,leaves) {
  const t=frame%109;
  for (const [x,y,side] of leaves) {
    const age=t-Math.floor(x/19);
    const push=[0,1,2,2,1,2,1,0,-1,0,1][Math.floor(age/4)] || 0;
    ctx.fillStyle='#174323';
    ctx.fillRect(x-1,y-1,3,2);
    for (let k=0;k<3;k++) {
      const dx=x+side*(k+1)+Math.round(k*push*.55);
      const dy=y-k-1;
      ctx.fillStyle=k===0?'#30611d':'#4c8413';
      ctx.fillRect(dx-2,dy,4,2);
      ctx.fillStyle=k===2?'#cee645':'#91bc21';
      ctx.fillRect(dx-1,dy-1,3,2);
    }
  }
}

function coffeeSteam(ctx,frame,[x,y]) {
  for (let i=0;i<2;i++) {
    const t=(frame+25*i)%49;
    ctx.fillStyle='rgba(255,246,222,'+(.68*Math.sin(Math.PI*t/49))+')';
    for (let k=0;k<9;k++) {
      const rise=Math.round(t*.38)+k;
      const drift=Math.round(2*Math.sin(rise/2+i+frame/12));
      ctx.fillRect(x+7*i+drift,y-rise,2,1);
    }
  }
}

function addAmbience(lens, art, crop, crew) {
  const view = ambience[art];
  if (!view) return;
  const people=view.people || crew;
  const reduced = matchMedia('(prefers-reduced-motion: reduce)');
  if (reduced.matches && !people) return;
  const layer = document.createElement('canvas');
  layer.width = layer.height = 240;
  layer.setAttribute('aria-hidden', 'true');
  layer.style.cssText = 'position:absolute;inset:0;width:100%;height:100%;image-rendering:pixelated;pointer-events:none';
  if (crop) layer.style.setProperty('--art-top',-crop+'px');
  layer.className='ambience';
  lens.append(layer);
  const ctx = layer.getContext('2d');
  if (!ctx) return;
  if (reduced.matches) {
    streetLife(ctx,art,0);
    return;
  }
  const start = performance.now();
  let last = -1;
  function draw(now) {
    if (!layer.isConnected || reduced.matches) return;
    requestAnimationFrame(draw);
    const frame = Math.floor((now - start) / 80);
    if (frame <= last) return;
    last = frame;
    ctx.clearRect(0, 0, 240, 240);
    if (people) streetLife(ctx,art,frame);
    if (view.steam) coffeeSteam(ctx,frame,view.steam);
    if (view.leaves) branches(ctx,frame,view.leaves);
    view.sea?.forEach(area => ripples(ctx, frame, area, false));
    view.gold?.forEach(area => ripples(ctx, frame, area, true));
    if (view.birds) gulls(ctx, frame, view.birds);
    if (view.petals) petals(ctx, frame, view.petals);
    view.lights?.forEach(([x,y], i) => {
      const t = (frame + 11 * i) % 53;
      const size = Math.max(0, 3 - Math.floor(Math.abs(6 - t) / 2));
      ctx.fillStyle = '#fff9d7';
      ctx.fillRect(x - size, y, size * 2, 1);
      ctx.fillRect(x, y - size, 1, size * 2);
    });
  }
  draw(start);
}
