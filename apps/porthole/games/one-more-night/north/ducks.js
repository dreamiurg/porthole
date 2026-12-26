const duckArt = duckSprites();

function duckSprites() {
  const x = i => 84 + 78*(i%5), y = i => 132 + 68*Math.floor(i/5);
  const at = (x,y,art) => `<g transform="translate(${x} ${y})">${art}</g>`;
  const p = (d,c) => `<path d="${d}" fill="${c}"/>`;
  const ink = "#102139", paper = "#fff4cf", foam = "#8be9d8";
  const ripple = p("M-32 12h10v4h42v-4h12v6h-8v4h-48v-4h-8Z","#124977") +
    p("M-36 10h14v4h-14ZM14 18h18v4h-18ZM-14 22h14v2h-14Z",foam);
  const duckling = p("M-14 -14h14v4h4v10h8v-4h8v12h-4v6h-30v-4h-4v-20h4Z",ink) +
    p("M-12 -12h10v4h4v10h12v-4h4v8h-4v6h-26v-4h-4v-16h4Z","#ffcf45") +
    p("M-12 -10h8v4h-8ZM0 4h10v4h-10Z",paper) +
    p("M-22 -2h10v6h-10ZM-10 10h22v2h-22Z","#ed762d") +
    p("M-12 -6h4v4h-4Z",ink);
  const mother = p("M-22 -24h16v6h6v18h18v-6h12v14h-6v6h-8v4h-34v-4h-6v-6h-4v-26h6Z",ink) +
    p("M-22 -22h14v6h6v18h22v-6h8v10h-6v6h-8v4h-30v-4h-6v-6h-4v-22h4Z",paper) +
    p("M-34 -12h16v8h-16ZM-32 -4h10v2h-10Z","#ff893b") +
    p("M-20 -16h6v6h-6ZM-10 4h24v4h-4v4h-16v-4h-4Z","#905236") +
    p("M-20 -16h6v6h-6Z",ink) + p("M-26 -2h24v6h-24Z","#ee4743");
  const rock = ripple + p("M-34 14v-20h8v-12h10v-8h32v6h8v10h8v26h-6v6h-48v-8Z",ink) +
    p("M-30 10v-14h8v-12h8v-6h26v6h8v8h8v20h-8v6h-40v-8Z","#425375") +
    p("M-30 4v-8h8v-12h8v-6h24v10h-8v6h-10v10Z","#8196ab") +
    p("M-22 -14h8v-8h20v4h-14v6h-14ZM10 4h8v4h-8Z","#b6c7cc") +
    p("M-18 -22h8v-6h16v4h10v6h-24v4h-10Z","#a4bd5e");
  const rush = p("M-2 14v-32h4v32ZM-8 14v-10h-4v-10h4v6h4v14ZM4 14v-16h4v-8h4v12h-4v12Z","#bad763") +
    p("M-4 -26h8v14h-8Z","#853f2d") + p("M-4 -26h4v10h-4Z","#e99449");
  const nest = at(-18,-2,rush) + at(6,-6,rush) + at(24,0,rush) +
    p("M-34 10h10v4h46v-4h10v10h-8v6h-48v-6h-10Z","#8e502e") +
    p("M-30 12h10v4h40v-4h10v4h-8v6h-44v-4h-8Z","#ffcb65");
  return {x, y, at, p, ink, ripple, duckling, mother, rock, rush, nest};
}

function duckOpen(water, cell, step) {
  return water(cell+step) && Math.abs((cell+step)%5-cell%5)<=1;
}

