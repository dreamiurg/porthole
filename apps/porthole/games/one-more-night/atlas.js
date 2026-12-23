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
  view.tag(120, 24, "▲ N", atlasColors.gold);
  if (level === "globe") {
    view.samples = new Uint32Array(view.ids.length);
    view.map.style.cursor = "grab";
    atlasGlobe(view, visited, onPick);
  } else {
    view.ids.set(land);
    atlasPaint(view);
    atlasChart(view, visited, onPick);
  }
}

function atlasScreen(root) {
  const { ink, cream } = atlasColors;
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
  function move(el, x, y) {
    el.style.left = x / 2.4 + "%";
    el.style.top = y / 2.4 + "%";
  }
  function tag(x, y, name, color, go) {
    const el = element(go ? "button" : "span",
      "transform:translate(-50%,-50%);font:750 4.7cqw/1.15 system-ui,sans-serif;" +
      "background:none;border:0;padding:0;width:max-content;max-width:62%;text-align:center;" +
      (go ? "cursor:pointer;min-width:16%;min-height:16%;touch-action:manipulation" : "pointer-events:none"));
    move(el, x, y);
    const label = document.createElement("span");
    label.style.cssText = "display:block;border-radius:2cqw;padding:1cqw 2cqw;background:" + ink + ";color:" + color +
      (go ? ";border:.45cqw solid " + cream + ";box-shadow:0 .65cqw 0 #051630" : "");
    label.textContent = name;
    el.append(label);
    if (go) {
      el.type = "button";
      el.onclick = go;
    }
    return el;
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

  return { ctx, pixels, ids, map, tag, pin, move, local };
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
    if (ids[n] === selected) return picked;
    if (ids[n] === atlasPortugal && spec === omnLand.atlantic) return patch > .5 ? shine : warm;
    if (Math.abs(latitude) > 68 + 3 * patch) return snow;
    if (Math.abs(Math.abs(latitude) - 24) < 8 + patch) return patch > .2 ? sand : dune;
    return patch > .9 ? lime : patch < -.4 ? pine : meadow;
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
      else if (!ids[n - 1] || !ids[n - 240]) rgb = id === atlasPortugal ? shine : surf;
      else if (!ids[n + 1] || !ids[n + 240]) rgb = rim;
      else if (ids[n + 1] !== id || ids[n + 240] !== id) rgb = border;
      else rgb = terrain(n);
      const k = n * 4;
      pixels.data[k] = rgb[0]; pixels.data[k + 1] = rgb[1]; pixels.data[k + 2] = rgb[2]; pixels.data[k + 3] = 255;
    }
  }
  ctx.putImageData(pixels, 0, 0);
}

function atlasChart(view, visited, onPick) {
  const { ctx, map, pin, tag, local, spec } = view;
  const { ink, cream, gold, mint } = atlasColors;
  const { lisbon, horta, madalena } = chapter.places;
  const ocean = spec === omnLand.atlantic;
  const point = (lon, lat) => [120 + (lon - spec.lon) * 120 * Math.cos(spec.lat * Math.PI / 180) / spec.span,
                              120 - (lat - spec.lat) * 120 / spec.span];
  const left = point(...horta.point), right = point(...(ocean ? lisbon : madalena).point);
  const west = ocean ? "islands" : "horta", east = ocean ? "lisbon" : "madalena";
  ctx.strokeStyle = cream; ctx.lineWidth = 1.6;
  ctx.beginPath();
  if (ocean) {
    ctx.setLineDash([4, 4]);
    ctx.moveTo(...right); ctx.quadraticCurveTo(120, 68, ...left); ctx.stroke();
    const plane = [
      "    rr     r ", "     ##    r ", "      ##  ## ",
      "  ########## ", " #bbbb#######", "  rrrrrrrrr  ",
      "      ##     ", "     ##      ", "    rr       ",
    ];
    plane.forEach((row, y) => [...row].forEach((p, x) => {
      if (p === " ") return;
      ctx.fillStyle = p === "r" ? "#ed3529" : p === "b" ? ink : cream;
      ctx.fillRect(102 + x * 2, 85 + y * 2, 2, 2);
    }));
    tag(166, 76, "Portugal", gold);
    tag(211, 99, "Spain", cream);
    tag(120, 195, "Atlantic", mint);
    map.setAttribute("aria-label", "Portugal and the route west from Lisbon to the Azores.");
  } else {
    ctx.moveTo(...left); ctx.lineTo(61, 156); ctx.moveTo(...right); ctx.lineTo(155, 171); ctx.stroke();
    tag(67, 86, "Faial", gold);
    tag(171, 105, "Pico", gold);
    tag(120, 205, "Azores", mint);
    map.setAttribute("aria-label", "Horta on Faial lies west of Madalena on Pico.");
  }
  pin(left, visited.includes("horta") || (ocean && visited.includes("madalena")));
  pin(right, visited.includes(east));
  tag(ocean ? 50 : 61, 156, ocean ? "Azores" : "Horta", cream, () => onPick(west));
  tag(ocean ? 178 : 155, ocean ? 156 : 171, ocean ? "Lisbon" : "Madalena", cream, () => onPick(east));
  map.onclick = e => {
    const [x, y] = local(e);
    const distance = p => Math.hypot(x - p[0], y - p[1]);
    if (Math.min(distance(left), distance(right)) <= 21) onPick(distance(left) < distance(right) ? west : east);
  };
}

