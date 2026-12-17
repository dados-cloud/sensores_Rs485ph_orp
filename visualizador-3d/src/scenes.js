
// ======================================================================
//  KC868-A2 + sensores da piscina (RS-485)
// ======================================================================
const C = {
  red: 0xd8262e, black: 0x1b1b1b, white: 0xeeeeee, yellow: 0xf2c418, green: 0x1f9e4a, green2: 0x34c06a,
  pink: 0xf2b8c2, jacket: 0x232427, cable: 0x2a2c30, gray: 0x9aa0a6
};
const KX = {
  base: mat(0xeceae4, 0.6), blk: mat(0x202226, 0.55), box: mat(0x26282c, 0.75), gasket: mat(0xf08a24, 0.5),
  relay: mat(0x17181a, 0.5), shield: mat(0xc9ccd0, 0.3, 0.6), cap: mat(0x2b2d31, 0.4, 0.2), capTop: mat(0xb9bec4, 0.3, 0.6),
  wbox: mat(0xf1f0ea, 0.55), yel: mat(0xf2c418, 0.4), ferr: mat(0xd8262e, 0.45), plat: mat(0xd9dde2, 0.2, 0.9),
  glassBulb: new THREE.MeshPhysicalMaterial({ color: 0xd8eef8, roughness: 0.05, transmission: 0.6, transparent: true, opacity: 0.55 }),
  clear: new THREE.MeshPhysicalMaterial({ color: 0xe6f2f8, roughness: 0.08, transparent: true, opacity: 0.35 }),
  blue: mat(0x1f5fbf, 0.45), cyl: mat(0xd4d7db, 0.35, 0.5)
};

