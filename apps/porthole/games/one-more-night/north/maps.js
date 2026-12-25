// Use the same projection, country picker and corrected land as the first trip.
function northEarth(root) {
  const view = atlasScreen(root);
  view.spec = omnLand.globe;
  view.samples = new Uint32Array(view.ids.length);
  view.land = new Uint8Array(view.spec.width * view.spec.height);
  const runs = atob(view.spec.runs);
  for (let i = 0, pos = 0; i < runs.length; i += 2) {
    const length = runs.charCodeAt(i);
    view.land.fill(runs.charCodeAt(i+1), pos, pos+length);
    pos += length;
  }

  return view;
}

function northGlobeMarkers({tag, ctx, pin}) {
  const {cream, gold, mint} = atlasColors;
  const name = tag(120, 161, "", mint);
  name.setAttribute("aria-live", "polite");
  const destination = tag(120, 120, "Iceland", gold);
  const start = tag(120, 120, "Portugal", cream);
  function marker(point, label, color) {
    const [x, y, z] = point;
    const visible = z > 0 && x > 59 && x < 181 && y > 65 && y < 142;
    label.hidden = !visible;
    if (!visible) return false;
    const side = x < 120 ? 1 : -1;
    label.style.left = (x + 40*side)/2.4 + "%";
    label.style.top = y/2.4 + "%";
    ctx.strokeStyle = color;
    ctx.lineWidth = 2;
    ctx.beginPath(); ctx.moveTo(x + (label === start ? 0 : 11*side),y); ctx.lineTo(x+side*22,y); ctx.stroke();
    if (label === start) pin(point,true);
    else {
      ctx.beginPath(); ctx.arc(x,y,11,0,2*Math.PI);
      ctx.strokeStyle = atlasColors.ink; ctx.lineWidth = 4; ctx.stroke();
      ctx.strokeStyle = gold; ctx.lineWidth = 2; ctx.stroke();
    }
    return true;
  }
  return {name, destination, start, marker};
}

function northGlobe(ui) {
  const {root, state, caption, button, save, win} = ui;
  const view = northEarth(root);
  const {ids, map} = view;
  let {lon = -11, lat = 16} = state;
  let selected = 0, target, home;
  const iceland = omnLand.names.indexOf("Iceland");
  const {name, destination, start, marker} = northGlobeMarkers(view);
  const {cream, gold} = atlasColors;
  function spin() {
    home = atlasProject(view, lon, lat);
    atlasPaint(view, selected);
    // Locate the island in the same raster used for taps, even near the horizon.
    let x = 0, y = 0, count = 0;
    for (let n = ids.indexOf(iceland); n >= 0; n = ids.indexOf(iceland,n+1)) {
      x += n%240;
      y += Math.floor(n/240);
      count++;
    }
    if (count) target = [x / count, y / count, 1];
    else target = [0,0,0];
    const here = marker(target, destination, gold);
    if (here && 32 > Math.abs(home[1]-target[1])) start.hidden = true;
    else marker(home, start, cream);
    name.firstChild.textContent = selected ? omnLand.names[selected] :
      here ? "Tap the island" : 36 > lat && 30 > Math.abs(lon+12) ? "Drag down to go north" : "Drag to spin Earth";
  }
  function turn(x, y) {
    lon = ((x+180)%360+360)%360-180;
    lat = Math.min(90, Math.max(-90,y));
    selected = 0;
    spin();
  }
  function remember() {
    Object.assign(state, {lon,lat});
    save();
  }
  map.tabIndex = 0;
  map.setAttribute("aria-label", "Drag or use arrows to spin Earth. Tap countries to see their names. Press Enter when Iceland appears.");
  globeKeys(map, (dx,dy) => { turn(lon+dx,lat+dy); remember(); });
  map.addEventListener("keydown", e => {
    if (e.key === "Enter" && !destination.hidden) win();
  });
  bindNorthDrag(view, () => ({lon,lat}), turn, (x,y) => {
    const hit = ([u,v], label) => !label.hidden && (Math.hypot(x-u,y-v) < 17 ||
      (Math.abs(y-v) < 10 && Math.abs(x-u-(u<120 ? 40 : -40)) < 26));
    selected = atlasHit(ids,x,y);
    if (selected === iceland || hit(target,destination)) return win();
    if (hit(home,start)) selected = atlasPortugal;
    spin();
  }, remember);
  spin();
  caption("Find Iceland", "Tap a country to see its name.");
  button("North of Lisbon",240,395,206,66,() => { turn(-16,59); remember(); }, "navy");
}