// A swipe anywhere but on Undo moves the family. The same distance counts as on the console.
function duckSwipes(root, go) {
  const off = new AbortController();
  let from;
  function begin(e) {
    from = e.isPrimary && !e.target.closest("button:not(.clear)") ? e : null;
  }
  function end(e) {
    if (!from || !e.isPrimary) return;
    const scale = 480/root.getBoundingClientRect().width;
    const dx = (e.clientX-from.clientX)*scale, dy = (e.clientY-from.clientY)*scale;
    from = null;
    if (Math.max(Math.abs(dx),Math.abs(dy))<24) return;
    // A mouse also clicks where the swipe ends. That click is not a tap.
    const click = new AbortController();
    addEventListener("click",e=>e.stopPropagation(),{capture:true,signal:click.signal});
    setTimeout(()=>click.abort());
    go(Math.abs(dx)>=Math.abs(dy) ? Math.sign(dx) : 5*Math.sign(dy));
  }
  root.addEventListener("pointerdown",begin,{signal:off.signal});
  addEventListener("pointerup",end,{signal:off.signal});
  addEventListener("pointercancel",()=>{from = null;},{signal:off.signal});
  return ()=>off.abort();
}

function duckArrows(cell, water, button, swim) {
  const {x, y, at, p, ink} = duckArt;
  let art = "";
  for (const [step,dir,angle] of [[1,"right",0],[5,"down",90],[-1,"left",180],[-5,"up",270]]) {
    let end = cell;
    while (duckOpen(water, end, step)) end+=step;
    if (end===cell) continue;
    const arrow = p("M-8 -10h10v4h4v4h4v4h-4v4h-4v4h-10Z",ink) +
      p("M-4 -6h4v4h4v4h-4v4h-4Z","#fff487");
    art += at(x(cell)+50*Math.sign(x(cell+step)-x(cell)), y(cell)+44*Math.sign(y(cell+step)-y(cell)),
      `<g transform="rotate(${angle})">${arrow}</g>`);
    for (let i=cell; i!==end;) {
      i+=step;
      const label = i===cell+step ? "Swim "+dir : "Swim "+dir+" "+(i-cell)/step;
      const near=i===cell+step;
      const dx=near ? Math.sign(x(cell)-x(i))*9 : 0, dy=near ? Math.sign(y(cell)-y(i))*9 : 0;
      button(label,x(i)+dx,y(i)+dy,76+2*Math.abs(dx),66+2*Math.abs(dy),()=>swim(step),"clear");
    }
  }
  return art;
}

const duckFlip = art => `<g transform="scale(-1 1)">${art}</g>`;
// The mother with the ducklings she has found close around her.
function duckFamily(found, right) {
  const seats = [[32,22],[2,26],[-30,23],[32,-20],[6,-21],[-28,-27]].slice(0,found)
    .map(([sx,sy])=>duckArt.at(sx,sy,duckArt.duckling));
  const art = seats.slice(3).join("")+duckArt.mother+seats.slice(0,3).join("");
  return duckArt.ripple+(right ? duckFlip(art) : art);
}

// The family swims the lane it has already been saved at the end of, and each duckling joins as she passes.
// `joins` says after how many cells she meets each one.
function duckSwim({from, to, cells, joins}, tools) {
  const {root, show, render, say, cleanup} = tools, {x, y} = duckArt, STROKE = 105;
  const arrive = () => {
    render();
    if (to.cell===15 && to.count!==63) say("Some are still out there!");
  };
  // Another move made on the way starts where this one ends.
  const moving = !root.querySelector(".arrows");
  if (moving || matchMedia("(prefers-reduced-motion:reduce)").matches) return arrive();
  const dx = x(to.cell)-x(from.cell), dy = y(to.cell)-y(from.cell), time = 100+STROKE*cells;
  root.querySelectorAll(".arrows,.clear").forEach(e=>e.remove());
  const mother = root.querySelector(".mother");
  let found = 6-root.querySelectorAll(".chick").length;
  const draw = () => {mother.innerHTML = duckArt.at(x(from.cell),y(from.cell),duckFamily(found,to.right));};
  draw();
  mother.animate([{transform:"none"},{transform:`translate(${dx}px,${dy}px)`}],
    {duration:time,fill:"forwards"});
  const timers = joins.map(([chick,after])=>setTimeout(()=>{
    root.querySelector(`[data-chick="${chick}"]`).remove();
    found++;
    draw();
    root.querySelector(".mission b").textContent = "Ducklings "+found+"/6";
  },STROKE*after-25));
  cleanup(()=>timers.forEach(clearTimeout));
  show(time,arrive);
}