// ---------- KC868-A2 ----------
// Devolve a posição de entrada (frente do borne) de cada borne de baixo.
const TERM = ['IN1', 'IN2', 'A+', 'B-', '3V3', 'TMP2', 'TMP1', 'GND', 'DC+'];
function kc868(g, ox = 0, oz = 0, opt = {}) {
  const P = 0.508, x0 = ox - 3.03, zT = oz + 4.05, yP = 0.68;
  rbox(g, 12.6, 0.5, 10.4, KX.base, ox, 0.25, oz, 0.15);                // base branca
  for (const [dx, dz] of [[-5.9, -4.8], [5.9, -4.8], [-5.9, 4.8], [5.9, 4.8]]) cyl(g, 0.28, 0.06, K.hole, ox + dx, 0.51, oz + dz);
  rbox(g, 11.2, 0.16, 9.0, K.pcb, ox, 0.6, oz, 0.05);                   // placa verde
  // relés + borne de cima
  for (const dx of [-2.0, 0.3]) {
    rbox(g, 2.0, 1.55, 1.7, KX.relay, ox + dx, yP + 0.78, oz - 2.1, 0.06);
    decal(g, 1.6, 1.2, canvasTex(320, 240, (x) => { x.fillStyle = '#d7d9dc'; x.font = 'bold 30px Arial'; x.fillText('JQC-3FF', 40, 80); x.font = '24px Arial'; x.fillText('5VDC 10A', 50, 130); x.fillText('277VAC', 60, 170); }), [ox + dx, yP + 1.56, oz - 2.1], [-Math.PI / 2, 0, 0]);
  }
  rbox(g, 3.6, 0.95, 0.85, K.term, ox - 0.85, yP + 0.47, oz - 4.05, 0.05);
  for (let i = 0; i < 6; i++) cyl(g, 0.17, 0.05, K.silver, ox - 2.12 + i * 0.508, yP + 0.97, oz - 4.05);
  // ESP32, RJ45, USB-C, conector I2C branco
  rbox(g, 1.8, 0.28, 2.5, KX.shield, ox + 4.2, yP + 0.14, oz + 0.6, 0.03);
  rbox(g, 1.8, 0.05, 0.7, K.pcb, ox + 4.2, yP + 0.04, oz - 1.0, 0.02);
  decal(g, 1.6, 2.2, canvasTex(260, 360, (x) => { x.fillStyle = '#5c6066'; x.font = 'bold 30px Arial'; x.fillText('ESP32', 70, 170); x.font = '20px Arial'; x.fillText('WROOM-32', 70, 205); }), [ox + 4.2, yP + 0.285, oz + 0.6], [-Math.PI / 2, 0, 0]);
  rbox(g, 1.7, 1.45, 2.1, KX.shield, ox + 4.75, yP + 0.72, oz - 3.3, 0.06);
  rbox(g, 1.0, 0.7, 0.2, K.hole, ox + 5.62, yP + 0.72, oz - 3.3, 0.03);
  rbox(g, 0.9, 0.32, 0.75, KX.shield, ox + 2.35, yP + 0.16, oz + 4.1, 0.1);
  rbox(g, 1.15, 0.6, 0.5, K.white, ox + 2.9, yP + 0.3, oz - 3.9, 0.04);
  for (let i = 0; i < 4; i++) cyl(g, 0.05, 0.1, K.hole, ox + 2.55 + i * 0.24, yP + 0.61, oz - 3.9);
  // componentes de enfeite: indutores e capacitores
  for (const [dx, dz] of [[-4.4, 0.6], [-1.1, 1.0]]) rbox(g, 0.9, 0.55, 0.9, KX.cap, ox + dx, yP + 0.27, oz + dz, 0.08);
  for (const [dx, dz, r] of [[-4.6, 2.2, 0.38], [-3.7, -0.4, 0.34], [-0.1, 0.7, 0.34], [0.5, 2.0, 0.34], [-4.2, 3.3, 0.34]]) {
    cyl(g, r, 0.75, KX.cap, ox + dx, yP + 0.37, oz + dz);
    cyl(g, r * 0.92, 0.02, KX.capTop, ox + dx, yP + 0.76, oz + dz);
  }
  // borne de baixo (9 vias)
  rbox(g, 9 * P + 0.12, 1.0, 0.95, K.term, ox - 3.03 + 4 * P, yP + 0.5, zT, 0.05);
  const pos = {};
  TERM.forEach((n, i) => {
    const x = x0 + i * P;
    cyl(g, 0.17, 0.05, K.silver, x, yP + 1.01, zT - 0.12);
    rbox(g, 0.26, 0.04, 0.04, K.hole, x, yP + 1.04, zT - 0.12, 0.01);
    rbox(g, 0.3, 0.32, 0.06, K.hole, x, yP + 0.42, zT + 0.46, 0.02);
    pos[n] = [x, yP + 0.42, zT + 0.48];
  });
  decal(g, 9 * P + 0.4, 0.55, canvasTex(1200, 140, (x, w) => {
    x.fillStyle = '#fff'; x.font = 'bold 44px Arial'; x.textAlign = 'center';
    TERM.forEach((n, i) => x.fillText(n === 'B-' ? 'B−' : n, (0.2 + (i + 0.5) * P) / (9 * P + 0.4) * w, 92));
  }), [x0 + 4 * P, yP + 0.085, zT - 0.78], [-Math.PI / 2, 0, 0]);
  decal(g, 2.6, 0.6, canvasTex(520, 120, (x) => { x.fillStyle = '#fff'; x.font = 'bold 60px Arial'; x.fillText('KC868-A2', 40, 85); }), [ox - 3.4, yP + 0.085, oz - 0.6], [-Math.PI / 2, 0, 0]);
  if (!opt.noLabels) {
    tag(g, 'KC868-A2 (ESP32)', 'part', [ox - 2.0, yP + 1.6, oz - 2.1], [-1.2, 1.6, -1.6]);
    tag(g, 'Conector I2C branco (SHT30)', 'part', [ox + 2.9, yP + 0.6, oz - 3.9], [0.4, 1.6, -1.6]);
  }
  return pos;
}
// entra no borne com uma pequena folga (vários fios no mesmo furo)
const into = (p, dx = 0, dy = 0) => [p[0] + dx, p[1] + dy, p[2]];
function core(g, end, from, color, mid, r = 0.06) {
  return wire(g, [from, mid, [end[0], end[1] + 0.25, end[2] + 1.2], [end[0], end[1], end[2] + 0.35], end], color, r);
}

