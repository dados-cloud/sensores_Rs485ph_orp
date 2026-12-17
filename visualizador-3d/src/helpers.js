import * as THREE from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';
import { CSS2DRenderer, CSS2DObject } from 'three/examples/jsm/renderers/CSS2DRenderer.js';
import { RoundedBoxGeometry } from 'three/examples/jsm/geometries/RoundedBoxGeometry.js';

const stage = document.getElementById('view');
const gl = new THREE.WebGLRenderer({ antialias: true, alpha: true, preserveDrawingBuffer: true });
gl.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
gl.shadowMap.enabled = true;
gl.shadowMap.type = THREE.PCFSoftShadowMap;
gl.outputColorSpace = THREE.SRGBColorSpace;
stage.prepend(gl.domElement);
const css = new CSS2DRenderer();
css.domElement.className = 'labels';
stage.appendChild(css.domElement);
const cam = new THREE.PerspectiveCamera(30, 1, 0.1, 500);
const ctl = new OrbitControls(cam, css.domElement);
ctl.maxPolarAngle = Math.PI * 0.49;
ctl.minDistance = 4;
ctl.maxDistance = 90;

// ---------- materiais ----------
const mat = (c, r = 0.55, m = 0, o = {}) => new THREE.MeshStandardMaterial({ color: c, roughness: r, metalness: m, ...o });
const K = {
  white: mat(0xf4f4f1, 0.45), pcb: mat(0x0e7a4a, 0.45), red: mat(0xd8262e, 0.45), black: mat(0x1d1d1f, 0.6),
  gold: mat(0xe2b33c, 0.35, 0.35), silver: mat(0xcfd3d8, 0.3, 0.3), dark: mat(0x2b2e33, 0.5, 0.2),
  term: mat(0x2fae5c, 0.5), batt: mat(0x2c6bd3, 0.35, 0.3), hole: mat(0x0b0b0b, 0.9), alu: mat(0x262a2f, 0.45, 0.35),
  holder: mat(0xfafafa, 0.5), steel: mat(0xd5d8dc, 0.25, 0.5),
  glass: new THREE.MeshPhysicalMaterial({ color: 0xbfe3ff, roughness: 0.05, transparent: true, opacity: 0.26 }),
  cup: new THREE.MeshStandardMaterial({ color: 0xdfe9f2, roughness: 0.3, transparent: true, opacity: 0.75 }),
};
const WIRE = { tx: 0x1b1b1b, rx: 0x7b4fc9, gnd: 0xe6e6ec };
const lineMat = new THREE.LineBasicMaterial({ color: 0x6b6f75 });

// ---------- ajudantes ----------
function rbox(g, w, h, d, m, x, y, z, r = 0.08) {
  const rr = Math.max(0.004, Math.min(r, Math.min(w, h, d) / 2 - 0.005));
  const o = new THREE.Mesh(new RoundedBoxGeometry(w, h, d, 3, rr), m);
  o.position.set(x, y, z); o.castShadow = true; o.receiveShadow = true; g.add(o); return o;
}
function cyl(g, r, h, m, x, y, z, rot = [0, 0, 0], seg = 28, r2) {
  const o = new THREE.Mesh(new THREE.CylinderGeometry(r, r2 ?? r, h, seg), m);
  o.position.set(x, y, z); o.rotation.set(...rot); o.castShadow = true; o.receiveShadow = true; g.add(o); return o;
}
function tag(g, text, kind, at, off = [0, 0, 0], dot) {
  const a = new THREE.Vector3(...at), b = a.clone().add(new THREE.Vector3(...off));
  if (off.some(v => v)) g.add(new THREE.Line(new THREE.BufferGeometry().setFromPoints([a, b]), lineMat));
  const el = document.createElement('div');
  el.className = 'lb ' + (kind || '');
  if (dot) { const s = document.createElement('i'); s.style.background = dot; el.append(s); }
  el.append(document.createTextNode(text));
  const o = new CSS2DObject(el); o.position.copy(b); g.add(o); return o;
}
function wire(g, pts, color, r = 0.055) {
  const curve = new THREE.CatmullRomCurve3(pts.map(p => new THREE.Vector3(...p)), false, 'centripetal');
  const t = new THREE.Mesh(new THREE.TubeGeometry(curve, 200, r, 12, false), mat(color, 0.42));
  t.castShadow = true; g.add(t); return curve;
}
const hex = c => '#' + c.toString(16).padStart(6, '0');
function ground(g, size = 70) {
  const p = new THREE.Mesh(new THREE.PlaneGeometry(size, size), new THREE.ShadowMaterial({ opacity: 0.18 }));
  p.rotation.x = -Math.PI / 2; p.receiveShadow = true; g.add(p);
}
function lights(s, span = 20) {
  s.add(new THREE.HemisphereLight(0xffffff, 0xb9c2c9, 1.4));
  const d = new THREE.DirectionalLight(0xffffff, 1.8);
  d.position.set(span * 0.5, span, span * 0.65); d.castShadow = true;
  d.shadow.mapSize.set(2048, 2048);
  Object.assign(d.shadow.camera, { left: -span, right: span, top: span, bottom: -span, near: 0.5, far: span * 4 });
  d.shadow.bias = -0.0005; s.add(d);
}
function canvasTex(w, h, draw) {
  const c = document.createElement('canvas'); c.width = w; c.height = h;
  draw(c.getContext('2d'), w, h);
  const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; return t;
}
function decal(g, w, h, tex, pos, rot, transparent = true) {
  const m = new THREE.MeshStandardMaterial({ map: tex, transparent, roughness: 0.6, polygonOffset: true, polygonOffsetFactor: -2 });
  const p = new THREE.Mesh(new THREE.PlaneGeometry(w, h), m);
  p.position.set(...pos); p.rotation.set(...rot); p.receiveShadow = true; g.add(p); return p;
}
function stadium(L, W, path = false) {
  const r = W / 2, a = L / 2 - r, s = path ? new THREE.Path() : new THREE.Shape();
  s.moveTo(-a, -r); s.lineTo(a, -r); s.absarc(a, 0, r, -Math.PI / 2, Math.PI / 2, false);
  s.lineTo(-a, r); s.absarc(-a, 0, r, Math.PI / 2, Math.PI * 1.5, false); return s;
}
function slab(g, shape, h, m, y, bevel = 0) {
  const geo = new THREE.ExtrudeGeometry(shape, { depth: h, bevelEnabled: bevel > 0, bevelSize: bevel, bevelThickness: bevel, bevelSegments: 4, curveSegments: 40 });
  geo.rotateX(-Math.PI / 2);
  const o = new THREE.Mesh(geo, m); o.position.y = y; o.castShadow = true; o.receiveShadow = true; g.add(o); return o;
}
