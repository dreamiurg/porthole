// The light table uses Chapter I's camera pixels, including the star on the right.
function seaPuzzle(id, ui) {
  seaScenes[id](ui);
}

const seaScenes = {};
{
  const ink = "#142344", paper = "#fff1cc", gold = "#ffd35b", teal = "#14746e";
  const rect = (x, y, w, h, c) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}"/>`;
  const path = (d, c) => `<path fill="${c}" d="${d}"/>`;
  const at = (x, y, art, scale = 1) => `<g transform="translate(${x} ${y}) scale(${scale})">${art}</g>`;
  const text = (x, y, label, c = ink, size = 20) =>
    `<text x="${x}" y="${y}" fill="${c}" text-anchor="middle" font-family="Verdana,sans-serif" font-weight="bold" font-size="${size}">${label}</text>`;
  const dates = ["8 July", "15 July"];

  function frame(x, y, w, h, c) {
    return rect(x - 4, y - 4, w + 8, h + 12, ink) + rect(x, y, w, h, c) +
      rect(x, y + h, w, 4, "#ac7048");
  }

  function desk() {
    let art = "";
    for (let y = 0; y < 480; y += 60) {
      art += rect(0, y, 480, 60, "#472e38") + rect(0, y, 480, 56, "#7d4140") +
        rect(0, y, 480, 4, "#b96548");
      for (let j = 0; j < 14; j++) {
        const x = (j * 58 + y * 3) % 480;
        art += rect(x, y + 6 + j * 18 % 48, 25 + j * 31 % 90, 3, j % 2 ? "#934944" : "#6a393d");
      }
    }
    return art;
  }

  // A bank of snow, a darker near shore and short glints on the bay.
  function bay() {
    let water = rect(0, 0, 160, 60, "#76c1dc") + rect(0, 12, 160, 18, "#afe4e2") +
      rect(0, 21, 160, 10, "#ffe3b6") +
      path("M0 6h18V4h14v2h10v2H0M90 11h15V9h9V7h15v2h12v3H90", "#e9f8e5") +
      path("M0 16h11v3h6v2h12v3h8v2h21v2h31v-3h8v-2h7v-2h9v-4h7v-3h6v-2h6v4h8v3h5v2h15v12H0", "#6689ad") +
      path("M0 16h11v3h6v2h5v2h-9v-2H8v-2H0M104 21h9v-4h7v-3h6v-2h6v4h8v3h-10v-2h-5v2h-8v2h-7v2h-6", "#fff4dd") +
      path("M0 23h14v2h9v2h13v2h9v2h64v-3h8v-1h11v-2h14v-3h18v11H0", "#3b5879") +
      rect(0, 31, 160, 29, "#337eb1") + rect(0, 32, 160, 3, "#63c2d3") +
      rect(0, 47, 160, 13, "#295e94");
    const colors = ["#4fa8c5", "#244f87", "#b5ebdf", "#357fa9"];
    for (let j = 0; j < 92; j++) {
      const x = j * 43 % 160;
      water += rect(x, 33 + (j * 17 % 26), Math.min(160 - x, 2 + j * 23 % 13), 1, colors[j % 4]);
    }
    return water;
  }

  function tail(visitor, close = false) {
    const pixels = {};
    paintFluke({
      fillRect(x, y) {
        if (visitor && this.fillStyle === "#fff8d8") return;
        const bend = visitor ? Math.max(0, 16 - x) : 0;
        (pixels[this.fillStyle] ??= []).push(`M${x} ${y - 7 + bend}h1v1h-1z`);
      },
    }, "star", 0);
    let art = Object.entries(pixels).map(([color, d]) => path(d.join(""), color)).join("");
    if (visitor) {
      art += path("M55 6h5v1h1v1h1v4h-1v1h-1v1h-5v-1h-1v-1h-1V8h1V7h1", "#fff8d8") +
        path("M57 1h1v2h1v2h-3V3h1M49 7h3v3h-2V9h-1M63 7h3v2h-1v1h-2M50 16h1v-2h1v-1h2v2h-2v1h-1M61 13h2v1h1v2h-2v-1h-1M67 4h1v1h-1M63 18h1v2h-1M49 11h1v1h-1", "#bdf6ff");
    }
    if (close) return art;
    return art + path("M11 30h9v-1h4v2h8v-2h4v2h8v-1h9v1h13v2H11", "#a1e6ea") +
      path("M22 31h9v1h-9M38 30h5v1h-5M46 31h12v1H46M25 23h1v3h-1M28 26h1v2h-1M52 24h1v3h-1M56 22h1v2h-1", paper);
  }

  function stamp(i, x, y) {
    const c = i ? "#125799" : "#b63a39";
    return at(x, y, rect(-17, -17, 34, 34, c) + rect(-14, -14, 28, 28, paper) +
      path(i ? "M-2 -12h4v5h8v3H2V7h3V5h3V1h4v7H8v2H4v2h-8v-2h-4V8h-4V1h4v4h3v2h3V-4h-8v-3h8"
        : "M-1 -12V4h-10V1h3v-4h3v-5h2v-4M2 -9v13h9V1H8v-4H5v-6M-12 6h24l-4 5H-8", c));
  }

  seaScenes.prints = function(ui) {
    const {state:s, svg, button, caption, say, redraw, win} = ui;
    const tap = (...args) => button(...args,"clear");
    const open = s.open ??= [false, false];
    const filed = s.filed ??= [false, false];
    const i = s.pick;
    function instruction() {
      return i == null ? (open.includes(false) ? "Lift a paper cover." : "Pick the loose photo.") :
      s.hint ? "Find its stamp in the log." : "Tap its day in the log.";
    }
    const prompt = instruction();
    caption("Harbour log", prompt);
    let art = desk() + frame(111, 111, 258, 40, "#26566b") + text(240, 138, "Húsavík  ·  July", paper);
    for (const [n, x] of [145, 335].entries()) {
      const selected = i === n;
      art += frame(x - 85, 165, 170, 125, selected ? gold : paper) +
        rect(x - 80, 170, 160, 72, "#96d9df") + rect(x - 80, 211, 160, 31, "#346ca4") +
        at(x - 80, 174, tail(n), 2) + stamp(n, x - 56, 266) + text(x + 17, 273, dates[n]);
      if (!open[n]) {
        art += path(`M${x - 86} 163h174v130h-174ZM${x + 10} 177v36h48v-36Z`, "#e4ba80") +
          rect(x - 72, 181, 68, 6, "#be8656") + rect(x - 72, 195, 46, 5, "#be8656") +
          text(x, 258, "Lift") + path(`M${x + 52} 293v-36h36Z`, "#fff5ce");
      }
      if (filed[n]) art += rect(x - 83, 245, 166, 43, teal) + text(x, 274, dates[n] + "  ✓", paper);
      else tap(open[n] ? dates[n] : "Lift photo " + (n + 1), x, 228, 170, 126, () => {
        open[n] = true;
        s.pick = n;
        redraw();
      });
    }
    function logEntries() {
      for (const [n, x] of [318, 162].entries()) {
        art += frame(x - 73, 311, 146, 66, filed[n] ? teal : paper);
        const stamped = s.hint && !filed[n];
        if (stamped) art += stamp(n, x - 47, 344);
        art += text(x + (stamped ? 20 : 0), 351, dates[n] + (filed[n] ? "  ✓" : ""), filed[n] ? paper : ink);
        if (!filed[n]) tap("Log " + dates[n], x, 344, 146, 66, () => {
          if (i == null) return say(prompt,131);
          if (n !== i) {
            if (s.hint) return say("Try the same shape.",131);
            s.hint = true;
            return redraw();
          }
          filed[n] = true;
          s.pick = null;
          if (filed.every(Boolean)) win();
          else redraw();
        });
      }
    }
    logEntries();
    svg(art);
  };

  seaScenes.flukes = function(ui) {
    const {state:s, svg, button, caption, say, redraw, win} = ui;
    const tap = (...args) => button(...args,"clear");
    const i = s.date ?? 1;
    let art = desk();
    if (!s.edge) {
      caption("The star", "Find the same star as Horta.");
      for (const [x, n] of [[143, 0], [337, i]]) {
        art += frame(x - 84, 154, 168, 122, paper) +
          `<svg x="${x - 80}" y="158" width="160" height="114" viewBox="44 0 28 20" overflow="hidden">` +
          rect(44, 0, 28, 20, "#98cdd7") + tail(n, true) + "</svg>";
      }
      art += rect(107, 111, 266, 37, ink) + text(152, 137, "Horta", paper) + text(312, 137, dates[i], gold);
      svg(art);
      dates.forEach((date, n) => button(date, 172 + n * 136, 322, 128, 66, () => {
        s.date = n;
        redraw();
      }, i === n ? "gold" : "navy"));
      button("Stars match", 240, 399, 194, 66, () => {
        if (i) return say("Just spray round a spot!",266);
        s.edge = true;
        redraw();
      });
      return;
    }

    caption("The whole tail", s.found ? "Which day matches Horta?" : "Tap the tip that bends down.");
    for (const [n, label] of ["Horta", ...dates].entries()) {
      const y = 112 + n * 82;
      art += frame(152, y, 176, 70, paper) + rect(156, y + 3, 168, 64, "#87cbd3") +
        rect(156, y + 52, 168, 15, "#397cac") + at(160, y + 2, tail(n === 2), 2);
      const x = n ? 99 : 378;
      art += rect(x - 44, y + 41, 88, 32, ink) + text(x, y + 64, label, paper);
      if (!s.found) {
        for (const side of [0, 1]) {
          tap(label + (side ? " right tip" : " left tip"), 198 + side * 84, y + 35, 84, 70, () => {
            if (n !== 2 || side) return say("That tip points up.",381);
            s.found = true;
            redraw();
          });
        }
      }
    }
    if (s.found) art += path("M155 292h24v4h-20v32h20v4h-24M198 292h-10v4h6v32h-6v4h10", gold);
    svg(art);
    if (s.found) {
      dates.forEach((date, n) => button(date, 180 + 120 * n, 388, 114, 66, () => {
        if (n) return say("That tip bends down.",420);
        win();
      }));
    }
  };

  function cabin() {
    let art = rect(0, 6, 160, 54, "#9b3437") + rect(0, 8, 160, 42, paper) +
      rect(0, 0, 160, 6, ink) + rect(4, 0, 150, 3, "#cb5544");
    for (let x = 8; x < 152; x += 50) {
      art += rect(x, 12, 44, 34, ink) + rect(x + 3, 15, 38, 28, "#326586") +
        at(x + 3, 15, path("M0 0h22L0 22ZM0 26L26 0h6L4 28H0", "#66adbb"));
    }
    return art;
  }

  seaScenes.seats = function(ui) {
    const {state:s, svg, button, caption, say, redraw, win} = ui;
    const tap = (...args) => button(...args,"clear");
    const pair = s.pair ||= [];
    const blocked = s.look === 1 || s.look === 2;
    const note = pair.length === 2 ? "Who gets the window?" : blocked ? "The cabin blocks the view." :
      !pair.length ? "Find two clear seats together." : "Pick a seat next to this one.";
    caption("Window seats", note);
    let art = at(0, 0, bay(), 3) + rect(0, 178, 480, 302, "#965545") +
      rect(0, 178, 480, 8, ink) + rect(0, 182, 480, 4, paper);
    for (let y = 190; y < 480; y += 32) {
      art += rect(0, y, 480, 3, "#6e3e3a") + rect(0, y + 3, 480, 3, "#ca8058");
    }
    art += frame(120, 110, 240, 90, gold) + at(120, 110, blocked ? cabin() : bay(), 1.5);
    if (s.look != null) art += rect(196, 170, 88, 30, ink) + text(240, 192, "Seat " + (s.look + 1), paper);
    art += at(118, 207, cabin());
    for (let n = 0; n < 5; n++) {
      const x = 76 + 82 * n;
      const chosen = pair.includes(n);
      if (n === s.look) art += at(x, 270, path("M-4 0v-10h-8L0 -22l12 12H4V0", gold));
      art += at(x, 305, rect(-34, -38, 68, 74, ink) + rect(-28, -32, 56, 62, chosen ? gold : "#4eaab8") +
        rect(-27, -31, 54, 5, chosen ? paper : "#89d9d2") + rect(-30, 16, 60, 5, ink) +
        rect(-37, -8, 10, 36, paper) + rect(27, -8, 10, 36, paper) +
        text(0, 8, chosen ? "✓" : n + 1, ink, 27));
      tap("Seat " + (n + 1), x, 305, 74, 76, () => {
        s.look = n;
        if (chosen) pair.splice(pair.indexOf(n), 1);
        else if (n !== 1 && n !== 2) {
          if (pair.length && Math.abs(pair[0] - n) !== 1) {
            s.pair = [n];
            redraw();
            return say("Too far apart. Try here.",243);
          }
          pair.push(n);
        }
        redraw();
      });
    }
    svg(art);
    if (pair.length === 2) {
      button("Jón", 180, 388, 112, 66, win);
      button("Me", 300, 388, 112, 66, () => say("Jón’s first trip. His turn?",243), "navy");
    }
  };

  function patch(n, later) {
    if (!n) {
      const boat = path("M-27 0h50v4h-5v4h-38v-3h-4v-2h-3", ink) + rect(-25, 0, 46, 3, "#d04c39") +
        rect(-9, -10, 18, 10, paper) + rect(-11, -11, 22, 2, ink) + rect(-6, -8, 5, 5, "#538fa8") +
        rect(1, -8, 5, 5, "#538fa8") + rect(-4, -20, 1, 10, ink) + rect(-3, -20, 9, 4, "#db6645");
      return at(later ? 127 : 89, 34, boat) +
        at(later ? 50 : 12, 40, path("M0 8h14V6h10V5h10V3h9V1h11v3h-8v2h-8v2h-7v2H16v2H0", "#8fdfe8") +
          path("M12 7h13V5h11V3h6V0h14v2H44v3h-6v2H24v2H12M2 10h5v1H2M37 10h8v1h-8", paper));
    }
    if (n === 1) {
      if (!later) return path("M78 38V28h-3v-6h-5v-5h-5V9h4V6h9v3h4v9h3v-6h7V9h6v9h-4v4h-6v5h-4v11", "#d9f7eb") +
        path("M78 23h-2v-6h-6v-5h4v2h5v6h2v10h-3M87 16h5v3h-5M61 14h2v3h-2M99 6h4v3h-4M89 23h3v2h-3M83 6h3v3h-3", "#fffdf0");
      return path("M23 44h8v-3h8v-3h8v-3h11v-2h18v-1h11v-4h4v-3h5v7h4v3h9v3h6v3h13v4H23", ink) +
        path("M36 42h6v-3h7v-3h10v-2h16v2H60v2H49v2h-6v2H36", "#6b8b9d") +
        path("M17 44h25v2H17M75 45h35v1H75M120 42h12v2h-12", "#d9f7eb");
    }
    const rock = path("M77 47v-9h5v-5h4v-9h9v3h9v6h6v2h8v9h9v3", ink) +
      path("M83 40v-6h5v-8h6v4h6v4h-7v4h-6v2", "#6b7891");
    return rock + at(later ? 9 : 0, later ? 2 : 0,
      path("M40 47v-4h12v-5h10v-5h9v4h4v4h7v4h9v2", "#66d5d4") +
      path("M47 43h8v-4h6v-4h6v-3h6v-5h4v4h4v8h5v3h6v2H80v-4h-4v-4h-9v2h-5v4h-8v3h-7M76 23h4v3h-4M82 18h3v4h-3M64 27h2v2h-2", paper));
  }

  seaScenes.blows = function(ui) {
    const {state:s, svg, button, caption, say, redraw, win} = ui;
    const tap = (...args) => button(...args,"clear");
    const paired = s.paired ||= [false, false, false];
    const i = s.focus;
    const names = ["Wake", "Blow", "Wave"];
    const hints = ["A wake trails behind a boat.", "A whale blows out air.", "A wave hits the rock."];
    const all = paired.every(Boolean);
    function instruction() {
      return all ? (i === 1 ? "Pass the glasses to Jón." : "Find the whale for Jón.") : i == null ? "Tap a view to look closer." :
      paired[i] ? "Try another view." : s.later ? "What made the white patch?" : "Tap the big view to watch.";
    }
    caption("Binoculars", instruction());
    let art = rect(0, 0, 480, 480, ink) + rect(0, 100, 480, 220, "#29405a");
    for (let n = 0; n < 3; n++) {
      const x = 148 + n * 92;
      art += frame(x - 41, 111, 82, 66, n === i ? gold : paired[n] ? "#84d6be" : paper) +
        `<svg x="${x - 37}" y="115" width="74" height="58" viewBox="43 0 74 58" overflow="hidden">` +
        bay() + patch(n, false) + "</svg>";
      if (paired[n]) art += rect(x - 37, 150, 74, 23, teal) + text(x, 168, names[n], paper, 18);
      tap(["Left", "Middle", "Right"][n] + " view", x, 144, 82, 66, () => {
        s.focus = n;
        s.later = false;
        redraw();
      });
    }
    art += frame(76, 192, 328, 128, paper) + at(80, 196, bay() + (i == null ? "" : patch(i, s.later)), 2);
    if (i != null) {
      art += rect(80, 196, 86, 31, ink) + text(123, 218, s.later ? "Replay" : "Watch", paper);
      tap(s.later ? "Replay" : "Watch", 240, 256, 320, 120, () => {
        s.later = !s.later;
        redraw();
      });
    }
    svg(art);
    if (all && i === 1) button("Pass to Jón", 240, 382, 196, 66, win);
    else if (i != null && !paired[i] && s.later) {
      [2, 0, 1].forEach((n, j) => button(names[n], 136 + j * 104, 364, 98, 66, () => {
        if (n !== i) return say(hints[i],309);
        paired[n] = true;
        redraw();
        say(hints[i],309);
      }));
    }
  };

}