// Caixa preta fechada (vista geral)
function blackBox(g, cx, cz, rotY = 0) {
  const b = new THREE.Group(); b.position.set(cx, 0, cz); b.rotation.y = rotY; g.add(b);
  rbox(b, 3.6, 2.3, 6.6, KX.box, 0, 1.15, 0, 0.3);
  rbox(b, 3.66, 0.08, 6.66, KX.gasket, 0, 1.75, 0, 0.04);
  for (const [dx, dz] of [[-1.5, -3.0], [1.5, -3.0], [-1.5, 3.0], [1.5, 3.0]]) cyl(b, 0.18, 0.05, K.silver, dx, 2.31, dz);
  for (const s of [-1, 1]) {
    cyl(b, 0.55, 0.5, KX.blk, 0, 1.15, s * 3.55, [Math.PI / 2, 0, 0], 6);
    cyl(b, 0.42, 0.5, KX.blk, 0, 1.15, s * 3.95, [Math.PI / 2, 0, 0]);
  }
  return b;
}
// Transmissor branco (PH&Temp) com o borne verde "+ A − B" virado para -x
function whiteTx(g, cx, cz, opt = {}) {
  rbox(g, 3.4, 2.0, 2.6, KX.wbox, cx, 1.0, cz, 0.2);
  decal(g, 2.8, 1.4, canvasTex(560, 280, (x) => {
    x.fillStyle = '#c9cac4'; for (let i = 0; i < 9; i++) x.fillRect(40 + i * 56, 140, 26, 120);
    x.fillStyle = '#6b6d6f'; x.font = 'bold 34px Arial'; x.fillText('PH&Temp Sensor', 120, 70);
  }), [cx, 1.0, cz + 1.303], [0, 0, 0]);
  cyl(g, 0.2, 0.25, mat(0xe0262e, 0.4), cx + 0.9, 2.1, cz - 0.6);                       // botão vermelho
  // BNC do eletrodo de pH (lado +x)
  cyl(g, 0.38, 0.5, K.silver, cx + 1.95, 1.0, cz - 0.4, [0, 0, Math.PI / 2]);
  cyl(g, 0.3, 1.2, K.steel, cx + 2.7, 1.0, cz - 0.4, [0, 0, Math.PI / 2]);
  // cabo da sonda de temperatura (sai pelo +x, mais à frente)
  cyl(g, 0.16, 0.4, KX.blk, cx + 1.85, 0.7, cz + 0.6, [0, 0, Math.PI / 2]);
  // borne verde destacável no lado -x
  const pull = opt.pull || 0, bx = cx - 1.7 - 0.35 - pull, y = 1.0;
  rbox(g, 0.35, 0.7, 2.1, K.term, cx - 1.72, y, cz, 0.04);                                 // parte fixa
  rbox(g, 0.7, 0.85, 2.2, K.term, bx, y, cz, 0.05);                                        // plugue
  const names = ['+', 'A', '−', 'B'], pins = {};
  names.forEach((n, i) => {
    const z = cz - 0.75 + i * 0.5;
    cyl(g, 0.12, 0.05, K.silver, bx + 0.16, y + 0.44, z);
    rbox(g, 0.06, 0.26, 0.26, K.hole, bx - 0.36, y - 0.1, z, 0.02);
    pins[n] = [bx - 0.38, y - 0.1, z];
  });
  decal(g, 0.45, 2.1, canvasTex(120, 420, (x) => { x.fillStyle = '#fff'; x.font = 'bold 50px Arial'; x.textAlign = 'center'; names.forEach((n, i) => x.fillText(n, 60, 66 + i * 100 + 18)); }), [bx - 0.12, y + 0.43, cz], [-Math.PI / 2, 0, 0]);
  return { pins, bnc: [cx + 3.3, 1.0, cz - 0.4], temp: [cx + 2.05, 0.7, cz + 0.6] };
}
// eletrodo deitado: ponta em (x,z), corpo para +dir
function electrode(g, x, z, dir, kind) {
  const L = 7.5, grp = new THREE.Group(); grp.position.set(x, 0.55, z); grp.rotation.y = dir; g.add(grp);
  cyl(grp, 0.5, L, KX.blk, L / 2 + 1.4, 0, 0, [0, 0, Math.PI / 2]);
  cyl(grp, 0.62, 1.6, KX.clear, 0.75, 0, 0, [0, 0, Math.PI / 2]);              // tampinha transparente (KCl)
  cyl(grp, 0.64, 0.25, mat(0x1b1b1b, 0.5), 1.55, 0, 0, [0, 0, Math.PI / 2]);
  if (kind === 'ph') { const s = new THREE.Mesh(new THREE.SphereGeometry(0.3, 24, 16), KX.glassBulb); s.position.set(0.25, 0, 0); grp.add(s); }
  else cyl(grp, 0.2, 0.06, KX.plat, 0.12, 0, 0, [0, 0, Math.PI / 2]);
  cyl(grp, 0.22, 0.8, KX.blk, L + 1.6, 0, 0, [0, 0, Math.PI / 2]);
  grp.updateMatrixWorld(true);
  return grp;
}
const local = (grp, p) => grp.localToWorld(new THREE.Vector3(...p)).toArray();

