import f0 from './f.png'; import b0 from './b.png'; import g0 from './board.glb'; import c0 from './case.glb'; const FILES = {'f.png': f0, 'b.png': b0, 'board.glb': g0, 'case.glb': c0};
// Assembled board: board model from KiCad, skins from the Gerber files, modules drawn here.
// Millimetres. X right, Y towards the back of the case (lid frame, board centred), Z up.
import * as THREE from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { RoomEnvironment } from 'three/addons/environments/RoomEnvironment.js';

// Texts are in French in the code; EN translates them for every other browser
const FR = /^fr/i.test(navigator.language || ''), EN = {"Chargeur USB-C": "USB-C charger", "Élévateur 5 V": "5 V step-up", "Écran OLED": "OLED screen", "Molette EC11": "EC11 knob", "LED d’état": "State LED", "ESP32-S3 + caméra": "ESP32-S3 + camera", "Batterie": "Battery", "Coupure (Q1)": "Power switch (Q1)", "USB / batterie (Q4)": "USB / battery (Q4)", "Éclairage (Q3)": "Light (Q3)", "Ruban LED": "LED strip", "Buzzer": "Buzzer"};
const $ = id => document.getElementById(id), box = $('v');
const scene = new THREE.Scene();
const cam = new THREE.PerspectiveCamera(32, 1, 1, 6000); cam.up.set(0, 0, 1);
const gl = new THREE.WebGLRenderer({ antialias: true, alpha: true, preserveDrawingBuffer: true });
gl.setPixelRatio(Math.min(devicePixelRatio, 2)); gl.toneMapping = THREE.ACESFilmicToneMapping;
gl.shadowMap.enabled = true; gl.shadowMap.type = THREE.PCFSoftShadowMap;
box.prepend(gl.domElement);
scene.environment = new THREE.PMREMGenerator(gl).fromScene(new RoomEnvironment(), 0.04).texture;
const sun = new THREE.DirectionalLight(0xffffff, 1.6); sun.position.set(-70, -60, 160); sun.castShadow = true;
Object.assign(sun.shadow.camera, { left: -150, right: 150, top: 150, bottom: -150, near: 10, far: 400 });
sun.shadow.mapSize.set(2048, 2048); sun.shadow.bias = -0.0006; scene.add(sun);
const ctl = new OrbitControls(cam, gl.domElement); ctl.enableDamping = true; ctl.minDistance = 60; ctl.maxDistance = 600;

const LX = 74, LY = 72;                                 // centre of the board in the lid frame
const mat = (color, metalness = 0, roughness = 0.55, o = {}) => new THREE.MeshStandardMaterial({ color, metalness, roughness, ...o });
const M = { black: mat(0x17181a), steel: mat(0xc9ccd0, 1, 0.3), gold: mat(0xe0b64a, 1, 0.35), blue: mat(0x0b357c, 0, .7, { envMapIntensity: .5 }), dark: mat(0x15171b, 0, 0.7),
  white: mat(0xf1f1ee), tan: mat(0xc59a62), grey: mat(0x6d7378), ferrite: mat(0x3a3d41, 0.2, 0.6), trim: mat(0x1e62c9), lens: mat(0x05060c, 0.3, 0.05),
  red: mat(0xc61f1f), wblack: mat(0x1b1b1b), cell: mat(0x9aa3aa, 0.35, 0.6, { envMapIntensity: .6 }), green: mat(0x2fae4a) };
