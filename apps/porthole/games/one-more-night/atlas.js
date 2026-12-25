const atlasColors = { ink: "#0b1926", cream: "#fff3cf", gold: "#ffd06b", mint: "#81ebd2" };
const atlasPortugal = omnLand.names.indexOf("Portugal");

function drawAtlas(root, level, visited, onPick) {
  const view = atlasScreen(root);
  view.spec = omnLand[level];
  const { width, height } = view.spec;
  const land = new Uint8Array(width * height);
  const runs = atob(view.spec.runs);
  for (let i = 0, pos = 0; i < runs.length; i += 2) {
    const n = runs.charCodeAt(i);
    land.fill(runs.charCodeAt(i + 1), pos, pos + n);
    pos += n;
  }

  view.land = land;
  if (level === "globe") {
    view.samples = new Uint32Array(view.ids.length);
    atlasGlobe(view, visited, onPick);
  } else {
    view.tag(120, 21, "▲ N", atlasColors.gold);
    view.ids.set(land);
    atlasPaint(view);
    atlasChart(view, visited, onPick);
  }
}

function atlasScreen(root) {
  const { ink, cream, gold } = atlasColors;
  function element(tag, css) {
    const el = document.createElement(tag);
    el.style.cssText = "position:absolute;box-sizing:border-box;" + css;
    root.append(el);
    return el;
  }
  const map = element("canvas", "inset:0;width:100%;height:100%;image-rendering:pixelated;touch-action:none");
  map.width = map.height = 240;
  const ctx = map.getContext("2d");
  const pixels = ctx.createImageData(240, 240);
  const ids = new Uint8Array(240 * 240);
  function tag(x, y, name, color, go) {
    const el = element(go ? "button" : "span",
      "transform:translate(-50%,-50%);font:750 4.7cqw/1.15 system-ui,sans-serif;" +
      "background:none;border:0;box-shadow:none;padding:0;width:max-content;max-width:62%;text-align:center;" +
      "white-space:pre-line;text-wrap:balance;" +
      (go ? "min-width:16%;min-height:16%;touch-action:manipulation" : "pointer-events:none"));
    el.style.left = x / 2.4 + "%";
    el.style.top = y / 2.4 + "%";
    const label = document.createElement("span");
    label.style.cssText = "display:block;border-radius:2.3cqw;" + (go && color !== gold ?
      "padding:1.9cqw 2.5cqw;background:" + gold + ";color:" + ink :
      "padding:1cqw 2cqw;background:" + ink + ";color:" + color);
    label.textContent = name;
    el.append(label);
    if (go) {
      if (color === gold) label.style.boxShadow = "inset 0 0 0 .45cqw " + gold;
      else label.className = "raised";
      el.type = "button";
      el.onclick = go;
    }
    return el;
  }
  // The goal at the top edge, one hint or name at the bottom edge, with 12 px of map between it and the edge of the glass.
  function edge(el, text, top = false) {
    el.hidden = !text;
    if (!text) return;
    const label = el.firstChild, corner = 11;
    if (label.textContent !== text) label.textContent = text;
    const reach = Math.min(226, corner + Math.sqrt((228 - corner) ** 2 - (label.offsetWidth / 2 - corner) ** 2));
    const middle = reach - label.offsetHeight / 2;
    el.style.top = (top ? 240 - middle : 240 + middle) / 4.8 + "%";
  }
  function pin([x, y], seen) {
    for (const [radius, color] of [[7, ink], [5.7, cream], [3.8, seen ? "#f54432" : ink]]) {
      ctx.fillStyle = color; ctx.beginPath(); ctx.arc(x, y, radius, 0, 2 * Math.PI); ctx.fill();
    }
  }
  function local(e) {
    const rect = map.getBoundingClientRect();
    return [(e.clientX - rect.left) * 240 / rect.width, (e.clientY - rect.top) * 240 / rect.height];
  }

  return { ctx, pixels, ids, map, tag, edge, pin, local, element };
}