// ---------- cena 1: visão geral ----------
function sceneGeral() {
  const s = new THREE.Scene(); lights(s, 26); const g = new THREE.Group(); s.add(g); ground(g, 120);
  const T = kc868(g, 0, 0);
  tag(g, 'A+', 'pin', T['A+'], [-1.6, 2.6, -1.6]);
  tag(g, 'B−', 'pin', T['B-'], [-0.6, 3.4, -1.9]);
  tag(g, 'GND', 'pin', T.GND, [0.4, 3.4, -1.9]);
  tag(g, 'DC+', 'pin', T['DC+'], [1.6, 2.6, -1.6]);
  // fonte 12 V
  rbox(g, 3.2, 1.3, 2.0, KX.blk, 12.5, 0.65, 5.5, 0.15);
  tag(g, 'Fonte 12 V', 'part', [12.5, 1.3, 5.5], [0.8, 1.2, -0.6]);
  core(g, into(T['DC+'], 0.06, 0.07), [11.0, 0.9, 5.2], C.red, [6.0, 0.5, 7.0], 0.07);
  core(g, into(T.GND, 0.05, 0.07), [11.0, 0.9, 5.8], C.black, [6.0, 0.4, 7.6], 0.07);

  // caixa preta (ORP) com cabo de 4 vias
  blackBox(g, -11.5, 8.5);
  const split = [-1.6, 0.3, 9.2];
  wire(g, [[-11.5, 1.15, 4.55], [-11.0, 0.35, 2.6], [-6.5, 0.25, 7.5], split], C.jacket, 0.17);
  core(g, into(T['DC+'], -0.06, -0.04), split, C.red, [0.8, 0.5, 8.4]);
  core(g, into(T.GND, -0.06, -0.04), split, C.black, [0.4, 0.5, 8.6]);
  core(g, into(T['B-'], 0.06, -0.04), split, C.white, [-0.7, 0.5, 8.4]);
  core(g, into(T['A+'], 0.06, -0.04), split, C.yellow, [-1.2, 0.5, 8.6]);
  tag(g, 'Caixa preta: transmissor de ORP · endereço 2', 'part', [-11.5, 2.4, 6.5], [-1.5, 2.2, -2.4]);
  const eo = electrode(g, -19.5, 16.5, 0, 'orp');
  wire(g, [[-11.5, 1.15, 12.5], [-11.6, 0.4, 14.5], local(eo, [L_END, 0, 0])], C.cable, 0.13);
  tag(g, 'Eletrodo de ORP (ponta de platina)', 'part', local(eo, [5, 0.5, 0]), [2.0, 1.4, 2.6]);

  // transmissor branco (pH + temperatura)
  const W = whiteTx(g, 10.0, 12.0);
  const wp = W.pins;
  core(g, into(T['A+'], -0.06, 0.06), wp.A, C.green, [4.0, 0.6, 11.0]);
  core(g, into(T['B-'], -0.06, 0.06), wp.B, C.green2, [4.0, 0.7, 12.4]);
  core(g, into(T['DC+'], 0.0, 0.12), wp['+'], C.pink, [5.0, 0.8, 10.5]);
  core(g, into(T.GND, 0.0, 0.12), wp['−'], C.white, [5.0, 0.8, 11.8]);
  tag(g, 'Transmissor branco PH&Temp · endereço 1', 'part', [10.0, 2.0, 11.6], [2.2, 2.4, -2.4]);
  const ep = electrode(g, 21.5, 17.5, Math.PI, 'ph');
  wire(g, [W.bnc, [14.0, 0.5, 13.5], local(ep, [L_END, 0, 0])], C.cable, 0.12);
  tag(g, 'Eletrodo de pH (bulbo de vidro)', 'part', local(ep, [5, 0.5, 0]), [-1.0, 1.4, 2.6]);
  wire(g, [W.temp, [12.5, 0.3, 14.0], [9.5, 0.2, 17.0], [7.5, 0.25, 18.0]], C.cable, 0.08);
  cyl(g, 0.16, 2.0, K.steel, 6.5, 0.25, 18.0, [0, 0, Math.PI / 2]);
  tag(g, 'Sonda de temperatura da água', 'part', [6.0, 0.4, 18.0], [-2.0, 1.2, 1.2]);

  // SHT30 no conector I2C
  wire(g, [[2.9, 1.3, -3.9], [3.0, 2.0, -5.5], [5.5, 0.4, -8.0], [8.5, 0.5, -8.5]], C.cable, 0.09);
  cyl(g, 0.45, 2.4, K.steel, 9.8, 0.5, -8.5, [0, 0, Math.PI / 2]);
  tag(g, 'SHT30 (temperatura e umidade do ar)', 'part', [10.4, 0.8, -8.5], [1.2, 1.2, -0.6]);

  tag(g, 'A+, B−, DC+ e GND: mais de um fio no mesmo borne', 'warn', [T['A+'][0] - 0.2, 0.9, T['A+'][2] + 1.0], [-4.0, 0.4, 3.2]);
  tag(g, '3V3 · TMP1 · TMP2 livres', 'pin off', T.TMP2, [0.4, 4.4, -2.6]);
  return { s, pos: [-4, 46, 46], target: [0.5, 0.3, 8.5] };
}
const L_END = 10.0;