let cell, leads, closed = false;
const parts = [], group = (lift, label, at) => { const g = new THREE.Group(); scene.add(g); parts.push({ g, lift, label, at }); return g; };
const add = (g, geo, m, x, y, z) => { const s = new THREE.Mesh(geo, m); s.position.set(x, y, z); s.castShadow = s.receiveShadow = true; g.add(s); return s; };
// box from its lower corner, lid frame
const B = (g, m, x, y, z, w, d, h) => add(g, new THREE.BoxGeometry(w, d, h), m, x + w / 2 - LX, y + d / 2 - LY, z + h / 2);
const C = (g, m, x, y, z, r, h, r2 = r, n = 40) => { const s = add(g, new THREE.CylinderGeometry(r2, r, h, n), m, x - LX, y - LY, z + h / 2); s.rotation.x = Math.PI / 2; return s; };
const wire = (g, m, r, ...p) => add(g, new THREE.TubeGeometry(new THREE.CatmullRomCurve3(p.map(q => new THREE.Vector3(q[0] - LX, q[1] - LY, q[2]))), 40, r, 10), m, 0, 0, 0);
const usb = (g, x, y, z, d = 7.3) => {                    // USB-C shell, opening towards +Y
  const s = new THREE.Shape(), w = 4.45, h = 1.6, r = 1.5;
  s.moveTo(-w + r, -h); s.lineTo(w - r, -h); s.absarc(w - r, -h + r, r, -Math.PI / 2, 0); s.lineTo(w, h - r); s.absarc(w - r, h - r, r, 0, Math.PI / 2);
  s.lineTo(-w + r, h); s.absarc(-w + r, h - r, r, Math.PI / 2, Math.PI); s.lineTo(-w, -h + r); s.absarc(-w + r, -h + r, r, Math.PI, 1.5 * Math.PI);
  const e = add(g, new THREE.ExtrudeGeometry(s, { depth: d, bevelEnabled: false }), M.steel, x - LX, y - LY, z + h); e.rotation.x = Math.PI / 2;
  B(g, M.black, x - 3.9, y - 0.15, z + 0.55, 7.8, 0.3, 2.1); B(g, M.grey, x - 3, y - 0.1, z + 1.3, 6, 0.35, 0.6);
};
const text = (w, h, draw) => { const c = document.createElement('canvas'); c.width = w; c.height = h; draw(c.getContext('2d'), w, h);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; return t; };
const face = (g, tex, x, y, z, w, d, glow, down) => { const s = new THREE.Mesh(new THREE.PlaneGeometry(w, d),
  glow ? new THREE.MeshBasicMaterial({ map: tex, toneMapped: false }) : new THREE.MeshStandardMaterial({ map: tex, transparent: true, roughness: 0.6 }));
  s.position.set(x - LX, y - LY, z); if (down) s.rotation.y = Math.PI; g.add(s); return s; };
const label = (s, col = '#fff') => text(512, 128, (c, w, h) => { c.fillStyle = col; c.font = '600 54px sans-serif'; c.textAlign = 'center'; c.textBaseline = 'middle'; c.fillText(s, w / 2, h / 2); });
const T = 1.6;                                           // top of the board