function bindNorthDrag({map, local}, position, turn, tap, remember) {
  let drag;
  map.onpointerdown = e => {
    if (!e.isPrimary || e.button !== 0) return;
    const [x,y] = local(e);
    drag = {x,y,...position()};
    map.setPointerCapture(e.pointerId);
  };
  map.onpointermove = e => {
    if (!e.isPrimary || !drag) return;
    const [x,y] = local(e);
    const dx = x-drag.x, dy = y-drag.y;
    if (!drag.moved && Math.hypot(dx,dy)<4) return;
    drag.moved = true;
    turn(drag.lon-dx*.58, drag.lat+dy*.58);
  };
  map.onlostpointercapture = () => { drag = null; };
  map.onpointerup = e => {
    if (!e.isPrimary || !drag) return;
    if (drag.moved) return remember();
    tap(...local(e));
  };
}

function northMapArt() {
  const ink = "#122440", cream = "#fff2cf", gold = "#ffcd60", mint = "#89e5ce", red = "#eb443c";
  const path = (d,c) => `<path d="${d}" fill="${c}"/>`;
  const at = (x,y,art) => `<g transform="translate(${x} ${y})">${art}</g>`;
  const rect = (x,y,w,h,c) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}"/>`;
  const line = (d,c,w) => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linejoin="round"/>`;
  const text = (x,y,label,c=cream,size=21) =>
    `<text x="${x}" y="${y}" fill="${c}" text-anchor="middle" style="font:bold ${size}px 'Trebuchet MS',sans-serif">${label}</text>`;
  const heart = path("M-20 -12h4v-4h12v4h8v-4h12v4h4V0h-4v4h-4v4h-4v4h-4v4h-8v-4h-4V8h-4V4h-4V0h-4Z",red) +
    rect(-14,-10,7,5,cream);
  const boat = rect(-10,-10,21,13,cream) + rect(-5,-20,4,12,ink) + rect(-2,-20,11,6,red) +
    rect(-7,-7,5,6,ink) + rect(2,-7,5,6,ink) + path("M-23 2H6v-4h17l-9 15h-30Z",red) +
    rect(-22,13,43,4,"#187492");
  return {ink, cream, red, gold, mint, line, rect, at, text, heart, boat};
}

function northTowns(ui) {
  const {state:s, svg, button, caption, redraw, say, win} = ui;
  const {ink, cream, red, gold, line, heart, boat} = northMapArt();
  // Natural Earth 1:50m (public domain). 32 px per degree east, 76 north of 65°N.
  const island = `M339,148 351,144 361,136 369,136 359,143 352,157 359,162 366,163 366,173 361,182 364,184 376,182
      378,189 373,197 383,192 393,196 395,200 399,199 399,211 394,214 400,221 396,226 401,230 402,236 393,242
      393,251 387,261 384,263 376,260 376,266 373,269 375,273 368,285 355,295 348,294 329,304 304,327 266,339
      262,352 257,355 252,353 253,357 239,362 212,357 203,352 190,351 180,341 180,337 184,335 183,332 175,337
      173,333 160,326 161,322 159,321 150,328 111,330 108,316 110,311 116,318 130,312 139,295 143,290 149,288
      143,287 130,293 135,287 132,286 134,278 145,269 142,268 127,276 122,270 125,263 117,257 89,254 74,261
      67,251 70,247 78,248 94,241 97,244 107,237 113,239 135,237 139,227 131,231 119,229 117,224 137,209
      132,203 122,204 120,200 103,197 71,210 61,204 53,203 57,195 60,194 73,200 68,194 65,182 80,189 91,184
      77,182 73,176 83,174 75,162 76,160 86,163 81,157 86,151 98,158 99,166 105,167 109,162 111,163 112,175
      114,172 118,172 118,160 102,149 104,146 116,145 115,143 111,142 110,139 96,139 102,132 118,132 151,163
      147,167 154,173 152,185 149,188 143,186 149,193 149,197 152,196 150,206 157,209 160,221 162,208 170,193
      175,191 180,198 183,194 185,162 189,157 195,161 207,180 212,183 214,181 214,162 233,151 251,174 255,185
      257,178 250,153 263,154 274,168 288,149 297,155 308,150 310,144 307,131 308,128 316,125 324,126Z`;
  northRelief(ui.root,island,true);
  northWeather(ui.root,"strait",ui.cleanup);
  const ready=s.heart && s.boat;
  let art='';
  function pin(key, icon, name, x, [px,py]) {
    const show=s[key];
    const d=`M${x} 174L${px} ${py}`;
    art+=line(d,ink,8)+line(d,cream,4)+
      `<circle cx="${px}" cy="${py}" r="10" fill="${ink}"/><circle cx="${px}" cy="${py}" r="7" fill="${show?red:gold}" stroke="${cream}" stroke-width="2"/>`;
    const hit=key==="heart"?[251,263,68,78]:[304,238,58,64];
    const choose=() => {
      if (ready) return key === "heart" ? win() : say("The boat waits. Find Jón first.");
      if (show) return say(key === "heart" ? "Now find the boat." : "Now find Jón.");
      s[key] = true;
      redraw();
    };
    button("Pin "+name,...hit,choose,"clear");
    const town=button(name,x,183,146,56,choose,show?"navy":"gold");
    town.classList.add("town");
    if(show)town.innerHTML='<svg viewBox="-24 -24 48 48" aria-hidden="true">'+icon+'</svg>'+name;
  }
  pin("heart",heart,"Akureyri",152,[269,279]);
  pin("boat",boat,"Húsavík",328,[287,251]);
  svg(art);
  caption("Iceland",ready ? "Where do we meet Jón?" :
    !s.heart ? "Tap Akureyri for the heart." : "Tap Húsavík for the boat.");
}

function northRoad(ui) {
  const {state:s, svg, button, caption, redraw, win} = ui;
  const {ink, cream, red, gold, mint, line, rect, at, text, boat} = northMapArt();
  // A schematic of Route 1 over the falls, then 845 and 85 up the east side.
  const river = "M218 480L207 411 216 320 218 262 201 224 216 180 204 132 209 45";
  northRelief(ui.root,"M-20 8L70 12 94 98 68 155 60 206 80 192 110 136 145 75 170 132 200 161 225 152 266 80 334 75 332 128 355 167 390 130 413 42 500 10V500H-20Z",false);
  let art = line(river,"#153c76",28) + line(river,"#169ad4",18) + line(river,"#c9fffe",4);
  const bus = rect(-31,-23,62,37,ink) + rect(-27,-19,54,29,gold) +
    rect(-23,-15,24,12,ink) + rect(6,-15,19,12,ink) + rect(-27,1,54,5,red) +
    rect(-22,10,12,11,ink) + rect(10,10,12,11,ink);
  const falls = rect(-30,-4,60,23,"#32708a") + rect(-21,-8,42,27,mint) +
    rect(-17,-7,6,23,cream) + rect(-4,-7,7,25,cream) + rect(10,-7,9,21,cream) +
    rect(-28,13,55,10,cream) + rect(-20,8,12,7,cream) + rect(4,9,12,6,cream);
  const tiles = [[138,243,"west"],[138,321,"valley"],[216,321,"bridge"],
    [294,321,"east"],[294,243,"river"],[294,165,"bay"]];
  s.turns ??= [1,2,1,1,1,2];
  const {turns} = s;
  const end = turns.findIndex(t => t !== 0);
  const done = end === -1;
  function asphalt(d, on) {
    return line(d,ink,27) + line(d,on ? gold : "#556478",20) +
      `<path d="${d}" stroke="${on ? ink : cream}" stroke-width="4" stroke-dasharray="8 7" fill="none"/>`;
  }
  art += asphalt("M69 243H99",true) + asphalt("M333 165H361",done) + at(63,243,bus) +
    at(360,172,rect(-25,-23,50,46,ink)+rect(-22,-20,44,40,cream)+boat) +
    rect(44,160,130,32,ink) + text(109,183,"Akureyri") +
    rect(335,199,121,32,ink) + text(395,222,"Húsavík");
  function sign(x,y,number) {
    return at(x,y,rect(-22,-16,44,32,ink) + rect(-18,-12,36,24,cream) + text(0,8,number,ink));
  }
  art += sign(198,245,"1") + sign(363,260,"85");
  const paths = ["M-39 0Q0 0 0 39","M0 -39Q0 0 39 0","M-39 0H39",
    "M-39 0Q0 0 0 -39","M0 39V-39","M0 39Q0 0 39 0"];
  for (const [i,[x,y,name]] of tiles.entries()) {
    const linked = done || i < end;
    const bridge = i === 2;
    const road = asphalt(paths[i],linked);
    const planks = rect(-35,-20,70,40,"#ad6042") + rect(-35,-17,70,34,cream);
    art += at(x,y,rect(-37,-37,74,74,ink) + rect(-34,-34,68,68,linked ? mint : cream) +
      rect(-31,-31,62,62,bridge ? "#4ebbc9" : "#93bc63") +
      `<g transform="rotate(${turns[i]*90})">${bridge ? planks : ""}${road}</g>`);
    button("Turn the "+name+" road",x,y,76,76,() => {
      turns[i] = (turns[i]+1) % (bridge || i===4 ? 2 : 4);
      redraw();
    },"clear");
  }
  if (!done) art += at(216,368,falls) + rect(146,396,148,33,ink) + text(220,420,"Goðafoss");
  svg(art);
  caption("Bus to boat",done ? "First stop, Goðafoss!" : "Tap roads to turn them.");
  if (done) button("Drive to the falls",240,398,220,66,win);
}


function mapPuzzle(id, ui) {
  if (id === "globe") return northGlobe(ui);
  if (id === "towns") northTowns(ui);
  else if (id === "road") northRoad(ui);
}