// ---------- cena 2: caixa preta aberta (ORP) ----------
function sceneORP() {
  const s = new THREE.Scene(); lights(s, 16); const g = new THREE.Group(); s.add(g); ground(g, 80);
  const Wd = 9.0, Dp = 6.0, H = 2.2, t = 0.3;
  rbox(g, Wd, 0.3, Dp, KX.box, 0, 0.15, 0, 0.12);
  rbox(g, Wd, H, t, KX.box, 0, H / 2, -Dp / 2 + t / 2, 0.1);
  rbox(g, Wd, H, t, KX.box, 0, H / 2, Dp / 2 - t / 2, 0.1);
  rbox(g, t, H, Dp, KX.box, -Wd / 2 + t / 2, H / 2, 0, 0.1);
  rbox(g, t, H, Dp, KX.box, Wd / 2 - t / 2, H / 2, 0, 0.1);
  rbox(g, Wd + 0.04, 0.07, 0.36, KX.gasket, 0, H + 0.01, -Dp / 2 + 0.15, 0.03);
  rbox(g, Wd + 0.04, 0.07, 0.36, KX.gasket, 0, H + 0.01, Dp / 2 - 0.15, 0.03);
  rbox(g, 0.36, 0.07, Dp, KX.gasket, -Wd / 2 + 0.15, H + 0.01, 0, 0.03);
  rbox(g, 0.36, 0.07, Dp, KX.gasket, Wd / 2 - 0.15, H + 0.01, 0, 0.03);
  // prensa-cabos na parede da frente (cabo do KC868) e na de trás (eletrodo)
  cyl(g, 0.6, 0.6, KX.blk, 2.6, 1.1, Dp / 2 + 0.3, [Math.PI / 2, 0, 0], 6);
  cyl(g, 0.6, 0.6, KX.blk, -2.6, 1.1, -Dp / 2 - 0.3, [Math.PI / 2, 0, 0], 6);
  // placa
  const yP = 0.42;
  rbox(g, Wd - 0.8, 0.12, Dp - 0.8, K.pcb, 0, yP, 0, 0.04);
  cyl(g, 0.4, 0.9, KX.cap, -1.4, yP + 0.5, -1.5);
  cyl(g, 0.37, 0.02, KX.capTop, -1.4, yP + 0.96, -1.5);
  rbox(g, 1.4, 0.2, 1.4, KX.blk, -2.6, yP + 0.16, 0.4, 0.04);
  // borne principal: V+ G T- T+ AO
  const P = 0.6, names = ['V+', 'G', 'T−', 'T+', 'AO'], cx = 1.4, zT = -0.6, pos = {};
  rbox(g, 5 * P + 0.1, 1.05, 1.0, K.term, cx, yP + 0.58, zT, 0.05);
  names.forEach((n, i) => {
    const x = cx - 2 * P + i * P;
    cyl(g, 0.2, 0.05, K.silver, x, yP + 1.12, zT - 0.15);
    rbox(g, 0.32, 0.36, 0.06, K.hole, x, yP + 0.45, zT + 0.51, 0.02);
    pos[n] = [x, yP + 0.45, zT + 0.55];
  });
  decal(g, 5 * P, 0.5, canvasTex(600, 100, (x) => { x.fillStyle = '#fff'; x.font = 'bold 44px Arial'; x.textAlign = 'center'; names.forEach((n, i) => x.fillText(n === 'AO' ? 'AQ' : n, 60 + i * 120, 66)); }), [cx, yP + 0.065, zT + 0.95], [-Math.PI / 2, 0, 0]);
  // borne TC (esquerda) com o cabo do eletrodo
  rbox(g, 1.3, 1.05, 1.0, K.term, -2.9, yP + 0.58, -1.6, 0.05);
  decal(g, 1.0, 0.45, canvasTex(200, 90, (x) => { x.fillStyle = '#fff'; x.font = 'bold 50px Arial'; x.fillText('TC', 60, 62); }), [-2.9, yP + 0.065, -0.85], [-Math.PI / 2, 0, 0]);
  wire(g, [[-2.6, 1.1, -Dp / 2 - 0.5], [-2.7, 1.0, -2.6], [-2.9, yP + 0.5, -1.05]], C.cable, 0.14);
  // botões CAL
  ['CAL1', 'CAL2', 'CAL3'].forEach((n, i) => {
    const x = 0.2 + i * 1.1;
    rbox(g, 0.55, 0.2, 0.55, K.silver, x, yP + 0.14, 1.75, 0.03);
    cyl(g, 0.18, 0.18, KX.yel, x, yP + 0.3, 1.75);
  });
  decal(g, 3.4, 0.4, canvasTex(680, 80, (x) => { x.fillStyle = '#fff'; x.font = 'bold 36px Arial'; ['CAL1', 'CAL2', 'CAL3'].forEach((n, i) => x.fillText(n, 70 + i * 220, 55)); }), [1.3, yP + 0.065, 2.3], [-Math.PI / 2, 0, 0]);
  // cabo de 4 vias com ponteiras vermelhas
  const jk = [2.6, 1.1, 2.0];
  wire(g, [[2.6, 1.1, Dp / 2 + 3.0], [2.6, 1.1, Dp / 2 + 0.6], jk], C.jacket, 0.2);
  const cols = { 'V+': C.red, G: C.black, 'T−': C.white, 'T+': C.yellow };
  Object.entries(cols).forEach(([n, c], i) => {
    const p = pos[n], tip = [p[0], p[1] + 0.02, p[2] + 0.45];
    wire(g, [jk, [jk[0] - 0.4 + i * 0.05, 1.0 + i * 0.08, 1.4], [p[0], p[1] + 0.3, p[2] + 1.0], tip], c, 0.08);
    cyl(g, 0.16, 0.45, KX.ferr, p[0], p[1], p[2] + 0.2, [Math.PI / 2, 0, 0], 16, 0.12);
  });
  tag(g, 'V+ (vermelho) → DC+ 12 V', 'wire', pos['V+'], [-4.2, 1.2, 1.6], hex(C.red));
  tag(g, 'G (preto) → GND', 'wire', pos.G, [-1.6, 2.6, 3.6], hex(C.black));
  tag(g, 'T− (branco) → B−', 'wire', pos['T−'], [0.6, 2.6, 3.2], hex(C.white));
  tag(g, 'T+ (amarelo) → A+', 'wire', pos['T+'], [1.8, 2.0, 2.4], hex(C.yellow));
  tag(g, 'AO (4–20 mA): fica livre', 'pin off', pos.AO, [2.6, 1.0, -0.6]);
  tag(g, 'Não apertar CAL1 · CAL2 · CAL3', 'warn', [1.3, yP + 0.4, 1.75], [3.6, 1.6, 2.2]);
  tag(g, 'Entrada do eletrodo / TC (já vem ligada)', 'part', [-2.9, yP + 1.1, -1.6], [-2.4, 1.8, -1.0]);
  tag(g, 'Cabo para o KC868-A2', 'part', [2.6, 1.1, Dp / 2 + 2.4], [2.6, 0.8, 0.6]);
  tag(g, 'Endereço Modbus 2 (registrador 0x0200)', 'part', [-3.6, H, 2.6], [-2.2, 1.6, 1.4]);
  const eo = electrode(g, -10.5, -6.0, 0.0, 'orp');
  wire(g, [[-2.6, 1.1, -Dp / 2 - 0.9], [-2.8, 0.4, -5.0], local(eo, [L_END, 0, 0])], C.cable, 0.14);
  tag(g, 'Ponta de platina = ORP', 'part', local(eo, [0.1, 0, 0]), [2.4, 1.8, -1.4]);
  return { s, pos: [-2, 21, 13], target: [-0.6, 0.6, 0.2] };
}