// a pin of a cut strip: black base under the module, pin through both boards
const pin = (g, x, y, z) => { B(g, M.black, x - 1.25, y - 1.25, T, 2.5, 2.5, z - T); B(g, M.gold, x - .32, y - .32, -1.6, .64, .64, z + 4); C(g, M.steel, x, y, z + 1.2, 1, .8, .45); };
{ // charger module TP4056, 17.5 x 28, soldered on 6 pins (drawn from a photo of it)
  const g = group(24, 'Chargeur USB-C', [36.75, 106, 7]), z = T + 2.54, x = 36.75, y = 107.4, t = z + 1.2;
  B(g, M.blue, x - 8.75, y - 14, z, 17.5, 28, 1.2); usb(g, x, 123, t);
  for (const [dx, dy] of [[-7.05, 12.35], [7.05, 12.35], [-7.05, -10.8], [-3.5, -10.8], [3.7, -10.8], [7, -10.8]]) { B(g, M.gold, x + dx - 1.2, y + dy - 1.3, t - .02, 2.4, 2.6, .06); pin(g, x + dx, y + dy, z); }
  B(g, M.black, x - 2, y - .7, t, 4, 5, 1.5); for (const sx of [-2.9, 2.1]) for (let k = 0; k < 4; k++) B(g, M.steel, x + sx, y - .2 + 1.27 * k, t, .9, .45, .5);
  B(g, M.black, x - 4, y - 8, t, 4.5, 3, 1); B(g, M.black, x + 3.6, y - 7.8, t, 1.7, 2.9, 1); B(g, M.tan, x + 1, y - 2.8, t, 1.8, 1.3, .9);
  B(g, M.red, x + 6.6, y + 4.3, t, .9, 1.7, .7); B(g, mat(0x2a7bff), x + 6.6, y + .2, t, .9, 1.7, .7);
}
{ // step-up module MT3608, 17.5 x 30, soldered on 4 pins (drawn from a photo of it)
  const g = group(24, 'Élévateur 5 V', [76.3, 68, 9]), z = T + 2.54, x = 76.3, y = 72, t = z + 1.2;
  B(g, M.blue, x - 8.75, y - 15, z, 17.5, 30, 1.2);
  for (const sx of [-7.2, 7.2]) for (const sy of [-13.2, 13.2]) { B(g, M.gold, x + sx - 1.3, y + sy - 1.6, t - .02, 2.6, 3.2, .06); pin(g, x + sx, y + sy, z); }
  const u = new THREE.Group(); u.rotation.z = Math.PI; u.position.set(2 * (x - LX), 2 * (y - LY), 0); g.add(u); usb(u, x, y + 17, t);
  C(g, M.ferrite, x + 3.9, y - 3.2, t, 4, 4.2, 3.9, 8); face(g, label('220', '#ddd'), x + 3.9, y - 3.2, t + 4.23, 5, 1.4);
  B(g, M.trim, x - 9.9, y + 1.2, t, 10.2, 10, 4.9); const s = C(g, M.gold, x - 10.6, y + 9.4, t + 1.6, 1.1, 1.7); s.rotation.z = Math.PI / 2;
  B(g, M.black, x + 3.3, y + 2, t, 2.6, 5, 2.2); B(g, M.black, x - 5.4, y - 3.9, t, 2.7, 1.5, 1.1); B(g, M.tan, x - 6, y - 7.6, t, 3.4, 1.7, 1.3); B(g, M.tan, x - 1.4, y + 12, t, 3.4, 1.7, 1.3);
}
{ // screen 0.96 in on its socket: its board 24.7 x 27, pins at the back
  const g = group(34, 'Écran OLED', [37.15, 33, 17]), z = T + 8.5 + 2.5;
  B(g, M.black, 32.07, 43.55, z - 2.5, 10.2, 2.5, 2.5); B(g, mat(0x0b2c66, 0, .7, { envMapIntensity: .5 }), 24.8, 19.5, z, 24.7, 27, 1.2);
  for (let k = 0; k < 4; k++) { B(g, M.gold, 33.02 + 2.54 * k, 44.48, z - 8, .64, .64, 10.4); C(g, M.steel, 33.34 + 2.54 * k, 44.8, z + 1.2, .9, .7, .4); }
  B(g, M.lens, 25, 24, z + 1.2, 24.3, 17, 1.5);
  face(g, text(1024, 512, (c, w, h) => { c.fillStyle = '#05070a'; c.fillRect(0, 0, w, h); c.fillStyle = '#9fd8ff'; c.font = '600 92px monospace'; c.fillText('Menu', 40, 100);
    c.strokeStyle = '#9fd8ff'; c.lineWidth = 8; c.strokeRect(820, 34, 130, 66); c.fillRect(952, 52, 14, 30); c.fillRect(834, 48, 78, 38);
    c.fillRect(20, 150, w - 40, 110); c.fillStyle = '#05070a'; c.fillText('> Mesurer', 40, 236); c.fillStyle = '#9fd8ff'; c.fillText('  Configurer', 40, 352); c.fillText('  Éteindre', 40, 466); }), 37.15, 33.2, z + 2.73, 21.7, 10.9, true);
  for (const x of [27.15, 47.15]) for (const y of [22, 44]) { const r = add(g, new THREE.TorusGeometry(1.35, .25, 8, 24), M.gold, x - LX, y - LY, z + 1.2); r.castShadow = false; }
}
{ // knob EC11, shaft centre (103.25, 33)
  const g = group(30, 'Molette EC11', [103.25, 33, 30]), x = 103.25, y = 33;
  B(g, M.ferrite, x - 5.9, y - 6.2, T, 11.8, 12.4, 1.2); B(g, M.steel, x - 6.1, y - 6, T + 1.2, 12.2, 12, 5.3); C(g, M.steel, x, y, T + 6.5, 3.45, 7); C(g, M.steel, x, y, T + 13.5, 3, 7);
  C(g, M.black, x, y, T + 15, 8, 2, 7.6, 60); C(g, M.dark, x, y, T + 17, 7.4, 13, 6.9, 24); C(g, M.steel, x, y, T + 30, 6.2, .5, 6, 60); B(g, M.white, x - .35, y + 2.5, T + 30.3, .7, 3.4, .35);
}
{ // state LED PL9823, 5 mm
  const g = group(16, 'LED d’état', [69.7, 33, 11]), m = mat(0xf4fff6, 0, .15, { transparent: true, opacity: .8, emissive: 0x22d05a, emissiveIntensity: .7 });
  C(g, m, 69.7, 33, T + 2, 2.9, 1); C(g, m, 69.7, 33, T + 3, 2.5, 4.4); const s = add(g, new THREE.SphereGeometry(2.5, 32, 16, 0, 7, 0, Math.PI / 2), m, 69.7 - LX, 33 - LY, T + 7.4); s.rotation.x = Math.PI / 2;
  for (let k = 0; k < 4; k++) C(g, M.steel, 66.46 + 2.16 * k, 33, T - 3, .25, 5.4);
}
{ // camera board Freenove ESP32-S3, camera down, plugged in the sockets under the board
  const g = group(-38, 'ESP32-S3 + caméra', [76.3, 62, -20]), z = -8.5 - 2.54 - 1.6, x0 = 76.3 - 14.07, y0 = 49.85;
  B(g, M.dark, x0, y0, z, 28.15, 50.9, 1.6);
  for (const x of [63.6, 89]) { B(g, M.black, x - 1.25, y0 + .05, z + 1.6, 2.5, 50.8, 2.54); for (let k = 0; k < 20; k++) { const y = y0 + 1.32 + 2.54 * k; B(g, M.gold, x - .32, y - .32, z - 1.2, .64, .64, 9.5); C(g, M.steel, x, y, z - .7, .9, .7); } }
  B(g, M.dark, 67.3, y0 - 6.7, z - .9, 18, 25.5, .8); B(g, M.steel, 68.4, y0 + .3, z - 3.2, 15.8, 17.6, 2.4);         // module and its shield
  for (let k = 0; k < 6; k++) B(g, M.gold, 69 + 2.5 * k, y0 - 5.6, z - .95, 1.2, 3.8, .06);
  B(g, M.black, 72.25, y0 + 7.8, z - 5.7, 8.1, 8.1, 2.5); C(g, M.black, 76.3, y0 + 11.85, z - 9.2, 3.8, 3.5); C(g, M.lens, 76.3, y0 + 11.85, z - 9.4, 2.2, .4); // camera on the shield
  B(g, mat(0xc98a2b), 73, y0 + 15.9, z - 3.5, 6.6, 9, .2); B(g, M.white, 69.5, y0 + 24.5, z - 2, 13.6, 4, 2);
  const u = new THREE.Group(); u.scale.z = -1; u.position.z = z; g.add(u); usb(u, 70.65, 102, 0); usb(u, 81.95, 102, 0);
  B(g, M.black, 73.5, y0 + 33, z - .9, 5, 5, .9); for (const x of [66.5, 82.5]) { B(g, M.steel, x, y0 + 36, z - 1.6, 3.6, 3, 1.6); C(g, M.white, x + 1.8, y0 + 37.5, z - 2.1, .8, .5); }
  B(g, M.steel, 69, y0 + 1.5, z + 1.6, 14.6, 15, 1.8);                                              // memory card slot, towards the board
  B(g, M.black, 68.5, y0 + 37, z + 1.6, 3.5, 6.5, 1.6); B(g, M.tan, 75, y0 + 37, z + 1.6, 3, 5.5, 1.8);
  face(g, label('FREENOVE'), 76.3, y0 + 30, z + 1.63, 16, 4); face(g, label('ESP32-S3-WROOM', '#555'), 76.3, y0 + 4, z - 3.23, 14, 3.5, false, true);
}
{ // the cell, beside the board (in the case it lies under it, in its tray)
  const g = group(0, 'Batterie', [0, 60, 8]), s = new THREE.Shape(), w = 36, d = 54, r = 2; s.moveTo(r, 0); s.lineTo(w - r, 0); s.quadraticCurveTo(w, 0, w, r); s.lineTo(w, d - r); s.quadraticCurveTo(w, d, w - r, d); s.lineTo(r, d); s.quadraticCurveTo(0, d, 0, d - r); s.lineTo(0, r); s.quadraticCurveTo(0, 0, r, 0);
  add(g, new THREE.ExtrudeGeometry(s, { depth: 7, bevelSize: 1, bevelThickness: 1.4, bevelSegments: 4 }), M.cell, -24 - LX, 30 - LY, -7); B(g, mat(0xd8a51f), -20, 83.5, -6, 28, 2.5, 6);
  face(g, text(1024, 512, (c, w, h) => { c.fillStyle = '#222'; c.textAlign = 'center'; c.font = '600 110px sans-serif'; c.fillText('LiPo 3,7 V', w / 2, 220); c.font = '80px sans-serif'; c.fillText('2000 mAh', w / 2, 340); }), -6, 57, 1.5, 30, 15);
  cell = g; const w2 = leads = new THREE.Group(); scene.add(w2); B(w2, M.white, 21.6, 51.2, T + .5, 7, 5.8 + 1, 3.9);
  for (const [m, y] of [[M.red, 56.5], [M.wblack, 54.5]]) wire(w2, m, .6, [2 + (y - 54.5), 85.5, -3], [4 + (y - 54.5), 90, -2], [15, 84 + y - 54.5, 3], [15.5, 66 + y - 54.5, 5], [17.5, y + .8, 4], [22.5, y, T + 2.2]);
}
const model = bytes => new Promise((ok, no) => load.parse(bytes.slice().buffer, '', ok, no));
const load = new GLTFLoader(), tl = new THREE.TextureLoader();
const skin = async (f, z, down) => { const t = await tl.loadAsync(FILES[f]); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 16;
  if (down) { t.wrapS = THREE.RepeatWrapping; t.repeat.x = -1; }
  const s = new THREE.Mesh(new THREE.PlaneGeometry(100, 100), new THREE.MeshStandardMaterial({ map: t, alphaTest: .5, roughness: .8, metalness: 0, envMapIntensity: .55 }));
  s.position.z = z; if (down) s.rotation.y = Math.PI; s.receiveShadow = true; scene.add(s); };