// Reverse the orthographic projection to avoid seams when dragging across the date line.
function atlasProject(view, lon, lat) {
  const { ids, samples, land, spec: { width, height } } = view;
  const lisbon = chapter.places.lisbon.point;
  const rad = Math.PI / 180;
  const s = Math.sin(lat * rad), c = Math.cos(lat * rad);
  for (let j = 0, n = 0; j < 240; j++) {
    const y = (119.5 - j) / 120;
    for (let i = 0; i < 240; i++, n++) {
      const x = (i - 119.5) / 120, z2 = 1 - x * x - y * y;
      if (z2 <= 0) continue;
      const z = Math.sqrt(z2);
      const u = Math.atan2(x, c * z - s * y) / rad + lon;
      const v = Math.asin(s * z + c * y) / rad;
      const row = Math.min(height - 1, Math.floor((90 - v) * height / 180));
      const col = Math.floor((u + 540) * width / 360) % width;
      samples[n] = row * width + col;
      ids[n] = land[samples[n]];
    }
  }
  const dx = (lisbon[0] - lon) * rad, cl = Math.cos(lisbon[1] * rad), sl = Math.sin(lisbon[1] * rad);
  return [120 + 120 * cl * Math.sin(dx), 120 - 120 * (c * sl - s * cl * Math.cos(dx)), s * sl + c * cl * Math.cos(dx)];
}

function atlasPaint(view, selected = 0) {
  const { spec, samples, ids, ctx, pixels } = view;
  const { width, height } = spec;
  const warm = [255, 178, 48], pine = [31, 144, 93], meadow = [115, 204, 90], lime = [183, 225, 99];
  const sand = [238, 191, 111], dune = [246, 218, 148], snow = [229, 246, 228];
  const depths = [[8,41,81], [9,58,104], [10,73,126], [11,88,144], [12,103,155], [19,119,163], [23,133,169]];
  const shelf = [46, 188, 191], surf = [133, 229, 205], rim = [18, 72, 84], border = [53, 125, 103];
  const shine = [255, 232, 148], picked = [246, 132, 85], fleck = [64, 173, 198];

  // Anchor the artwork in map coordinates, so the texture turns with the Earth.
  function terrain(n) {
    const sample = samples ? samples[n] : n;
    const x = sample % width, y = Math.floor(sample / width);
    const patch = Math.sin(x / 7 + Math.sin(y / 5)) + Math.cos(y / 6 + Math.sin(x / 4)) +
                  .42 * Math.cos((x - y) / 3) + .16 * Math.sin(x + y);
    const latitude = spec.lat - (y - height / 2) * 2 * spec.span / height;
    if (ids[n] === atlasPortugal && spec === omnLand.atlantic) return patch > .5 ? shine : warm;
    if (Math.abs(latitude) > 68 + 3 * patch) return snow;
    if (Math.abs(Math.abs(latitude) - 24) < 8 + patch) return patch > .2 ? sand : dune;
    if (patch > .9) return lime;
    if (patch < -.4) return pine;
    return meadow;
  }

  function water(n, x, y) {
    if (ids[n - 1] || ids[n + 1] || ids[n - 240] || ids[n + 240]) return surf;
    if (ids[n - 2] || ids[n + 2] || ids[n - 480] || ids[n + 480]) return shelf;
    if ((Math.floor(x / 3) * 127 + y * 43) % 139 === 1) return fleck;
    const swell = Math.sin(y * .25 + Math.sin(x * .12)) + Math.cos((x + y) * .13);
    const band = Math.max(0, Math.floor(((x - 99) ** 2 + (y - 99) ** 2) / 2850 + swell * .2));
    const glint = (Math.floor(x / 4) * 7 + y * 19) % 47 < 2;
    return depths[Math.max(0, (glint ? 6 : 5) - band)];
  }

  for (let y = 0, n = 0; y < 240; y++) {
    for (let x = 0; x < 240; x++, n++) {
      const id = ids[n];
      let rgb;
      if (!id) rgb = water(n, x, y);
      else if (id === selected) rgb = picked;
      else if (!ids[n - 1] || !ids[n - 240]) rgb = id === atlasPortugal ? shine : surf;
      else if (!ids[n + 1] || !ids[n + 240]) rgb = rim;
      else if (omnLand.names[id] && (ids[n + 1] !== id || ids[n + 240] !== id)) rgb = border;
      else rgb = terrain(n);
      const k = n * 4;
      pixels.data[k] = rgb[0]; pixels.data[k + 1] = rgb[1]; pixels.data[k + 2] = rgb[2]; pixels.data[k + 3] = 255;
    }
  }
  ctx.putImageData(pixels, 0, 0);
}

