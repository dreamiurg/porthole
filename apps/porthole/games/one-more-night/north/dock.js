function dockPuzzle(id, ui) {
  const page = id === "tickets" ? id : ui.state.quay ? "quay" : "card";
  dockScenes[page](ui);
}

const dockScenes = {};
{
  const ink = "#102139", paper = "#fff1cc", gold = "#ffcf55", red = "#df463b", foam = "#85efdb";
  const rect = (x,y,w,h,c) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}"/>`;
  const path = (d,c) => `<path fill="${c}" d="${d}"/>`;
  const at = (x,y,art,k=1) => `<g transform="translate(${x} ${y}) scale(${k})">${art}</g>`;
  const text = (x,y,t,c=paper,size=20) => `<text x="${x}" y="${y}" fill="${c}" text-anchor="middle" style="font:bold ${size}px 'Trebuchet MS',sans-serif">${t}</text>`;
  const duck = "M-10 -9h8v2h2v9h5v-2h5v-3h2V7h-3v3H-7V8h-3V1h4v-3h-5v-2h-3v-3h4Z";

  dockScenes.card = function(ui) {
    const {state:s, svg, button, caption, redraw, pic} = ui;
    const tap = (...args) => button(...args,"clear");
    const seen = s.seen ??= [false,false];
    const ready = seen.every(Boolean);
    caption("Sól’s boat photo", ready ? "High front and two masts." : "Tap both marks for clues.");
    pic("port",240,232,246,246).classList.add("framed");
    let art = "";
    for (const [n,x,y,label] of [[0,213,172,"Two masts"],[1,282,266,"High front"]]) {
      const c = seen[n] ? foam : gold;
      art += at(x,y,path("M-36 -32h20v5h-15v14h-5M36 -32h-20v5h15v14h5M-36 32h20v-5h-15v-14h-5M36 32h-20v-5h15v-14h5",c));
      if (seen[n]) art += rect(x-58,y+20,116,30,ink) + text(x,y+42,label,c);
      else art += rect(x-18,y-18,36,36,ink) + text(x,y+10,"?",gold,28);
      tap(label,x,y,104,80,() => {
        seen[n] = true;
        redraw();
      });
    }
    svg(art);
    if (ready) button("Find the boat",240,401,190,66,() => {
      s.quay = true;
      redraw();
    });
  };

  function flag(n) {
    const symbols = ["M-11 -2h3v-3H4v3h3v-3h5V6H7V3H4v3H-8V3h-3",duck,
      "M-2 -11h4v8h9v6H3v5h5v-2h4v4H8v2H-8v-2h-4V6h4v2h5V3h-8v-6h9"];
    return rect(-18,-14,36,28,"#143a67") + path(symbols[n],gold) +
      (n === 2 ? "" : rect(-8,-6 + (n ? 0 : 4),2,2,ink));
  }

  dockScenes.duckFlag = () => flag(1);

  function ship(n) {
    const hull = n ? "M4 61h28v-3h12v-4h14v-4h12v-3h28v8h-2v9h-2v7h-2v7H11v-4H7v-6H4" :
      "M2 61h96v5h-4v5h-7v4h-9v3H17v-3H9v-4H5v-4H2";
    let art = rect(0,0,100,82,"#91ceeb") +
      path("M0 17h5v-5h9V8h15v3h8v6h11v3H0M78 35h5v-4h9v-3h8v9H78",paper) +
      path("M0 39h6v-5h9v3h8v4h14v4h33v-3h8v-2h12v-4h10v29H0","#5a829f") +
      rect(0,59,100,23,"#2183a2") + rect(0,72,100,10,"#16577c") +
      path("M0 70h15v2H0M82 68h18v2H82M8 80h28v1H8M55 79h19v2H55",foam);
    if (n !== 2) art += rect(24,16,4,31,ink) + rect(25,16,2,31,gold) + rect(17,23,18,2,ink);
    art += rect(58,2,4,61,ink) + rect(59,3,2,60,gold) + rect(51,18,17,2,ink) +
      path("M60 22L42 49h-2l19 -29M61 23L86 53h-2L61 27",paper) +
      at(77,16,flag(n),0.9) + rect(32,28,6,9,ink) + rect(32,28,6,4,red) +
      rect(12,36,37,28,ink) + rect(14,38,33,25,paper) + rect(10,35,41,3,ink);
    for (let x = 16; x < 46; x += 8) art += rect(x,40,6,8,ink) + rect(x+1,41,2,5,"#468b9e");
    art += rect(18,50,10,10,red) + rect(20,52,6,6,paper) + rect(21,53,4,4,ink);
    return art + at(0,2,path(hull,ink)) + path(hull,"#9f2530") + at(0,-3,path(hull,paper)) +
      path(hull,red) + rect(13,71,72,3,"#a52b36") + rect(9,68,77,2,"#ff8151") +
      (n ? path("M45 65h10v-3h12v-3h10v-2h18v3H78v2H68v3H56v2H45",paper) : "");
  }

  dockScenes.quay = function(ui) {
    const {state:s, svg, button, caption, say, redraw, win, pic} = ui;
    const tap = (...args) => button(...args,"clear");
    const i = s.boat;
    caption("Húsavík", i == null ? "Two masts and a high front." : "Look for Sól’s duck flag.");
    let art = "";
    if (i == null) pic("port",240,187,154,154).classList.add("framed");
    else {
      art += rect(109,111,262,151,"#397fa2") + at(119,112,ship(i),1.8) +
        at(325,166,flag(i),2.2) + text(327,226,["Fish","Duck","Anchor"][i]) + text(327,248,"flag");
    }
    for (const [n,x] of [120,240,360].entries()) {
      art += rect(x-54,271,108,90,i===n ? gold : paper) + at(x-50,275,ship(n));
      tap(["Left","Middle","Right"][n]+" boat",x,316,108,90,() => {
        s.boat = n;
        redraw();
      });
    }
    svg(art);
    if (i != null) {
      button("Photo",181,403,108,66,() => {
        s.quay = false;
        s.boat = null;
        redraw();
      },"navy");
      button("Our boat",299,403,108,66,() => {
        if (i === 1) return win();
        say(i ? "One mast. That’s the ferry!" : "Low front. The mail boat!",365);
      });
    }
  };

  dockScenes.tickets = function(ui) {
    const {state:s, svg, button, caption, say, redraw, win} = ui;
    const tap = (...args) => button(...args,"clear");
    const done = s.punched ??= [false,false];
    const shapes = ["M0 -14l4 9h11L6 2l4 11L0 7l-10 6 4-11-9-7h11Z","M-13 -9h3v-3h7v3h6v-3h7v3h3V1h-3v3H7v3H4v3H1v3h-2v-3h-3V7h-3V4h-3V1h-3",duck,];
    const names = ["Star","Heart","Duck"];
    const marks = [2,0];
    const tools = [];
    const prompt = s.ticket != null ? "Tap its matching punch." : s.punch != null ? "Tap the matching ticket." : "Tap a punch or a ticket.";
    caption("Sól’s tickets",prompt);
    let art = rect(0,104,480,376,"#194564");
    function choose(ticket,punch) {
      if (ticket != null && punch != null) {
        if (marks[ticket] !== punch) return say("Try the same shape.",104);
        done[ticket] = true;
        if (done.every(Boolean)) return win();
        ticket = punch = null;
      }
      s.ticket = ticket;
      s.punch = punch;
      redraw();
    }
    function item(label,rect,ticket,punch) {
      const [x,y,w,h] = rect;
      const node = tap(label,x,y,w,h,() => choose(ticket ?? s.ticket,punch ?? s.punch));
      tools.push({node,ticket,punch});
      node.onpointerdown = e => node.setPointerCapture(e.pointerId);
      node.onpointerup = e => {
        const other = tools.find(t => {
          const r = t.node.getBoundingClientRect();
          return (t.ticket == null) !== (ticket == null) &&
            e.clientX >= r.left && e.clientX <= r.right && e.clientY >= r.top && e.clientY <= r.bottom;
        });
        if (other) choose(ticket ?? other.ticket,punch ?? other.punch);
      };
    }
    for (const [n,name] of ["JÓN","GUEST"].entries()) {
      const y = 168 + n * 105;
      const color = n ? "#9c303a" : "#10635f";
      const mark = marks[n];
      let ticket = rect(-143,-47,286,94,ink) + rect(-140,-44,280,88,s.ticket===n ? gold : paper) +
        rect(-134,-38,185,28,color) + text(-42,-17,"HÚSAVÍK",paper,21) +
        text(-65,25,name,ink,31) + rect(17,0,27,31,ink) + rect(19,2,23,27,paper) +
        at(31,15,path(shapes[mark],color),0.75);
      for (let j = -37; j < 40; j += 10) ticket += rect(56,j,3,6,"#a88265");
      for (const x of [-143,131]) ticket += rect(x,-8,12,16,"#194564");
      ticket += rect(69,-28,56,56,color) + rect(73,-24,48,48,paper) +
        at(97,0,path(shapes[mark],done[n] ? "#194564" : color),1.35);
      if (done[n]) ticket += rect(-136,-38,186,28,ink) + text(-43,-17,"ABOARD  ✓",foam,20);
      else item(name+" ticket",[240,y,270,88],n,null);
      art += at(240,y,ticket);
    }
    for (const [n,x] of [143,240,337].entries()) {
      art += at(x,371,rect(-40,-37,80,78,ink) + rect(-37,-34,74,66,"#c37635") +
        rect(-37,-34,74,60,s.punch===n ? foam : gold) + rect(-31,-29,62,4,paper) +
        rect(-28,32,56,5,"#8caabe") + at(0,-2,path(shapes[n],ink),1.5));
      item(names[n]+" punch",[x,371,80,78],null,n);
    }
    svg(art);
  };

}