// ---------- cena 3: transmissor branco (pH + temperatura) ----------
function scenePH() {
  const s = new THREE.Scene(); lights(s, 14); const g = new THREE.Group(); s.add(g); ground(g, 80);
  const W = whiteTx(g, 0, 0, { pull: 0.9 }), p = W.pins;
  const ends = { '+': [-8, 0.5, -2.2], A: [-8, 0.5, -0.7], '−': [-8, 0.5, 0.8], B: [-8, 0.5, 2.3] };
  const cols = { '+': C.pink, A: C.green, '−': C.white, B: C.green2 };
  Object.keys(ends).forEach(n => wire(g, [p[n], [p[n][0] - 1.2, p[n][1] - 0.1, p[n][2]], [-5.0, 0.4, ends[n][2] * 0.9], ends[n]], cols[n], 0.08));
  tag(g, '+ → DC+ (12 V)', 'wire', [-6.0, 0.5, -2.0], [-1.2, 1.4, -1.2], hex(C.pink));
  tag(g, 'A (verde) → A+', 'wire', [-6.0, 0.5, -0.6], [-1.6, 1.6, -0.2], hex(C.green));
  tag(g, '− → GND', 'wire', [-6.0, 0.5, 0.7], [-1.6, 1.4, 0.8], hex(C.white));
  tag(g, 'B (verde) → B−', 'wire', [-6.0, 0.5, 2.1], [-1.2, 1.2, 1.6], hex(C.green2));
  tag(g, 'Borne verde destacável: + · A · − · B', 'part', [p.A[0] + 0.2, 1.6, 0], [-1.2, 2.0, -1.6]);
  tag(g, 'Desencaixar só com a fonte desligada', 'warn', [p.B[0], 0.6, p.B[2] + 0.4], [-0.6, 1.4, 2.6]);
  tag(g, 'PH&Temp · endereço 1 · 9600 8N1', 'part', [0.4, 2.0, -0.4], [1.0, 1.6, -1.6]);
  tag(g, 'Botão vermelho', 'pin off', [0.9, 2.2, -0.6], [0.8, 1.0, -0.4]);
  // eletrodo de pH no BNC e sonda de temperatura
  tag(g, 'BNC do eletrodo de pH', 'part', [2.6, 1.0, -0.4], [1.4, 1.6, -1.2]);
  const ep = electrode(g, 13.0, -5.0, Math.PI, 'ph');
  wire(g, [W.bnc, [4.6, 0.6, -0.8], [4.0, 0.4, -4.0], local(ep, [L_END, 0, 0])], C.cable, 0.12);
  tag(g, 'Bulbo de vidro = pH (sempre molhado no KCl)', 'part', local(ep, [0.2, 0, 0]), [-0.6, 1.8, -1.2]);
  wire(g, [W.temp, [3.0, 0.4, 1.4], [4.0, 0.25, 3.5], [5.5, 0.25, 4.0]], C.cable, 0.08);
  cyl(g, 0.16, 2.0, K.steel, 6.5, 0.25, 4.0, [0, 0, Math.PI / 2]);
  tag(g, 'Sonda de temperatura da água', 'part', [7.0, 0.4, 4.0], [-0.4, 1.4, 1.6]);
  return { s, pos: [-5, 19, 20], target: [1.6, 0.6, -0.4] };
}