function atlasFlight(view, start, end) {
  const path = `M${start} Q120 68 ${end}`;
  view.ctx.setLineDash([4, 4]);
  view.ctx.stroke(new Path2D(path));
  view.ctx.setLineDash([]);

  // A single curve locates both the dashes and the plane. Its SVG clock
  // belongs to this map and disappears when the player leaves the chart.
  const layer = view.element("div", "inset:0;pointer-events:none");
  layer.setAttribute("aria-hidden", "true");
  const still = matchMedia("(prefers-reduced-motion: reduce)").matches;
  const motion = still ? "" : `
    <animateMotion path="${path}" calcMode="linear" keyPoints=".28;.72" keyTimes="0;1" dur="3.2s" repeatCount="indefinite"/>
    <animate attributeName="opacity" values="0;1;1;0" keyTimes="0;.12;.88;1" dur="3.2s" repeatCount="indefinite"/>`;
  layer.innerHTML = `<svg viewBox="0 0 240 240" style="width:100%;height:100%;stroke:none;shape-rendering:crispEdges">
    <g transform="${still ? "translate(116 94)" : ""}">
      ${motion}
      <g style="filter:drop-shadow(0 2px 1px #082643)">
        <path fill="#fff3cf" d="M-15 0h2v-2h3v-2h8v-2h-2v-2h-2v-2h6v2h2v2h2v2h6v-2h2v-2h3v10h-3v2H-12V2h-3Z
          M-2 4h6v2H2v2H0v2h-6V8h2V6h2Z"/>
        <path fill="#f44432" d="M-12 2h24v2h-24ZM-6-10h6v2h-6ZM-6 8h6v2h-6ZM12-8h3v6h-3Z"/>
        <path fill="#0b2941" d="M-13-2h5v2h-5Zm7 0h2v2h-2Zm4 0h2v2h-2Zm4 0h2v2H2Zm4 0h2v2H6Z"/>
      </g>
    </g></svg>`;
}

function atlasChart(view, visited, onPick) {
  const { ctx, map, pin, tag, edge, local, spec } = view;
  const { cream, gold, mint } = atlasColors;
  const { lisbon, horta, madalena } = chapter.places;
  const ocean = spec === omnLand.atlantic;
  const point = (lon, lat) => [120 + (lon - spec.lon) * 120 * Math.cos(spec.lat * Math.PI / 180) / spec.span,
                              120 - (lat - spec.lat) * 120 / spec.span];
  const left = point(...horta.point), right = point(...(ocean ? lisbon : madalena).point);
  const west = ocean ? "islands" : "horta", east = ocean ? "lisbon" : "madalena";
  ctx.strokeStyle = cream; ctx.lineWidth = 1.6;
  if (ocean) {
    atlasFlight(view, right, left);
    ctx.strokeStyle = gold;
    ctx.beginPath(); ctx.moveTo(151, 69); ctx.lineTo(182, 104); ctx.stroke();
    tag(135, 61, "Portugal", gold);
    tag(207, 96, "Spain", cream);
    tag(120, 188, "Atlantic", mint);
    edge(tag(120, 209, "", cream), "Tap a destination");
    map.setAttribute("aria-label", "Portugal and the route west from Lisbon to the Azores.");
  } else {
    ctx.beginPath();
    ctx.moveTo(...left); ctx.lineTo(61, 156); ctx.moveTo(...right); ctx.lineTo(155, 171); ctx.stroke();
    tag(67, 95, "Faial", gold, () => onPick(west, "island"));
    tag(171, 105, "Pico", gold, () => onPick(east, "island"));
    tag(120, 55, "Azores", mint);
    edge(tag(120, 205, "", cream), "Tap a port");
    map.setAttribute("aria-label", "Horta on Faial lies west of Madalena on Pico.");
  }
  pin(left, visited.includes("horta") || (ocean && visited.includes("madalena")));
  pin(right, visited.includes(east));
  tag(ocean ? 50 : 61, 156, ocean ? "Azores" : "Horta", cream, () => onPick(west, "port"));
  tag(ocean ? 178 : 155, ocean ? 156 : 171, ocean ? "Lisbon" : "Madalena", cream, () => onPick(east, "port"));
  map.onclick = e => {
    const [x, y] = local(e);
    const distance = p => Math.hypot(x - p[0], y - p[1]);
    if (Math.min(distance(left), distance(right)) <= 21) onPick(distance(left) < distance(right) ? west : east, "pin");
    else globalThis.islandBench?.note("Miss");
  };
}