// Everyone rests in the nest for a moment before the page turns.
function duckNest(art, tools) {
  const {at, x, y, duckling} = duckArt;
  const seats = [[50,304],[84,294],[116,304],[62,366],[92,372],[118,354]].map(([sx,sy],i)=>
    at(sx,sy,i%3 ? duckling : duckFlip(duckling)));
  tools.svg(art+seats.slice(0,3).join("")+at(x(15),y(15),duckFamily(0,false))+seats.slice(3).join(""));
  tools.caption("Ducklings 6/6","Everyone is home!");
  tools.button("Next",240,410,110,66,tools.win);
  tools.show(2500,tools.win,400);  // A tap meant for the swim can land just after it.
}

// Swim in a straight line until a rock or the bank stops the family.
function duckPuzzle(id, tools) {
  const {root, state, svg, caption, button, redraw, say, glow, cleanup, save} = tools;
  const rocks = [0,1,4,5,16], chicks = [19,6,8,14,3,18], reeds = 15;
  const route = state.route || [];
  const last = () => route.at(-1) || {cell:9, count:0, right:false};
  const {cell, count, right} = last();
  const found = chicks.filter((_,i)=>count & (1<<i)).length;
  const water = i => i>=0 && i<20 && !rocks.includes(i);
  const {x, y, at, p, ripple, duckling, rock, rush, nest} = duckArt;
  let art = `<style>@media(prefers-reduced-motion:no-preference){
    .ripples{animation:drift 2.8s steps(5) infinite alternate}
    @keyframes drift{to{transform:translateX(10px)}}}</style>
    <rect width="480" height="480" fill="#146b95"/>`;
  art += p("M0 0h480v304h-42v-140h-76v-68h-244v68h-76v140h-42Z","#1d83a1");
  let waves = "";
  for (let j=0;j<68;j++) {
    waves += at(j*86%474,94+j*62%328,p("M0 0h18v4h-18ZM22 -4h8v4h-8Z",j%3 ? "#2997ad" : "#65cfd1"));
  }
  art += `<g class="ripples">${waves}</g>`;
  art += p("M0 92h202v74h-160v132h-42ZM356 92h124v208h-42v-134h-82ZM0 370h124v-66h76v66h280v110h-480Z","#174368");
  for (const i of rocks) art += at(x(i),y(i),rock);
  for (let i=0;i<14;i++) art += at(26+i*34,402+(i%3)*10,rush);
  art += at(x(reeds),y(reeds),nest);
  if (cell===reeds && count===63) return duckNest(art, tools);
  chicks.forEach((c,i)=>{
    if (!(count & (1<<i))) art += `<g class="chick" data-chick="${i}">${at(x(c),y(c),ripple + duckling)}</g>`;
  });

  function swim(step) {
    const from = last(), joins = [];  // A swipe on the way starts from the end of the lane, not from this page.
    let end = from.cell, mask = from.count, cells = 0;
    if (end===reeds && mask===63) return;
    while (duckOpen(water, end, step)) {
      end += step;
      cells++;
      const chick = chicks.indexOf(end);
      if (chick<0 || mask & (1<<chick)) continue;
      mask |= 1<<chick;
      joins.push([chick,cells]);
    }
    if (!cells) return glow();
    route.push({cell:end, count:mask, right:step===1 || (step!==-1 && from.right)});
    state.route = route;
    save();
    duckSwim({from, to:last(), cells, joins}, tools);
  }

  art += `<g class="mother">${at(x(cell),y(cell),duckFamily(found,right))}</g>
    <g class="arrows">${duckArrows(cell, water, button, swim)}</g>`;
  svg(art);
  caption("Ducklings "+found+"/6", found===6 ? "Nest: go in from the top!" : "Swipe Mom to get them!");
  button("Undo",240,410,100,66,()=>{
    if (!route.length) return say("Find the six little ducks.");
    route.pop();
    redraw();
  },"navy");
  cleanup(duckSwipes(root, swim));
}
