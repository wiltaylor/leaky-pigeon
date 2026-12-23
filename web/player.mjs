import {Console} from "./console.mjs?v=2";

const get = id => document.getElementById(id);
const screen = get("screen"), player = get("player"), pad = get("dpad");
const psx = new Console(screen);
const startup = get("loading");
const keys = {
  ArrowUp:16, KeyW:16, ArrowDown:32, KeyS:32, ArrowLeft:64, KeyA:64,
  ArrowRight:128, KeyD:128, Space:1, KeyX:1, KeyC:256, KeyZ:256,
  Enter:8, NumpadEnter:8, ShiftRight:4, Backspace:4
};
const fingers = new Map(), heldKeys = new Map(), impulses = new Map();
const lights = [...document.querySelectorAll("[data-mask],kbd")];
document.querySelectorAll("kbd").forEach((k,i) => {
  k.dataset.mask=[64,16,32,128,1,256,8][i];
});
let lastPad=0, lastController=0;
function clear() {
  heldKeys.clear();
  fingers.clear();
  impulses.clear();
  illuminate(0);
}
function illuminate(value) {
  if (value===lastPad) return;
  lastPad = value;
  for (const light of lights) light.classList.toggle("pressed",!!(value & Number(light.dataset.mask)));
}
function press(mask) {
  psx.sound();
  // Do not lose taps that start and finish between display frames.
  if (mask) impulses.set(mask,3);
}
let gamepadsAvailable = !!navigator.getGamepads;
function controller() {
  if (!gamepadsAvailable) return 0;
  let gp;
  try { gp = Array.from(navigator.getGamepads()).find(g => g?.connected); }
  catch { gamepadsAvailable=false; return 0; } // Host disallows gamepads.
  if (!gp) return 0;
  let bits=0;
  const codes = [1,256,2,512,1024,2048,4096,8192,4,8,16384,32768,16,32,64,128];
  for (let i=0;i<codes.length;i++) if (gp.buttons[i]?.pressed) bits|=codes[i];
  if (gp.axes[0]<-.35) bits|=64;
  if (gp.axes[0]>.35) bits|=128;
  if (gp.axes[1]<-.35) bits|=16;
  if (gp.axes[1]>.35) bits|=32;
  return bits;
}
function poll() {
  let bits = controller();
  if (bits && !lastController) psx.sound();
  lastController=bits;
  for (const mask of heldKeys.values()) bits|=mask;
  for (const mask of fingers.values()) bits|=mask;
  for (const [mask,n] of impulses) {
    bits|=mask;
    if (n<=1) impulses.delete(mask);
    else impulses.set(mask,n-1);
  }
  illuminate(bits);
  return bits;
}
function paused() {
  clear();
  psx.suspend(document.hidden || !!document.querySelector("dialog[open]"));
}
document.addEventListener("visibilitychange",paused);
window.addEventListener("blur",clear);
window.addEventListener("pagehide",()=>psx.suspend(true));
window.addEventListener("pageshow",paused);
function openDialog(id, e) {
  // A pointer click on a utility should not take Enter/Space from the pad
  // when the dialog closes. Keyboard navigation keeps normal focus behavior.
  if (e?.detail) e.currentTarget.blur();
  get(id).showModal();
  paused();
}
for (const dialog of document.querySelectorAll("dialog")) {
  dialog.addEventListener("close",paused);
  dialog.addEventListener("click",e => {
    if (e.target===dialog || e.target.closest(".close")) dialog.close();
  });
}
get("controls").onclick = e => openDialog("help",e);
get("reset").onclick = e => openDialog("confirm",e);
get("reboot").onclick = () => {
  psx.restart();
  get("confirm").close();
  screen.focus({preventScroll:true});
};
get("retry").onclick = () => location.reload();
function icon(id, href, label) {
  const btn=get(id);
  btn.querySelector("use").setAttribute("href","#"+href);
  btn.title=label;
  btn.setAttribute("aria-label",label);
}
function mute(value) {
  psx.mute(value);
  icon("volume",value?"silent":"sound",value?"Unmute (M)":"Mute (M)");
  try { localStorage.setItem("pigeon.mute",value?"1":"0"); } catch {}
}
try { if (localStorage.getItem("pigeon.mute")==="1") mute(true); } catch {}
get("volume").onclick=()=>mute(!psx.muted);