await Promise.all([skin('f.png', T + .03), skin('b.png', -.03, true), model(FILES['board.glb']).then(({ scene: b }) => {
  b.scale.setScalar(1000); b.position.set(-LX, 200 - LY, 0); scene.add(b); b.updateMatrixWorld(true);
  b.traverse(o => { if (!o.isMesh) return; o.castShadow = o.receiveShadow = true; const e = new THREE.Box3().setFromObject(o).getSize(new THREE.Vector3());
    if (e.x > 99 && e.y > 99) { o.material = mat(0x0a4a30, 0, .5); } else { o.material = o.material.clone(); o.material.envMapIntensity = .9;
      const c = new THREE.Box3().setFromObject(o).getCenter(new THREE.Vector3());          // D2 is the green one
      if (Math.hypot(c.x + LX - 62.77, c.y + LY - 115) < 2.5 && c.z > 4) o.material.color.set(0x1c9c3c); } });
})]);
// printed parts of the case (cad/, deck_power = 2), hidden until asked
const shell = new THREE.Group(), rise = { TopDeck: 104, TopPanel: 140 }, lids = [], chamber = []; shell.visible = false; scene.add(shell);
await model(FILES['case.glb']).then(({ scene: c }) => { shell.add(c); c.traverse(o => { if (!o.isMesh) return;
  const n = (o.name || o.parent.name).replace(/_\d+$/, '');
  o.geometry = o.geometry.toNonIndexed(); o.geometry.computeVertexNormals(); o.castShadow = o.receiveShadow = true;
  o.material = n === 'PcbSocle' ? mat(0xd9822b) : n === 'TopPanel' ? mat(0xe9e9e4, 0, .7) : n === 'Sled' ? mat(0x2f6ea3) : mat(n === 'TopDeck' ? 0x8f979e : 0x6a7178, 0, .8);
  if (n === 'Hood' || n === 'Sled') chamber.push(o); if (rise[n]) lids.push([o, rise[n]]); }); });