function atlasHit(ids, x, y) {
  if (x < 0 || x >= 240 || y < 0 || y >= 240) return 0;
  const col = Math.floor(x);
  const n = Math.floor(y) * 240 + col;
  // A coastal town can round onto the surf at this scale. Only snap to
  // land when the adjoining pixels agree on a single shore.
  let id = ids[n];
  if (id === 0) {
    const coast = new Set([col > 0 && ids[n-1], col < 239 && ids[n+1], ids[n-240], ids[n+240]].filter(Boolean));
    if (coast.size === 1) id = coast.values().next().value;
  }
  return omnLand.names[id] ? id : 0;
}

// Where a place shows free of the edges and the round keys, in canvas pixels.
function atlasClear([x, y, z]) {
  return z > 0 && y > 52 && y < 198 && Math.hypot(x - 120, y - 120) < 95 &&
    Math.hypot(Math.min(x, 240 - x) - 44, y - 61.5) > 32;
}

// Mirrors earth::Glide on the board: after a flick the globe turns on a very little.
function atlasGlide() {
  const pull = 0.5, fastest = 60, slowing = 40, tau = 0.25;   // degrees a canvas pixel, a second, a second squared; seconds
  let lon = 0, lat = 0;
  const speed = () => Math.hypot(lon, lat);
  return {
    pull,
    stop() { lon = lat = 0; },
    moving: () => speed() > 0,
    fast: () => speed() > 30,
    follow(dx, dy, ms) {
      const dt = Math.min(100, Math.max(1, ms)) / 1000, fresh = Math.min(1, dt / 0.05);
      lon += (-dx * pull / dt - lon) * fresh;
      lat += (dy * pull / dt - lat) * fresh;
      const slower = Math.min(1, fastest / Math.max(1, speed()));
      lon *= slower; lat *= slower;
    },
    step(ms) {
      const v = speed(), drag = slowing * tau, dt = Math.min(100, ms) / 1000;
      if (!v) return [0, 0];
      const stands = tau * Math.log(1 + v / drag), t = Math.min(dt, stands);
      const left = dt < stands ? (v + drag) * Math.exp(-t / tau) - drag : 0;
      const way = ((v - left) * tau - drag * t) / v, by = [lon * way, lat * way];
      lon *= left / v; lat *= left / v;
      return by;
    }
  };
}