let hideTools;
function showTools() {
  if (!player.classList.contains("full")) return;
  player.classList.add("show-tools");
  clearTimeout(hideTools);
  hideTools=setTimeout(()=>player.classList.remove("show-tools"),1600);
}
player.addEventListener("pointermove",showTools);
function fill(on) {
  player.classList.toggle("full",on);
  document.documentElement.style.overflow=on?"hidden":"";
  showTools();
}
async function fullscreen() {
  if (document.fullscreenElement) await document.exitFullscreen();
  else if (player.classList.contains("full")) fill(false);
  else {
    fill(true);
    try { await player.requestFullscreen?.(); } catch { /* CSS fallback */ }
  }
}
document.addEventListener("fullscreenchange",()=>fill(!!document.fullscreenElement));
get("fullscreen").onclick=get("exit").onclick=fullscreen;

window.addEventListener("keydown",e=>{
  if (e.ctrlKey || e.altKey || e.metaKey || document.querySelector("dialog[open]")) return;
  if (e.target.closest?.("button,a") && (e.code==="Enter" || e.code==="Space")) return;
  const mask=keys[e.code];
  if (mask) {
    e.preventDefault();
    if (!e.repeat) {
      heldKeys.set(e.code,mask);
      press(mask);
    }
    return;
  }
  if (e.repeat) return;
  if (e.code==="KeyM") mute(!psx.muted);
  if (e.code==="KeyF") fullscreen();
  if (e.code==="KeyH") openDialog("help");
  if (e.code==="Escape" && !document.fullscreenElement) fill(false);
});
window.addEventListener("keyup",e=>heldKeys.delete(e.code));
screen.addEventListener("click",()=>press(8));
for (const node of document.querySelectorAll("nav button, a[download],.touch button"))
  node.addEventListener("click",e=>{ if (e.detail) node.blur(); });

function dpad(e) {
  const b=pad.getBoundingClientRect();
  const x=(e.clientX-b.left)/b.width-.5, y=(e.clientY-b.top)/b.height-.5;
  let mask=0;
  if (Math.abs(x)>.11 && Math.abs(x)>.44*Math.abs(y)) mask|=x>0?128:64;
  if (Math.abs(y)>.11 && Math.abs(y)>.44*Math.abs(x)) mask|=y>0?32:16;
  return mask;
}
for (const node of [pad,...document.querySelectorAll(".touch button")]) {
  const getMask = node===pad?dpad:()=>Number(node.dataset.mask);
  node.addEventListener("pointerdown",e=>{
    e.preventDefault();
    node.setPointerCapture(e.pointerId);
    const mask=getMask(e);
    press(mask);
    fingers.set(e.pointerId,mask);
  });
  node.addEventListener("pointermove",e=>{
    if (node===pad && fingers.has(e.pointerId)) fingers.set(e.pointerId,dpad(e));
  });
  for (const event of ["pointerup","pointercancel","lostpointercapture"])
    node.addEventListener(event,e=>fingers.delete(e.pointerId));
  node.addEventListener("contextmenu",e=>e.preventDefault());
  if (node!==pad) node.addEventListener("click",e=>{ if (!e.detail) press(getMask(e)); });
}

function failed(err) {
  console.error(err);
  startup.hidden=false;
  player.classList.remove("ready");
  get("message").textContent="Couldn’t start the PSX emulator. Reload or download the ISO.";
  get("retry").hidden=false;
  psx.suspend(true);
}
function run() {
  try {
    const wait=psx.update(performance.now(),poll);
    setTimeout(run,wait);
  } catch (err) { failed(err); }
}
if (window.embedded) {
  get("disc-link").href=get("download").href=URL.createObjectURL(new Blob([window.embedded.disc],{type:"application/octet-stream"}));
}
psx.boot().then(()=>{
  startup.hidden=true;
  player.classList.add("ready");
  run();
}).catch(failed);