$('m').remove();
parts.push({ label: 'Buzzer', at: [109.5, 100.3, 11] }, { label: 'Coupure (Q1)', at: [36, 70, 7] }, { label: 'USB / batterie (Q4)', at: [34, 85, 7] }, { label: 'Éclairage (Q3)', at: [103, 85, 7] }, { label: 'Ruban LED', at: [121, 114, 9] });
for (const p of parts) { p.el = document.createElement('span'); p.el.textContent = FR ? p.label : EN[p.label] || p.label; $('l').append(p.el); }

let ex = 0, exT = 0, fly = null, names = box.clientWidth > 700; $('b-lab').setAttribute('aria-pressed', names);
// base: distance of the view at 100 %, zoomTo: distance to reach, hold: point that stays in place
let base = 1, zoomTo = 0, hold = null;
const view = ([pos, tgt, narrow], now) => { if (narrow && tall()) pos = narrow; const k = Math.max(.86, (tall() ? 1.16 : .98) / cam.aspect), t = new THREE.Vector3(...tgt), p = new THREE.Vector3(...pos).multiplyScalar(k).add(t);
  base = p.distanceTo(t); zoomTo = 0; ctl.minDistance = base / 8.2; ctl.maxDistance = base * 2.1;
  if (now) { cam.position.copy(p); ctl.target.copy(t); } else fly = { p, t }; };