// A finger or the arrow keys on a globe. The game keeps where it is turned to: position() and turn(lon, lat).
function globeHand({ map, local }, { position, turn, tap, moved, rest, idle }) {
  const glide = atlasGlide();
  let drag, frame, waiting, caught;
  function wait() {   // Left alone for a while, the hint is back.
    clearTimeout(waiting);
    waiting = setTimeout(() => { if (map.isConnected) idle(); }, 15000);
  }
  function halt() {
    cancelAnimationFrame(frame);
    glide.stop();
  }
  function coast(last) {
    frame = requestAnimationFrame(now => {
      if (!map.isConnected) return;
      const [dx, dy] = glide.step(Math.max(0, now - last));
      const { lon, lat } = position();
      turn(lon + dx, lat + dy);
      if (glide.moving()) coast(now); else rest();
    });
  }
  map.onpointerdown = e => {
    if (!e.isPrimary || e.button !== 0) return;
    caught = glide.fast();
    halt();
    const [x, y] = local(e);
    map.setPointerCapture(e.pointerId);
    drag = { x, y, ...position(), px: x, py: y, at: e.timeStamp, moved: false, far: false };
    wait();
  };
  map.onpointermove = e => {
    if (!drag || !e.isPrimary) return;
    const [x, y] = local(e), dx = x - drag.x, dy = y - drag.y;
    glide.follow(x - drag.px, y - drag.py, e.timeStamp - drag.at);
    Object.assign(drag, { px: x, py: y, at: e.timeStamp });
    if (!drag.moved && Math.hypot(dx, dy) < 4) return;
    if (!drag.moved) moved();
    drag.moved = true;
    drag.far ||= Math.hypot(dx, dy) > 7.5;   // The land follows a finger that slips: up to here it is still a tap on it.
    turn(drag.lon - dx * glide.pull, drag.lat + dy * glide.pull);
  };
  map.onlostpointercapture = () => {
    if (drag) halt();
    drag = null;
  };
  map.onpointerup = e => {
    if (!drag || !e.isPrimary) return;
    const { far: turned, at } = drag;
    drag = null;
    wait();
    // Held still before it is let go, there is no flick.
    if (!turned || e.timeStamp - at > 50 || matchMedia("(prefers-reduced-motion: reduce)").matches) halt();
    if (glide.moving()) coast(performance.now());
    else if (turned) rest();
    else if (!caught) tap(...local(e));
  };
  map.onkeydown = e => {
    const d = { ArrowLeft: [-12, 0], ArrowRight: [12, 0], ArrowUp: [0, 12], ArrowDown: [0, -12] }[e.key];
    if (!d) return;
    e.preventDefault();
    halt();
    moved();
    const { lon, lat } = position();
    turn(lon + d[0], lat + d[1]);
    rest();
    wait();
  };
  return halt;
}

// The goal turns the globe to the place, then opens it: the second tap of a double tap must not do both.
// go returns true when it turned the globe.
function globeWords({ tag }, go) {
  let turned = -Infinity;
  const goal = tag(120, 21, "", atlasColors.cream, e => {
    if (e.detail && e.timeStamp - turned < 450) return;
    if (go() === true) turned = e.timeStamp;
  });
  goal.style.maxWidth = "42%";
  const name = tag(120, 210, "", atlasColors.mint);
  name.setAttribute("aria-live", "polite");
  return { goal, name };
}

function atlasGlobe(view, visited, onPick) {
  const { map, ids, edge, pin } = view;
  let lon = -11, lat = 21, selected = 0, marker, visible;
  let dragged = false, tapped = false;   // A hint that teaches a move leaves once the player has made it.
  const { goal, name } = globeWords(view, () => {
    if (visible) return onPick("atlantic");
    halt();
    turn(-11, 21);
    return true;
  });
  function spin() {
    marker = atlasProject(view, lon, lat);
    atlasPaint(view, selected);
    visible = atlasClear(marker);
    if (visible) pin(marker, visited.includes("lisbon"));
    edge(goal, visible ? "Portugal" : "Find Portugal", true);
    edge(name, selected ? omnLand.names[selected] : !dragged ? "Drag to spin" : tapped ? "" : "Tap a country");
  }
  function turn(x, y) {
    lat = Math.max(-90, Math.min(90, y));
    lon = ((x + 180) % 360 + 360) % 360 - 180;
    selected = 0; spin();
  }
  map.tabIndex = 0;
  map.setAttribute("aria-label", "Drag or use arrow keys to spin Earth. Tap a country to learn its name.");
  const halt = globeHand(view, {
    position: () => ({ lon, lat }), turn, rest() {},
    moved() { dragged = true; globalThis.islandBench?.note("Spin"); },
    tap(x, y) {
      selected = atlasHit(ids, x, y);
      if (selected === atlasPortugal || (visible && Math.hypot(x - marker[0], y - marker[1]) < (selected ? 7 : 14))) return onPick("atlantic");
      if (selected) tapped = true;
      globalThis.islandBench?.note(selected ? "Inspect" : "Miss");
      spin();
    },
    idle() {
      if (dragged && tapped) dragged = tapped = false;
      selected = 0; spin();
    }
  });
  spin();
}
