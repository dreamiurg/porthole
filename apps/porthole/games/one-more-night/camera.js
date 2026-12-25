// One half, from the notch to the tip. A narrow warm rim keeps the fluke legible in dark water.
const flukeHalf = [
  "                       +++++++++++",
  "                 ++++++oobbdddddbb+++",
  "             ++++ooobbbbbddddddddddbo+",
  "          +++ooobbdddbbbbbbdddddbbbbd+",
  "        ++oobbbbbdddddddbbbbbbbbbbdd+",
  "      ++obbbbdddbbbbbddddbbbbbbbddd+",
  "     +obbbdddbbbboobbbbbbbbbbbdddd+",
  "   ++bbbddbbbbbbbbbbbbbbbbbbbdddd+",
  "  +obbbddbbbbbbbbbbbbbbbbbddddd++",
  " +obbbdbbbbbbbbbbbbbbbbbbddddd++",
  "+obbbdbbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbbbddddd++",
  "dbbbdbbbbbbbbbbbbbbbddddd++",
  "dbbdbbbbbbbbbbbbbddddd+++",
  "dbbdbbbbbbbddddd+++",
  "dbdbbbbbbddddd++",
  "dbdbbbbbddd+++",
  "ddbbbbbdd++",
  "ddbbbbdd+",
  "dbbbbdd+",
  "dbbbdd+",
  "dbbbdd+",
  "dbbdd+",
  "dbbdd+",
  "dbbbdd+",
  "dbbbdd+",
  "dbbbbdd+",
  "dbbbbbdd+",
];

const flukeMarks = {
  star: [
    "      #", "      #", "     ###", "     ###", "#############",
    "  #########", "   #######", "   #######", "   ### ###",
    "  ###   ###", "  #       #",
  ],
  moon: [
    "    #####", "  #####", " ####", " ####", "####", "####",
    "####", " ####      #", "  #########", "   #######", "     ###",
  ],
  spots: [
    "      ###", "     #####", "    #######", "    #######", "     #####", "      ###",
    "  ###", " #####", " #####", "  ###",
  ],
};

function paintFluke(context, mark, lift) {
  const ink = { d: "#0b1236", b: "#1b2a59", o: "#42588a", "+": "#ffddad", "#": "#fff8d8" };
  function paint(rows, left, top, direction) {
    rows.forEach((row, y) => {
      for (let x = 0; x < row.length; x++) {
        if (row[x] === " ") continue;
        context.fillStyle = ink[row[x]];
        context.fillRect(left + direction * x, top + y, 1, 1);
      }
    });
  }
  paint(flukeHalf, 39, 8 - lift, -1);
  paint(flukeHalf, 40, 7 - lift, 1);
  paint(flukeMarks[mark], mark === "star" ? 51 : 53, 11 - lift, 1);
}

function paintFoam(context, frame) {
  const colors = ["#76befb", "#bdf6ff", "#ffede0", "#fffad9"];
  context.fillStyle = "#174f94";
  context.fillRect(9, 39, 62, 4);
  context.fillStyle = "#6aa7dd";
  context.fillRect(11, 39, 57, 2);
  context.fillRect(22 + frame, 44, 32, 1);
  for (let i = 0; i < 52; i++) {
    const x = (i * 17 + 5) % 61;
    const ripple = (i * 7 + frame) % 9;
    context.fillStyle = colors[(i + frame) % colors.length];
    context.fillRect(7 + x, 37 + ripple % 6, 2 + i % 5, 1);
    const drop = (i * 11 + frame * 5) % 13;
    const side = i % 2 === 0 ? 1 : -1;
    context.fillRect(39 + side * (10 + x % 23), 25 + drop, 1, 1 + i % 3);
    context.fillRect(39 + side * (5 + x % 26), 34 + ripple % 5, 1, 2);
  }
}

// A CSS flipbook stops with its screen. The camera never depends on a frame or a timer.
function whaleStrip(mark) {
  const canvas = document.createElement("canvas");
  canvas.width = 4 * 80;
  canvas.height = 48;
  const context = canvas.getContext("2d");
  for (const [frame, lift] of [0, 2, 3, 2].entries()) {
    paintFluke(context, mark, lift);
    paintFoam(context, frame);
    context.translate(80, 0);
  }
  return canvas;
}