const tall = () => cam.aspect < .9;
const views = { shut: [[-210, -420, 260], [0, -6, -78]], open: [[-150, -350, 360], [2, -6, 48]], back: [[170, 330, 150], [0, 0, 0]],
   top: [[-40, -185, 185], [-25, -3, 2], [-20, -110, 235]], bot: [[-20, -175, -185], [-18, 0, -6], [-10, -110, -235]] };
const size = () => { const w = box.clientWidth, h = box.clientHeight; gl.setSize(w, h); cam.aspect = w / h; cam.updateProjectionMatrix(); };
new ResizeObserver(size).observe(box); size(); view(views.top, true);
$('b-top').onclick = () => view(views.top); $('b-bot').onclick = () => view(views.bot);
$('b-ex').onclick = e => { exT = exT ? 0 : 1; if (closed) view(exT ? views.open : views.shut); e.target.setAttribute('aria-pressed', !!exT); };
const house = on => { closed = on; shell.visible = on; leads.visible = !on; cell.position.set(...(on ? [34.4, 8.6, -11.2] : [0, 0, 0]));
  $('b-case').setAttribute('aria-pressed', on); };
$('b-case').onclick = () => { house(!closed); view(closed ? (exT ? views.open : views.shut) : views.top); };
$('b-lab').onclick = e => { names = !names; e.target.setAttribute('aria-pressed', names); };
ctl.addEventListener('start', () => { fly = null; zoomTo = 0; }); ctl.mouseButtons.MIDDLE = THREE.MOUSE.PAN;
// ---- zoom: even steps of our own. The wheel of OrbitControls r160 divides by
// (devicePixelRatio | 0), which is 0 in a page shown below 100 %: it jumps from one end to the other.
const STEPS = [50, 75, 100, 125, 150, 200, 250, 300, 400, 500, 600, 800]; // % of the view reached with the buttons
const dist = () => cam.position.distanceTo(ctl.target), percent = () => 100 * base / (zoomTo || dist());
const zoom = (pc, at) => { pc = Math.min(STEPS.at(-1), Math.max(STEPS[0], pc)); fly = null; zoomTo = 100 * base / pc; hold = at || ctl.target.clone(); };
const step = way => { const now = percent(); zoom(way > 0 ? STEPS.find(k => k > now * 1.02) ?? STEPS.at(-1) : STEPS.findLast(k => k < now * .98) ?? STEPS[0]); };
const spot = e => {                                      // point of the board under the pointer
  const q = gl.domElement.getBoundingClientRect(), c = new THREE.Raycaster(), p = new THREE.Vector3();
  c.setFromCamera(new THREE.Vector2((e.clientX - q.left) / q.width * 2 - 1, 1 - (e.clientY - q.top) / q.height * 2), cam);
  return c.ray.intersectPlane(new THREE.Plane(new THREE.Vector3(0, 0, 1), 0), p) && Math.abs(p.x) < 90 && Math.abs(p.y) < 75 ? p : null; };
