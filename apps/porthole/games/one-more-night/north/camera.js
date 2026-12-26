// The pocket album and the old camera. All positions are stills, including the timer preview.
function cameraPuzzle(id, ui) {
  if (id === "crew") return cameraScenes.album(ui);
  if (id === "falls") return cameraScenes.prints(ui,false);
  if (id === "group" && ui.state.printed) return cameraScenes.prints(ui,true);
  cameraScenes.camera(ui,id === "group");
}

const cameraScenes = {};
{
  const ink = "#102139", sea = "#1a4560", mint = "#8ce3d2", cream = "#fff2ca";
  const gold = "#ffcf55", brass = "#b77344", rust = "#aa3539", red = "#f35243";
  const rect = (x,y,w,h,c) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}"/>`;
  const path = (d,c) => `<path d="${d}" fill="${c}"/>`;
  const at = (x,y,s) => `<g transform="translate(${x} ${y})">${s}</g>`;
  const text = (x,y,s,c=cream) => `<text x="${x}" y="${y}" fill="${c}" text-anchor="middle" style="font:bold 20px 'Trebuchet MS',sans-serif">${s}</text>`;
  const duck = path("M-10 -10h12v4h2v10h4v-4h8v10h-4v4h-20v-4h-4v-8h2Z",gold) +
    rect(-16,-4,8,6,red) + rect(-8,-6,4,4,ink) + rect(2,6,8,4,cream);
  const anchor = path("M-6 -14h12v10h-4v2h6v4h-6v8h6v-4h-2v-2h8v6h-2v2h-4v2h-6v2h-4v-2h-6v-2h-4v-2h-2v-6h8v2h-2v4h6v-8h-6v-4h6v-2h-4Z",cream) +
    rect(-2,-10,4,4,rust);
  const stand = path("M-6 -24h12v12h4v10h6v10h6v10h6v10h-10v-8h-4v-10h-6v-10h-4v28h-8v-28h-4v10h-6v10h-4v8h-10v-10h6v-10h6v-10h6v-10h4Z",cream) +
    rect(-18,-28,36,10,gold) + rect(-12,-18,24,4,brass);

  function sailor(name, page) {
    const jon = name === "Jón", sol = name === "Sól", mate = name === "Finn";
    const hat = sol ? sea : red;
    const hair = sol ? "#71313d" : mate ? "#302332" : page === 0 ? brass : "#dfd4bb";
    const skin = mate ? "#be754e" : "#ffb784";
    const coat = jon ? "#d3873b" : mate ? sea : "#13817f";
    const badge = jon ? anchor : sol ? rect(-10,-6,20,4,mint) + rect(-10,2,20,4,mint) :
      path("M-4 -12h8v8h8v8h-8v8h-8v-8h-8v-8h8Z",cream);
    return path("M-40 78h12v-6h56v6h12v8h10v48h-100v-48h10Z",ink) +
      path("M-34 84h10v-6h48v6h10v8h10v42h-88v-42h10Z",coat) +
      rect(-40,92,6,42,jon ? gold : mint) + rect(-2,86,4,48,ink) +
      rect(-30,98,24,6,ink) + rect(10,96,30,34,ink) +
      at(24,112,sol ? duck : rect(-8,-2,16,4,cream)) +
      rect(-32,30,64,48,hair) + rect(-24,36,48,40,skin) +
      rect(-18,76,36,8,skin) + rect(-28,54,56,10,skin) +
      rect(-16,48,8,4,hair) + rect(8,48,8,4,hair) +
      rect(-14,54,6,8,ink) + rect(8,54,6,8,ink) + rect(-4,62,8,4,"#c86b52") +
      (sol ? rect(-34,66,12,28,hair) + rect(22,66,12,24,hair) : path("M-26 64h8v6h6v-2h24v2h6v-6h8v14h-6v6h-8v6h-24v-6h-8v-6h-6Z",hair)) +
      path("M-10 70h4v4h12v-4h4v6h-4v2h-12v-2h-4Z",ink) +
      path("M-36 18h6v-8h8v-6h44v6h8v8h6v26h-72Z",ink) +
      path("M-32 18h6v-6h6v-4h40v4h6v6h6v22h-64Z",hat) +
      rect(-32,34,64,6,sol ? "#246480" : rust) +
      rect(-26,18,4,12,sol ? mint : "#ff9664") + at(0,24,badge);
  }

  cameraScenes.album = function(ui) {
    const {state, svg, button, caption, say, redraw, win} = ui;
    const page = state.page || 0, last = page === 3;
    const crew = [["Jón","Sól","Finn"],["Finn","Sól","Jón"],["Sól","Jón","Finn"]][Math.min(page,2)];
    const title = ["At the wheel","A duck in the bay","Last day aboard","Last day aboard"][page];
    const sky = ["#efb174","#87c7de","#f79774","#f79774"][page];
    svg(rect(0,0,480,480,ink) + rect(0,108,480,338,"#6f3b38") + rect(0,114,480,324,brass) +
      rect(0,118,480,310,"#e9be87") + rect(0,126,480,294,cream) +
      rect(48,158,384,184,ink) + rect(54,164,372,172,sky) +
      path("M54 230h26v-12h12v-12h24v10h12v14h44v-6h16v-12h10v-12h28v12h22v8h8v8h66v-12h24v-12h30v12h24v12h26v64H54Z","#708299") +
      rect(54,250,372,86,sea) + rect(54,266,372,4,mint) + rect(54,278,372,6,brass) +
      rect(54,276,372,4,gold) + text(240,149,title,ink) +
      crew.map((name,i)=>at(118+122*i,188,sailor(name,page))).join("") +
      (page === 0 ? `<circle cx="118" cy="336" r="36" fill="none" stroke="#703b32" stroke-width="10" stroke-dasharray="114 114" transform="rotate(180 118 336)"/>` +
        path("M110 290h16v44h-16ZM78 306h12v8h12v8h10v12H98v-8H88v-8H78Z",brass) :
        page === 1 ? at(182,312,duck) + at(308,304,duck) : "") +
      rect(110,356,260,50,ink) + at(138,380,last ? duck : anchor) +
      text(258,387,last ? "Duck patch" : "Anchor cap",cream));
    crew.forEach((name,i) => button(["Left","Middle","Right"][i]+" sailor",118+122*i,254,116,152,()=>{
      if (name !== (last ? "Sól" : "Jón")) {
        return say({Finn:"Finn baked bread at sea.",Jón:"Jón wore the anchor cap.",Sól:"She once made us wait for ducks."}[name],174);
      }
      if (last) return win();
      state.page = page+1;
      redraw();
    },"clear"));
    caption(last ? "Duck rescue" : `Photo ${page+1} of 3`,last ? "Whose coat has a duck patch?" : "Find Jón’s cap with an anchor.");
  };

  function spray(svg,selected) {
    let mist = rect(256,166,164,144,selected ? "#d6f5ffcc" : "#d6f5ff66");
    for (let k=0; k<(selected ? 14 : 6); k++) {
      mist += at(268+k*38%140,180+(k*24+k*k*10)%116,
        path("M-2 -10h4v6h4v4h2v10h-4v2h-8v-2h-4v-10h2v-4h4Z","#5085a9") +
        rect(-6,0,10,8,"#9ae6ed") + rect(-6,0,4,4,"#ffffff"));
    }
    svg(mist);
  }

  cameraScenes.prints = function(ui, cover) {
    const {state, svg, button, caption, say, redraw, win, pic} = ui;
    svg(rect(0,0,480,480,ink) + rect(0,116,480,246,sea) +
      (cover ? text(240,144,"Jón’s album") :
        rect(122,130,108,4,mint) + rect(170,140,84,4,mint) + rect(258,112,6,44,ink) +
        path("M264 114h30v4h32v4h28v12h-28v4h-32v4h-30Z",red) +
        rect(280,114,14,28,cream) + rect(312,118,14,20,cream) + rect(340,122,14,12,cream)));
    for (const [i,x] of [142,338].entries()) {
      const selected = state.bank === i, scene = cover && i ? "port" : "falls";
      const label = cover ? ["Falls","Harbour"][i] : ["Left bank","Right bank"][i];
      svg(rect(x-94,154,188,200,ink) + rect(x-90,158,180,192,selected ? gold : cream));
      pic(cover ? (i ? "trio" : "pair") : scene,x,238,164,144);
      if (!cover && i) {
        spray(svg,selected);
      } else if (!cover && selected) {
        svg(rect(110,238,64,64,ink) + at(142,270,stand));
      }
      svg(text(x,337,label,ink));
      button(label,x,250,178,186,()=>{
        if (cover) {
          state.cover = scene;
          win();
        } else {
          state.bank = i;
          redraw();
        }
      },"clear");
    }
    if (!cover && state.bank != null) {
      button("Set tripod",240,396,184,68,()=>{
        if (state.bank === 0) win();
        else say("Spray! Try the other bank.",236);
      });
    }
    function instructions() {
      caption(cover ? "Album cover" : "The dry side",cover ? "Pick a photo for the front." :
        ["A clear view! Set the tripod.","The spray clouds the lens."][state.bank] || "Tap the dry bank.");
    }
    instructions();
  };

  // The same faces, clothes and scenery as the print. Coordinates use a 920px contact sheet.
  const pair = {eugene:[50,94,178], jon:[226,119,178]};
  const trio = {eugene:[483,129,144], sol:[622,152,144], jon:[765,141,144]};
  function portrait(pic, person, group, x, y) {
    const [left,top,width] = (group ? trio : pair)[person];
    const scale = 88/width;
    const face = pic(group ? "trio" : "pair",x,y,88,98);
    face.style.backgroundSize = (920*scale)+"px auto";
    face.style.backgroundPosition = (-left*scale)+"px "+(-top*scale)+"px";
  }

  function arrange(ui, shot) {
    const {state,svg,button,pic,say,redraw} = ui;
    const {people,names,spots,photographer,ready,spare} = shot;
    const order = [];
    function move(person) {
      if (!state.timer && person === photographer) return say(`${names[person]} has the camera.`,120);
      const i = people.indexOf(person);
      const next = (spots[i]+1)%people.length;
      if (new Set(spots).size === spots.length) spots[spots.indexOf(next)] = spots[i];
      spots[i] = next;
      state.spots = spots;
      redraw();
    }
    const x = spot => 240 + (spot-(people.length-1)/2)*114;
    for (let i=0; i<people.length; i++) {
      const guests = people.filter((person,j)=>spots[j]===i && (state.timer || person!==photographer));
      if (!guests.length) {
        svg(`<rect x="${x(i)-44}" y="149" width="88" height="98" fill="#10213999" stroke="${cream}" stroke-width="4" stroke-dasharray="10 6"/>` +
          text(x(i),208,"?",cream));
      }
      guests.forEach((person,j)=>{
        const dx = x(i) + (2*j-guests.length+1)*10;
        const dy = 198 + (2*j-guests.length+1)*8;
        svg(rect(dx-48,dy-53,96,106,guests.length>1 ? red : cream));
        portrait(pic,person,people.length === 3,dx,dy);
      });
      const front = guests.at(-1);
      if (front) {
        order[i] = front;
        button("Move "+names[front],x(i),198,100,108,()=>move(front),"clear");
      } else {
        button("Open spot "+(i+1),x(i),198,100,108,()=>{
          if (!state.timer) return say(ready ? "Tap the timer." : "Set up the tripod first.",120);
          spots[spare] = i;
          state.spots = spots;
          redraw();
        },"clear");
      }
    }
    const hidden = people.filter(person=>!order.includes(person));
    for (let i=0; i<people.length; i++) {
      const person = order[i] || hidden.shift();
      const key = button(names[person],x(i),310,108,66,()=>move(person),"navy");
      if (!order[i]) key.textContent = names[person] + (person===photographer && !state.timer ? "\ncamera" : "\nhidden");
    }
  }

  function photoHint(group, ready, timer, spots, mover) {
    if (!ready) return "Tap the tripod.";
    if (!timer) return "Tap the timer.";
    if (mover) return `Tap ? to move ${mover}.`;
    if (spots[group ? 0 : 1] !== 0) return "Put Eugene on the left.";
    if (group && spots[2] !== 1) return "Put Sól in the middle.";
    return "";
  }

  const clock = `<circle r="23" fill="${cream}" stroke="${brass}" stroke-width="4"/>` +
    path("M-2 -16h4v14h12v6h-16Z",ink) + rect(-8,-30,16,6,gold);

  // The same little dial the player will use on the next screen.
  const leg = rect(-11,0,22,260,ink) + rect(-6,0,12,260,brass) + rect(-6,0,4,260,gold) +
    rect(-14,88,28,24,ink) + rect(-10,92,20,8,sea) + rect(-10,92,6,8,mint);
  const lens = (r,c) => `<circle cx="236" cy="190" r="${r}" fill="${c}"/>`;
  cameraScenes.timer = [-26,0,26].map(angle=>`<g transform="translate(240 264) rotate(${angle})">${leg}</g>`).join("") +
    rect(208,232,64,46,ink) + rect(214,249,52,14,sea) + rect(214,249,8,14,mint) +
    rect(144,106,44,16,ink) + rect(150,110,32,10,red) +
    rect(120,118,240,128,ink) + rect(126,124,228,34,cream) + rect(126,151,228,7,brass) +
    rect(126,164,228,69,sea) + rect(126,233,228,7,cream) +
    rect(136,130,44,16,ink) + rect(140,134,36,8,mint) + rect(140,134,10,8,"#fff") +
    rect(140,174,32,46,ink) + rect(146,178,6,36,sea) + rect(158,178,6,36,sea) +
    rect(319,181,16,16,ink) + rect(323,185,8,8,red) +
    lens(54,ink) + lens(48,brass) + lens(43,cream) + lens(38,ink) + lens(30,sea) + lens(21,ink) +
    rect(216,168,14,14,mint) + rect(219,168,11,8,"#fff") + rect(232,182,6,6,cream) +
    rect(244,204,10,6,mint) + rect(254,196,6,8,mint) +
    at(322,136,'<circle r="34" fill="#102139"/>'+clock);

  cameraScenes.camera = function(ui, group) {
    const {state, svg, button, caption, redraw, win, pic} = ui;
    const say = message => ui.say(message,120);
    const people = group ? ["eugene","jon","sol"] : ["jon","eugene"];
    const names = {jon:"Jón", eugene:"Eugene", sol:"Sól"};
    const photographer = people.at(-1);
    const spots = state.spots || (group ? [0,2,2] : [1,1]);
    const ready = !group || state.tripod;
    const spare = spots.findIndex((spot,j)=>spots.indexOf(spot)!==j);
    const hint = photoHint(group, ready, state.timer, spots, names[people[spare]]);

    svg(rect(0,0,480,480,ink) + rect(0,112,480,340,brass) + rect(0,118,480,324,gold) +
      rect(0,122,480,312,sea) + rect(0,130,480,296,ink) + rect(0,354,480,6,brass));
    for (const x of [30,450]) {
      let grip = "";
      for (let y=170; y<280; y+=10) grip += rect(x-16,y,32,4,sea);
      svg(grip + rect(x-8,282,16,16,brass) + rect(x-6,288,12,4,ink));
    }
    pic(group ? "port" : "falls",240,198,380,136);
    svg(path("M110 142h28v6h-22v22h-6ZM370 142h-28v6h22v22h6ZM110 252h28v-6h-22v-22h-6ZM370 252h-28v-6h22v-22h6Z",cream));

    arrange(ui, {people, names, spots, photographer, ready, spare});
    function dial(label,cx,icon,on,action) {
      svg(at(cx,398,rect(-38,-34,76,68,on ? mint : brass) + rect(-34,-30,68,60,sea) + icon +
        (on ? path("M16 12h6v6h4v-6h4v-6h6v10h-4v6h-4v4h-8v-4h-4Z",mint) : "")));
      button(label,cx,398,76,68,action,"clear");
    }
    dial("Tripod",142,stand,ready,()=>{
      if (ready) return say("The camera is steady.");
      state.tripod = true;
      redraw();
    });
    dial("Timer",338,clock,state.timer,()=>{
      if (!ready) return say("Set up the tripod first.");
      state.timer = !state.timer;
      redraw();
    });
    button("Snap",240,398,102,68,()=>{
      if (!ready || !state.timer) return say(`${names[photographer]} is missing! ${!ready ? "Try the tripod." : "Try the clock."}`);
      if (hint) return say(spare>=0 ? "Fill the empty spot." : "Tap a name to swap right.");
      if (!group) return win();
      state.printed = true;
      redraw();
    });
    caption(group ? "Eugene, Sól, Jón" : "Eugene, Jón",hint || "Everyone fits! Take the photo.");
  };

}