const whaleStyles = `
.whale-camera { position:absolute; inset:0; }
.whale-camera button {
  all:unset; box-sizing:border-box; position:absolute;
  transform:translate(-50%,-50%); touch-action:manipulation;
}
.whale-camera :focus-visible { outline:1cqw solid #ffdd50; outline-offset:.7cqw; }
.whale-camera .fluke { width:29%; height:17.4%; overflow:hidden; }
.whale-camera canvas { display:block; width:400%; max-width:none; height:100%; image-rendering:pixelated; }
@media (prefers-reduced-motion:no-preference) {
  .whale-camera canvas { animation:whale-bob 1.4s steps(4) infinite; }
}
@keyframes whale-bob { to { transform:translateX(-100%); } }
.whale-camera .fluke[aria-pressed=true]::after, .whale-camera .finder::after {
  content:""; position:absolute; inset:0; border:.83cqw solid #fff5d8;
  mask:linear-gradient(black 0 0) top left,linear-gradient(black 0 0) top right,
    linear-gradient(black 0 0) bottom left,linear-gradient(black 0 0) bottom right;
  mask-size:12% 22%; mask-repeat:no-repeat;
}
.whale-camera .finder {
  position:absolute; left:50%; top:55.5%; transform:translate(-50%,-50%); width:44%; height:26.4%; overflow:hidden;
}
.whale-camera .shutter {
  left:50%; top:86%; width:16%; height:16%; border-radius:50%; background:#ec2025;
  border:1.2cqw solid #fff1c5; box-shadow:0 .9cqw #391c2b, inset 0 -.8cqw #b91c28;
}
.whale-camera .shutter:active { transform:translate(-50%,-45%); box-shadow:none; }
.whale-camera .light {
  position:absolute; inset:0; background:#112951b3;
}
.whale-camera .hours {
  position:absolute; top:10%; left:31%; width:38%; height:15%;
  display:flex; align-items:center; justify-content:center;
}
/* The invisible thumb matches the drawn one, so the sun stays under the finger. */
.whale-camera .hours input { appearance:none; position:absolute; top:0; left:.25cqw; margin:0; width:calc(100% - .5cqw); height:100%; opacity:0; }
.whale-camera .hours input::-webkit-slider-thumb { appearance:none; width:48px; height:72px; }
.whale-camera .hours input::-moz-range-thumb { width:48px; height:72px; border:0; }
.whale-camera .track {
  box-sizing:border-box; width:100%; height:68%; border:.8cqw solid #fff2ce; box-shadow:0 .7cqw #231935;
  border-radius:8cqw; background:linear-gradient(to right,#2366a4,#c35164,#ff932d);
  display:flex; align-items:center; padding:0 1cqw; justify-content:space-between;
}
.whale-camera .track::before { content:""; width:6.4cqw; height:6.4cqw; border-radius:50%; background:#abb9de; }
.whale-camera .track::after {
  content:""; width:6.4cqw; height:3.2cqw; border-radius:4cqw 4cqw 0 0;
  margin-top:2.4cqw; background:#fff2ac; border-bottom:.7cqw solid #552041;
}
.whale-camera .thumb {
  position:absolute; width:10cqw; height:10cqw; border-radius:50%;
  background:#ffe068; box-shadow:0 0 0 .85cqw #1b223d, inset 0 0 0 1cqw #fff5d8;
}
.whale-camera .hours:focus-within .thumb { outline:.8cqw solid #ffe953; outline-offset:1cqw; }
`;

function balconyView(scene) {
  scene.insertAdjacentHTML("beforeend", `
    <div class="light"></div>
    <div class="finder" role="img"></div>
    <label class="hours">
      <span class="track"></span>
      <span class="thumb"></span>
      <input type="range" min="0" max="2" step="any" value="0" aria-label="Slide the yellow button to sunrise">
    </label>`);
  const hours = scene.querySelector("input");
  const finder = scene.querySelector(".finder");
  const thumb = scene.querySelector(".thumb");
  const whale = whaleStrip("star");
  finder.append(whale);
  hours.oninput = () => {
    const time = Math.round(hours.valueAsNumber);
    hours.setAttribute("aria-valuetext", ["Dim", "First light", "Sunrise"][time]);
    scene.querySelector(".light").style.opacity = [1, 0.45, 0][time];
    thumb.style.left = `calc(${hours.valueAsNumber * 36}% + .25cqw)`;
    thumb.style.background = ["#ffe068", "#ffc047", "#ff8e38"][time];
    whale.style.visibility = time === 2 ? "visible" : "hidden";
    finder.setAttribute("aria-label", time === 2 ? "Tail with a white star" : "Open water");
  };
  function settle(time) {
    hours.value = time;
    hours.dispatchEvent(new Event("input", {bubbles:true}));
  }
  hours.onchange = () => settle(Math.round(hours.valueAsNumber));
  hours.onkeydown = e => {
    const step = {ArrowRight:1, ArrowUp:1, ArrowLeft:-1, ArrowDown:-1}[e.key];
    if (!step) return;
    e.preventDefault();
    settle(Math.round(hours.valueAsNumber) + step);
  };
  hours.oninput();
  return () => Math.round(hours.valueAsNumber) === 2 ? "star" : "water";
}

function boatView(scene) {
  let target = "spots";
  const marks = ["star", "spots", "moon"];
  marks.forEach((mark, i) => {
    const button = document.createElement("button");
    button.type = "button";
    button.className = "fluke";
    button.style.left = `${20 + i * 30}%`;
    button.style.top = i === 1 ? "62%" : "51%";
    button.setAttribute("aria-label", `Focus on tail with white ${mark}`);
    button.setAttribute("aria-pressed", mark === target);
    const whale = whaleStrip(mark);
    whale.style.animationDelay = `-${i * 0.45}s`;
    button.append(whale);
    button.onclick = () => {
      scene.querySelector("[aria-pressed=true]").setAttribute("aria-pressed", "false");
      button.setAttribute("aria-pressed", "true");
      target = mark;
    };
    scene.append(button);
  });
  return () => target;
}

function drawCamera(root, route, onShot) {
  const scene = document.createElement("div");
  scene.className = "whale-camera";
  scene.innerHTML = `<style>${whaleStyles}</style>`;
  const subject = route === "boat" ? boatView(scene) : balconyView(scene);
  const shutter = document.createElement("button");
  shutter.type = "button";
  shutter.className = "shutter";
  shutter.setAttribute("aria-label", "Take a photo");
  shutter.onclick = () => {
    const mark = subject();
    if (mark === "star") return onShot(true);
    const hint = {
      water: "Slide the yellow button to the right.",
      spots: "Two spots! Find the star.",
      moon: "A moon! Find the star.",
    };
    onShot(false, hint[mark]);
  };
  scene.append(shutter);
  root.append(scene);
}