box.addEventListener('wheel', e => { e.preventDefault(); e.stopPropagation();
  const d = Math.max(-120, Math.min(120, e.deltaY * (e.deltaMode === 1 ? 33 : e.deltaMode === 2 ? 120 : 1))); // lines, pages or pixels
  if (d) zoom(percent() * Math.exp(-d * .0018), spot(e)); }, { capture: true, passive: false });
$('b-in').onclick = () => step(1); $('b-out').onclick = () => step(-1);
const glide = () => { if (zoomTo) { const k = Math.abs(zoomTo / dist() - 1) < .004 ? zoomTo / dist() : 1 + (zoomTo / dist() - 1) * .25;
    cam.position.sub(hold).multiplyScalar(k).add(hold); ctl.target.sub(hold).multiplyScalar(k).add(hold); if (Math.abs(zoomTo / dist() - 1) < .001) zoomTo = 0; }
  const t = Math.round(100 * base / dist()) + ' %'; if ($('z').textContent !== t) $('z').textContent = t; };
window.zoomed = () => 100 * base / dist();
const v = new THREE.Vector3();
const frame = () => {
  glide();
  ex += (exT - ex) * .12;
  for (const p of parts) if (p.g && p.g !== cell) p.g.position.z = closed ? 0 : p.lift * ex;
  for (const [o, h] of lids) o.position.z = h * ex;
  for (const o of chamber) o.visible = ex < .5;                     // opened: only the top of the case
  if (fly) { cam.position.lerp(fly.p, .12); ctl.target.lerp(fly.t, .12); if (cam.position.distanceTo(fly.p) < .5) fly = null; }
  sun.position.set(-70, -60, cam.position.z < 0 ? -160 : 160);
  ctl.update(); gl.render(scene, cam);
  const under = cam.position.z < ctl.target.z;
  for (const p of parts) { const low = p.at[2] < 0; v.set(p.at[0] - LX, p.at[1] - LY, p.at[2] + (p.g ? (closed ? 0 : p.lift * ex) : 0)).project(cam);
    p.el.style.display = names && !closed && (low === under || p.label === 'Batterie' || (low && exT)) ? '' : 'none';
    p.el.style.left = (v.x + 1) / 2 * box.clientWidth + 'px'; p.el.style.top = (1 - v.y) / 2 * box.clientHeight + 'px'; }
};
gl.setAnimationLoop(frame);
window.demo = (n, e, l, c = false) => { house(c); exT = ex = e; names = l; view(views[n], true); frame(); };
// For the animated picture of the documentation: one turn, a from 0 to 1
window.turn = a => { const t = a * 2 * Math.PI - .25; names = false; view([[Math.sin(t) * -325, Math.cos(t) * -325, 257], [0, 0, 0]], true); frame(); };
window.ready = true;
