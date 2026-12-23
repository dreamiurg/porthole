// Coordinates on the 240px art grid. Water rectangles follow the shoreline, even in the night views.
const ambience = {
  'lisbon:1': {
    birds:[143,80], petals:[94,24,31,171],
    sea:[[155,64,32,6],[162,76,48,5],[199,64,24,5]],
  },
  'alfama:0': {
    birds:[120,20], petals:[92,45,30,101],
    sea:[[131,40,34,8],[153,54,51,6]],
  },
  'photo:1': {steam:true, sea:[[104,80,37,8],[139,92,28,5]]},
  'port:1': {sea:[[184,63,16,9],[209,72,16,6]]},
  'faial:0': {
    birds:[0,14], petals:[66,61,17,51],
    sea:[[194,96,37,12],[189,148,36,7],[127,216,34,10],[174,197,46,9]],
  },
  'port:0': {
    birds:[76,41], petals:[70,37,18,76],
    sea:[[48,87,78,13],[98,101,26,8],[160,173,50,12]],
  },
  'water:0': {birds:[0,23], sea:[[11,106,171,82]], gold:[[192,106,29,61]]},
  'water:1': {sea:[[30,109,146,78]], gold:[[187,105,37,77]]},
  'marina:0': {birds:[44,27], sea:[[86,114,131,15]]},
  'marina:1': {
    gold:[[82,116,13,14],[122,115,14,15],[151,116,12,13],[203,115,16,15]],
    lights:[[92,23],[131,12],[147,19],[100,11],[213,76]],
  },
  'journal:1': {
    gold:[[114,144,8,13],[129,145,10,13],[148,143,11,16]],
    lights:[[66,46],[120,5],[194,41],[165,20],[140,18]],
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
    const top = y + (7 * i + 5 * cycle) % (h - 2);
    ctx.fillStyle = gold ? '#ffae49' : '#59c8ea';
    ctx.fillRect(left, top + 1, length, 1);
    if (length < 3) continue;
    ctx.fillStyle = gold ? '#fff4b5' : '#d7fbff';
    ctx.fillRect(left + 2, top, length - 1, 1);
  }
}

function coffeeSteam(ctx, frame) {
  for (let i = 0; i < 3; i++) {
    const age = (frame + 17 * i) % 53;
    for (let n = 0; n < 14; n++) {
      const rise = age - n;
      if (rise < 0 || rise > 30) continue;
      const x = Math.round(154 + i * 5 + 3 * Math.sin((frame + 2 * rise) / 7));
      ctx.fillStyle = n < 5 ? '#ffe1ba' : '#fff7d8';
      ctx.fillRect(x, 141 - rise, 1, 1);
    }
  }
}

function addAmbience(lens, art) {
  const view = ambience[art];
  const reduced = matchMedia('(prefers-reduced-motion: reduce)');
  if (!view || reduced.matches) return;
  const layer = document.createElement('canvas');
  layer.width = layer.height = 240;
  layer.setAttribute('aria-hidden', 'true');
  layer.style.cssText = 'position:absolute;inset:0;width:100%;height:100%;image-rendering:pixelated;pointer-events:none';
  lens.append(layer);
  const ctx = layer.getContext('2d');
  const start = performance.now();
  let last = -1;
  function draw(now) {
    if (!layer.isConnected || reduced.matches) return;
    requestAnimationFrame(draw);
    const frame = Math.floor((now - start) / 80);
    if (frame <= last) return;
    last = frame;
    ctx.clearRect(0, 0, 240, 240);
    view.sea?.forEach(area => ripples(ctx, frame, area, false));
    view.gold?.forEach(area => ripples(ctx, frame, area, true));
    if (view.birds) gulls(ctx, frame, view.birds);
    if (view.petals) petals(ctx, frame, view.petals);
    if (view.steam) coffeeSteam(ctx, frame);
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