function atlasGlobe(view, visited, onPick) {
  const { map, ids, tag, pin, move, local } = view;
  let lon = -11, lat = 21, selected = 0, marker, drag, visible;
  const link = tag(120, 60, "Portugal", atlasColors.cream, () => visible ? onPick("atlantic") : turn(-11, 21));
  const name = tag(120, 185, "", atlasColors.mint);
  name.setAttribute("aria-live", "polite");
  function spin() {
    marker = atlasProject(view, lon, lat);
    atlasPaint(view, selected);
    const [x, y, z] = marker;
    const by = y > 82 ? y - 25 : y + 25;
    // Reserve the north and back controls, including the circular crop on the far corners.
    visible = z > .5 && y > 39 && (x > 103 || by > 94) &&
              Math.hypot(Math.abs(x - 120) + 32, Math.abs(by - 120) + 20) < 118;
    if (visible) pin(marker, visited.includes("lisbon"));
    move(link, visible ? x : 120, visible ? by : 193);
    link.hidden = !!selected && (!visible || y > 150);
    link.firstChild.textContent = visible ? "Portugal" : "Find Portugal";
    name.hidden = !selected;
    name.firstChild.textContent = selected ? omnLand.names[selected] : "";
  }
  function turn(x, y) {
    lat = Math.max(-90, Math.min(90, y));
    lon = ((x + 180) % 360 + 360) % 360 - 180;
    selected = 0;
    spin();
  }
  map.tabIndex = 0;
  map.setAttribute("aria-label", "Drag or use arrow keys to spin Earth. Tap a country to learn its name.");
  map.onpointerdown = e => {
    if (!e.isPrimary || e.button !== 0) return;
    const [x, y] = local(e);
    map.setPointerCapture(e.pointerId);
    drag = { x, y, lat, lon, moved: false };
  };
  map.onpointermove = e => {
    if (!drag || !e.isPrimary) return;
    const [x, y] = local(e);
    const dx = x - drag.x, dy = y - drag.y;
    if (!drag.moved && Math.hypot(dx, dy) < 4) return;
    drag.moved = true;
    turn(drag.lon - dx * .62, drag.lat + dy * .62);
  };
  map.onlostpointercapture = () => { drag = null; };
  map.onpointerup = e => {
    if (!drag || !e.isPrimary || drag.moved) return;
    const [x, y] = local(e);
    selected = ids[Math.floor(y) * 240 + Math.floor(x)] || 0;
    if (selected === atlasPortugal || (visible && Math.hypot(x - marker[0], y - marker[1]) < (selected ? 7 : 14))) onPick("atlantic");
    else spin();
  };
  map.onkeydown = e => {
    const d = { ArrowLeft: [-12, 0], ArrowRight: [12, 0], ArrowUp: [0, 12], ArrowDown: [0, -12] }[e.key];
    if (!d) return;
    e.preventDefault();
    turn(lon + d[0], lat + d[1]);
  };
  spin();
}