// ---------- cena 4: cloro no ar (planejado) ----------
function sceneCloro() {
  const s = new THREE.Scene(); lights(s, 20); const g = new THREE.Group(); s.add(g); ground(g, 100);
  const T = kc868(g, 0, 0, { noLabels: true });
  // step-down 12 -> 5 V
  const sx = 9.5, sz = 7.0;
  rbox(g, 4.2, 0.14, 2.2, KX.blue, sx, 0.5, sz, 0.05);
  rbox(g, 1.1, 0.7, 1.1, KX.cap, sx - 0.3, 0.92, sz, 0.1);
  cyl(g, 0.35, 0.8, KX.cap, sx + 1.1, 0.97, sz - 0.4); cyl(g, 0.35, 0.8, KX.cap, sx - 1.5, 0.97, sz - 0.4);
  rbox(g, 0.5, 0.45, 0.4, mat(0x2b62d9, 0.4), sx + 1.2, 0.8, sz + 0.55, 0.05);
  tag(g, 'Step-down 12 V → 5,0 V (a comprar)', 'warn', [sx, 1.2, sz], [-2.0, 1.2, 3.0]);
  tag(g, 'Regular para 5,0 V com multímetro antes de ligar', 'warn', [sx + 1.2, 1.0, sz + 0.55], [2.2, 0.4, 3.6]);
  const inP = [sx - 2.1, 0.6, sz - 0.6], inN = [sx - 2.1, 0.6, sz + 0.6], outP = [sx + 2.1, 0.6, sz - 0.6], outN = [sx + 2.1, 0.6, sz + 0.6];
  core(g, into(T['DC+'], 0.06, 0.06), inP, C.red, [5.0, 0.6, 7.0], 0.07);
  core(g, into(T.GND, 0.05, 0.06), inN, C.black, [5.0, 0.5, 7.8], 0.07);
  tag(g, 'Entrada: DC+ e GND do KC868', 'part', [5.0, 0.6, 7.4], [-3.2, 0.6, 2.4]);
  // ZE03-CL2 na base com soquetes
  const zx = 15.5, zz = 1.0;
  rbox(g, 3.4, 0.3, 3.4, mat(0x2e3135, 0.6), zx, 0.15, zz, 0.08);
  cyl(g, 1.55, 2.3, KX.cyl, zx, 1.45, zz, [0, 0, 0], 40);
  cyl(g, 1.57, 0.25, KX.blue, zx, 2.25, zz, [0, 0, 0], 40); cyl(g, 1.57, 0.25, KX.blue, zx, 0.7, zz, [0, 0, 0], 40);
  cyl(g, 1.2, 0.05, mat(0x8a8f95, 0.5), zx, 2.62, zz, [0, 0, 0], 40);
  tag(g, 'ZE03-CL2 · cloro no ar 0–20 ppm (UART, não é RS-485)', 'part', [zx, 2.6, zz], [1.0, 3.0, -3.0]);
  const base = { VCC: [zx - 1.7, 0.2, zz - 0.9], GND: [zx - 1.7, 0.2, zz - 0.3], TXD: [zx - 1.7, 0.2, zz + 0.3], RXD: [zx - 1.7, 0.2, zz + 0.9] };
  wire(g, [outP, [sx + 3.5, 0.5, 5.0], [zx - 3.0, 0.4, zz - 0.9], base.VCC], C.red, 0.07);
  wire(g, [outN, [sx + 3.6, 0.4, 5.6], [zx - 3.0, 0.4, zz - 0.3], base.GND], C.black, 0.07);
  tag(g, 'Saída 5 V → VCC · GND → GND do ZE03', 'wire', [sx + 3.5, 0.5, 5.0], [3.0, 0.6, 1.0], hex(C.red));
  const c1 = core(g, into(T.TMP1, 0, 0.05), base.TXD, 0x7b4fc9, [8.0, 1.0, 3.0], 0.06);
  const c2 = core(g, into(T.TMP2, 0, 0.05), base.RXD, 0x2c7be5, [8.0, 1.4, 2.4], 0.06);
  const q1 = c1.getPoint(0.3), q2 = c2.getPoint(0.42);
  tag(g, 'TXD do sensor → TMP1 (RX do ESP32)', 'wire', [q1.x, q1.y, q1.z], [-1.0, 3.6, -3.2], '#7b4fc9');
  tag(g, 'RXD do sensor ← TMP2 (TX do ESP32)', 'wire', [q2.x, q2.y, q2.z], [1.0, 2.4, -2.0], '#2c7be5');
  tag(g, 'Conferir a posição de cada pino na vista de baixo do manual Winsen', 'warn', [zx - 1.7, 0.3, zz + 0.9], [2.0, -0.2, 5.6]);
  tag(g, 'Não ligar em 12 V nem em 3V3', 'warn', [zx, 1.4, zz + 1.6], [2.2, 0.6, 2.0]);
  tag(g, 'TMP1 · TMP2', 'pin', T.TMP1, [-0.6, 1.8, -0.6]);
  tag(g, 'DC+ · GND', 'pin', T.GND, [1.2, 2.2, 0.4]);
  return { s, pos: [2, 26, 27], target: [7.5, 0.5, 3.6] };
}

// ---------- telas ----------
const VIEWS = { geral: sceneGeral(), orp: sceneORP(), ph: scenePH(), cloro: sceneCloro() };
let cur = null;
function draw() { if (!cur) return; gl.render(cur.s, cam); css.render(cur.s, cam); }
ctl.addEventListener('change', draw);
function size() {
  const w = stage.clientWidth, h = stage.clientHeight;
  gl.setSize(w, h); css.setSize(w, h); cam.aspect = w / h; cam.updateProjectionMatrix(); draw();
}
function show(name) {
  if (!VIEWS[name]) name = 'geral';
  cur = VIEWS[name];
  while (css.domElement.firstChild) css.domElement.removeChild(css.domElement.firstChild);
  cam.position.set(...cur.pos); ctl.target.set(...cur.target); ctl.update();
  window.dispatchEvent(new CustomEvent('view', { detail: name }));
  draw();
}
const ro = new ResizeObserver(size); ro.observe(stage);
window.addEventListener('hashchange', () => show(location.hash.slice(1)));
window.__show = show;
size();
show(location.hash.slice(1) || 'geral');
window.__ready = true;
