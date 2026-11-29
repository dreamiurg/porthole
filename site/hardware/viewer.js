import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";
import { RoomEnvironment } from "three/addons/environments/RoomEnvironment.js";
import { GLTFLoader } from "three/addons/loaders/GLTFLoader.js";

async function showAssembly() {
  const stage = document.querySelector("#assembly");
  const poster = stage.querySelector("img");
  const panel = document.querySelector("#model-controls");
  const caption = document.querySelector("#still-caption");
  const range = document.querySelector("#spacing");
  const { scene: model } = await new GLTFLoader().loadAsync("../assets/puck-r9.glb");
  const pieces = [];
  model.traverse(node => {
    if (Array.isArray(node.userData.explode)) {
      pieces.push({node, origin: node.position.clone(), shift: new THREE.Vector3(...node.userData.explode)});
    }
  });
  if (!pieces.length) return;

  const renderer = new THREE.WebGLRenderer({antialias:true, alpha:true});
  renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
  const scene = new THREE.Scene();
  // Reflections make the brass inserts and steel fasteners readable when turned.
  const room = new RoomEnvironment();
  const reflections = new THREE.PMREMGenerator(renderer);
  scene.environment = reflections.fromScene(room, .04).texture;
  room.dispose(); reflections.dispose();
  scene.add(model, new THREE.HemisphereLight(0xffffff, 0xb4a293, .65));
  for (const [x,y,z,power] of [[2,4,3,1.6],[-3,1,-2,.7],[1,-3,1,.5]]) {
    const lamp = new THREE.DirectionalLight(0xffffff, power);
    lamp.position.set(x,y,z); scene.add(lamp);
  }
  const cam = new THREE.OrthographicCamera(-1,1,1,-1,.001,10);
  const direction = new THREE.Vector3(.522,.494,.696).normalize();
  cam.up.applyAxisAngle(direction,-Math.PI/3);
  const orbit = new OrbitControls(cam, renderer.domElement);
  orbit.enablePan = false;
  orbit.minZoom = .65;
  orbit.maxZoom = 5;
  const middle = new THREE.Vector3();
  const bounds = new THREE.Box3();
  const size = new THREE.Vector3();
  let radius;
  const render = () => renderer.render(scene,cam);
  function fit() {
    const w=stage.clientWidth,h=stage.clientHeight;
    if (!(w && h)) return;
    const aspect=w/h, height=radius/Math.min(aspect,1);
    cam.left=-height*aspect; cam.right=height*aspect; cam.top=height; cam.bottom=-height;
    cam.updateProjectionMatrix(); renderer.setSize(w,h,false); render();
  }
  function spacing() {
    const t=Number(range.value)/100;
    for (const {node,origin,shift} of pieces) node.position.copy(origin).addScaledVector(shift,t);
    bounds.setFromObject(model); bounds.getCenter(middle); bounds.getSize(size);
    // Keep the orbit direction when the stack expands and fit the entire assembly after a turn.
    if (radius) direction.subVectors(cam.position,orbit.target).normalize();
    radius=size.length()*.51;
    orbit.target.copy(middle); cam.position.copy(middle).addScaledVector(direction,.6);
    cam.lookAt(middle); orbit.update(); fit();
    range.setAttribute("aria-valuetext", t===0 ? "Assembled" : t===1 ? "Fully exploded" : range.value+"% exploded");
  }
  const canvas=renderer.domElement;
  canvas.tabIndex=0;
  canvas.setAttribute("role","img");
  canvas.setAttribute("aria-label","Rotatable Porthole assembly. Use arrow keys to turn and plus or minus to zoom.");
  canvas.addEventListener("keydown",event=>{
    if (["+","=","-"].includes(event.key)) {
      event.preventDefault();
      cam.zoom=THREE.MathUtils.clamp(cam.zoom*(event.key==="-" ? 1/1.18 : 1.18),orbit.minZoom,orbit.maxZoom);
      cam.updateProjectionMatrix(); render(); return;
    }
    const moves={ArrowLeft:[-.12,0],ArrowRight:[.12,0],ArrowUp:[0,-.12],ArrowDown:[0,.12]};
    const change=moves[event.key]; if (!change) return;
    event.preventDefault();
    const offset=cam.position.clone().sub(orbit.target);
    const align=new THREE.Quaternion().setFromUnitVectors(cam.up,new THREE.Vector3(0,1,0));
    const rotation=new THREE.Spherical().setFromVector3(offset.applyQuaternion(align));
    rotation.theta+=change[0]; rotation.phi+=change[1]; rotation.makeSafe();
    cam.position.copy(orbit.target).add(offset.setFromSpherical(rotation).applyQuaternion(align.invert())); orbit.update();
  });
  function ready(live) {
    poster.hidden=live; canvas.hidden=!live; panel.hidden=!live; caption.hidden=live;
  }
  spacing();
  orbit.addEventListener("change",render);
  range.addEventListener("input",spacing);
  stage.append(canvas);
  ready(true);
  new ResizeObserver(fit).observe(stage);
  canvas.addEventListener("webglcontextlost",event=>{event.preventDefault();ready(false);});
  canvas.addEventListener("webglcontextrestored",()=>{fit();ready(true);});
}
showAssembly().catch(()=>{ /* The figure and its caption remain available without WebGL or the model. */ });
