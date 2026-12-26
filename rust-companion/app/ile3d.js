// L'île du serveur en 3D, dessinée en WebGL2 pur à partir du vrai relief. Une image n'est calculée que si quelque chose bouge :
// sans action pendant quelques secondes, plus rien ne tourne et la carte graphique reste libre pour le jeu.
import { NUANCES, source } from './ile-nuances.js';
import { arbres, bruit, herbe, pylone, rochers } from './ile-formes.js';
import { metres, SANS_EAU } from './carte-relief.js';

const UNITES = ['tH', 'tN', 'tO', 'tSol', 'tMat', 'tBruit', 'tCalque', 'tP'], FEUILLE = 32, OMBRE = 2048, OEIL = 1.6;
const borne = (v, a, b) => Math.min(b, Math.max(a, v)), doux = t => t * t * (3 - 2 * t), mix = (a, b, t) => a + (b - a) * t;
const tour = a => a - 2 * Math.PI * Math.round(a / (2 * Math.PI));
const hash = (i, j, k) => { let a = Math.imul(Math.imul(i, 374761393) + Math.imul(j, 668265263) + Math.imul(k, 1274126177) ^ 0x5bd1e995, 1540483477); a = Math.imul(a ^ a >>> 15, 2246822519); return ((a ^ a >>> 13) >>> 0) / 4294967296; };

// Lumière selon la hauteur du soleil : [hauteur, zénith, horizon, lumière directe, rebond, exposition].
const LUMIERES = [
  [-.35, [.006, .011, .03], [.014, .023, .05], [.1, .145, .25], [.006, .007, .01], 1.9], [-.12, [.011, .02, .058], [.07, .05, .085], [.05, .07, .12], [.008, .008, .012], 1.7],
  [-.05, [.03, .055, .15], [.42, .17, .13], [0, 0, 0], [.014, .012, .016], 1.35], [.04, [.08, .14, .34], [1.05, .46, .19], [1.7, .6, .18], [.05, .036, .03], 1.05],
  [.2, [.1, .22, .5], [.86, .62, .43], [2.5, 1.52, .8], [.075, .062, .048], .84], [.5, [.1, .27, .65], [.46, .65, .85], [2.5, 2.15, 1.72], [.09, .085, .066], .74], [1, [.085, .25, .63], [.43, .63, .86], [2.5, 2.28, 2.0], [.095, .09, .072], .72],
];
function lumiere(heure) {
  const a = (heure - 6) / 14 * Math.PI, y = heure > 6 && heure < 20 ? Math.sin(a) * .92 : -Math.sin((heure + (heure < 6 ? 24 : 0) - 20) / 10 * Math.PI) * .6, l = LUMIERES;
  let k = 0; while (k < l.length - 2 && y > l[k + 1][0]) k++;
  const t = borne((y - l[k][0]) / (l[k + 1][0] - l[k][0]), 0, 1), v = i => l[k][i].map((x, q) => mix(x, l[k + 1][i][q], t)), jour = y > -.05;
  // La lune prend le relais quand la lumière du soleil est à zéro : le changement ne se voit pas.
  const az = jour ? (heure - 13) / 14 * Math.PI : .9, d = jour ? [-Math.sin(az), Math.max(y, .02) * 1.25, -Math.cos(az) * .75] : [.45, .62, -.55], n = Math.hypot(...d);
  return { dir: d.map(x => x / n), jour: jour ? 1 : 0, haut: v(1), loin: v(2), lum: v(3), bas: v(4), expo: mix(l[k][5], l[k + 1][5], t) };
}

export async function creerIle(canvas, carte, { relief, leger = false, calme = false, surVue = () => {}, surClic = () => {}, surPanne = () => {} } = {}) {
  const gl = canvas.getContext('webgl2', { antialias: true, alpha: false, powerPreference: 'high-performance' });
  if (!gl) throw new Error("Cet appareil n'affiche pas la 3D. La carte à plat, elle, fonctionne.");
  const { n, m, taille, h, eau, mat, rocs } = relief, D2 = taille / 2, maille = taille / n;
  const alt = (x, z) => { const a = borne((x / taille + .5) * n, 0, n - 1e-6), b = borne((z / taille + .5) * n, 0, n - 1e-6), i = a | 0, j = b | 0, u = a - i, v = b - j, k = j * (n + 1) + i; return metres((h[k] * (1 - u) + h[k + 1] * u) * (1 - v) + (h[k + n + 1] * (1 - u) + h[k + n + 2] * u) * v); };
  const caseMat = (x, z) => Math.floor(borne(z / taille + .5, 0, .99999) * m) * m + Math.floor(borne(x / taille + .5, 0, .99999) * m);
  const niveauEau = (x, z) => { const e = Math.max(Math.abs(x), Math.abs(z)) < D2 ? eau[caseMat(x, z)] : SANS_EAU; return e === SANS_EAU ? 0 : Math.max(0, metres(e)); };
  let mort = false;

  /* ---------- Programmes, textures, tampons ---------- */
  const programme = (nom, paire) => {
    const p = gl.createProgram(), u = {};
    source(paire || NUANCES[nom]).forEach((s, i) => { const o = gl.createShader(i ? gl.FRAGMENT_SHADER : gl.VERTEX_SHADER); gl.shaderSource(o, s); gl.compileShader(o); gl.attachShader(p, o); p[i] = o; });
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) { console.error(nom, gl.getProgramInfoLog(p), gl.getShaderInfoLog(p[0]), gl.getShaderInfoLog(p[1])); throw new Error("La 3D n'a pas pu démarrer sur cet appareil."); }
    gl.uniformBlockBinding(p, gl.getUniformBlockIndex(p, 'Cadre'), 0); gl.useProgram(p);
    UNITES.forEach((t, i) => { const l = gl.getUniformLocation(p, t); if (l) gl.uniform1i(l, i); });
    return { p, u: k => k in u ? u[k] : u[k] = gl.getUniformLocation(p, k) };
  };
  const P = Object.fromEntries(Object.keys(NUANCES).map(k => [k, programme(k)]));
  const PO = Object.fromEntries(['arbres', 'rochers', 'solide'].map(k => [k, programme(k, [NUANCES[k][0], 'void main(){}'])]));   // profondeur seule, pour les ombres
  gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
  const T = {}, aniso = gl.getExtension('EXT_texture_filter_anisotropic');
  const texture = (nom, { interne, l, format = gl.RGBA, type = gl.UNSIGNED_BYTE, px = null, image, filtre = gl.LINEAR, mips, repete }) => {
    gl.activeTexture(gl.TEXTURE0 + UNITES.indexOf(nom));
    if (T[nom]) gl.deleteTexture(T[nom]);
    gl.bindTexture(gl.TEXTURE_2D, T[nom] = gl.createTexture());
    if (image) { gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true); gl.texImage2D(gl.TEXTURE_2D, 0, interne, format, type, image); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); } else gl.texImage2D(gl.TEXTURE_2D, 0, interne, l, l, 0, format, type, px);
    const par = (k, v) => gl.texParameteri(gl.TEXTURE_2D, k, v), bord = repete ? gl.REPEAT : gl.CLAMP_TO_EDGE;
    par(gl.TEXTURE_WRAP_S, bord); par(gl.TEXTURE_WRAP_T, bord); par(gl.TEXTURE_MAG_FILTER, filtre); par(gl.TEXTURE_MIN_FILTER, mips ? gl.LINEAR_MIPMAP_LINEAR : filtre);
    if (mips && px || image) gl.generateMipmap(gl.TEXTURE_2D);
    if (mips && aniso) gl.texParameterf(gl.TEXTURE_2D, aniso.TEXTURE_MAX_ANISOTROPY_EXT, leger ? 2 : 6);
    return T[nom];
  };
  texture('tH', { interne: gl.R16I, l: n + 1, format: gl.RED_INTEGER, type: gl.SHORT, px: h, filtre: gl.NEAREST });
  texture('tMat', { interne: gl.RGBA8, l: m, px: mat, mips: true });
  texture('tBruit', { interne: gl.RGBA8, l: 256, px: bruit(), mips: true, repete: true });
  texture('tN', { interne: gl.RGBA8, l: n, mips: true });
  texture('tO', { interne: gl.RGBA8, l: leger ? 1024 : 2048 });
  texture('tCalque', { interne: gl.RGBA8, l: 1, px: new Uint8Array(4) });
  texture('tP', { interne: gl.DEPTH_COMPONENT24, l: OMBRE, format: gl.DEPTH_COMPONENT, type: gl.UNSIGNED_INT });
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL);
  {
    // De loin, les routes sont peintes sur le sol ; de près, de vrais rubans prennent le relais.
    const c = document.createElement('canvas'), g = c.getContext('2d'), b = await createImageBitmap(carte.images.sol), l = c.width = c.height = !leger && gl.getParameter(gl.MAX_TEXTURE_SIZE) >= 8192 ? 4096 : 2048;
    g.imageSmoothingQuality = 'high'; g.drawImage(b, 0, 0, l, l); g.lineJoin = g.lineCap = 'round';
    for (const [k, couleur] of [['rail', () => '#5b544a'], ['route', w => w > 6 ? '#454643' : '#7d684c']]) for (const [w, pts] of carte.traces[k] || []) { g.strokeStyle = couleur(w); g.lineWidth = Math.max(1.6, w * l / taille); g.beginPath(); for (const [x, z] of pts) g.lineTo((x / taille + .5) * l, (.5 - z / taille) * l); g.stroke(); }
    texture('tSol', { interne: gl.SRGB8_ALPHA8, image: c, mips: true });
  }
  const tampon = (d, cible = gl.ARRAY_BUFFER, u = gl.STATIC_DRAW) => { const b = gl.createBuffer(); gl.bindBuffer(cible, b); gl.bufferData(cible, d, u); return b; };
  const attr = (l, c, type, norme, pas, o, div = 0) => { gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, c, type, norme, pas, o); gl.vertexAttribDivisor(l, div); };
  const vao = fn => { const v = gl.createVertexArray(); gl.bindVertexArray(v); fn(); gl.bindVertexArray(null); return v; };
  const cadre = new Float32Array(64), ubo = tampon(cadre, gl.UNIFORM_BUFFER, gl.DYNAMIC_DRAW), vide = gl.createVertexArray(), fb = gl.createFramebuffer();
  gl.bindBufferBase(gl.UNIFORM_BUFFER, 0, ubo);
  const versTexture = (nom, l, prog) => { gl.bindFramebuffer(gl.FRAMEBUFFER, fb); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, T[nom], 0); gl.viewport(0, 0, l, l); gl.disable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.useProgram(prog.p); gl.bindVertexArray(vide); gl.drawArrays(gl.TRIANGLES, 0, 3); gl.bindFramebuffer(gl.FRAMEBUFFER, null); };

  /* ---------- Terrain : carrés de plus en plus grands avec la distance ---------- */
  const N0 = n / FEUILLE, etages = Math.log2(N0), haut = [], bas = [];
  for (let l = 0; l <= etages; l++) {
    const c = N0 >> l, H = haut[l] = new Float32Array(c * c), B = bas[l] = new Float32Array(c * c);
    for (let j = 0; j < c; j++) for (let i = 0; i < c; i++) {
      let a = 1e9, b = -1e9;
      if (!l) for (let y = 0; y <= FEUILLE; y++) for (let x = 0, k = (j * FEUILLE + y) * (n + 1) + i * FEUILLE; x <= FEUILLE; x++, k++) { a = Math.min(a, h[k]); b = Math.max(b, h[k]); }
      else for (let q = 0; q < 4; q++) { const k = (j * 2 + (q >> 1)) * c * 2 + i * 2 + (q & 1); a = Math.min(a, bas[l - 1][k]); b = Math.max(b, haut[l - 1][k]); }
      B[j * c + i] = l ? a : metres(a); H[j * c + i] = l ? b : metres(b);
    }
  }
  const grille = new Float32Array((FEUILLE + 1) ** 2 * 2), idx = [];
  for (let j = 0, k = 0; j <= FEUILLE; j++) for (let i = 0; i <= FEUILLE; i++) { grille[k++] = i; grille[k++] = j; }
  for (let q = 0; q < 4; q++) for (let j = 0; j < 16; j++) for (let i = 0; i < 16; i++) { const a = (j + (q >> 1) * 16) * 33 + i + (q & 1) * 16; idx.push(a, a + 1, a + 34, a, a + 34, a + 33); }
  const bCarres = tampon(4096, gl.ARRAY_BUFFER, gl.DYNAMIC_DRAW), vTerrain = vao(() => { gl.bindBuffer(gl.ARRAY_BUFFER, tampon(grille)); attr(0, 2, gl.FLOAT, false, 0, 0); gl.bindBuffer(gl.ARRAY_BUFFER, bCarres); attr(1, 4, gl.FLOAT, false, 16, 0, 1); tampon(new Uint16Array(idx), gl.ELEMENT_ARRAY_BUFFER); });
  const portee = [...Array(etages + 1)].map((_, l) => l === etages ? 1e9 : FEUILLE * maille * (leger ? 2.1 : 2.8) * 2 ** l);
  let plans = [], oeil = [0, 0, 0], listes = [];
  const visible = (x0, y0, z0, x1, y1, z1) => { for (const [a, b, c, d] of plans) if (a * (a > 0 ? x1 : x0) + b * (b > 0 ? y1 : y0) + c * (c > 0 ? z1 : z0) + d < 0) return false; return true; };
  const loinDe = (x0, y0, z0, x1, y1, z1) => Math.hypot(oeil[0] - borne(oeil[0], x0, x1), oeil[1] - borne(oeil[1], y0, y1), oeil[2] - borne(oeil[2], z0, z1));
  const choisirCarres = () => {
    listes = [[], [], [], [], []];
    const boite = (l, i, j) => { const c = FEUILLE * maille * 2 ** l, k = j * (N0 >> l) + i; return [i * c - D2, bas[l][k], j * c - D2, (i + 1) * c - D2, haut[l][k], (j + 1) * c - D2]; };
    const poser = (q, l, i, j) => listes[q].push(i * FEUILLE << l, j * FEUILLE << l, 1 << l, portee[l]);
    const visite = (l, i, j) => {
      const b = boite(l, i, j);
      if (!visible(...b)) return;
      if (!l || loinDe(...b) > portee[l - 1]) return poser(0, l, i, j);
      for (let q = 0; q < 4; q++) { const x = i * 2 + (q & 1), y = j * 2 + (q >> 1), e = boite(l - 1, x, y); loinDe(...e) <= portee[l - 1] ? visite(l - 1, x, y) : visible(...e) && poser(q + 1, l, i, j); }
    };
    visite(etages, 0, 0);
  };
  const dessinerCarres = () => {
    gl.bindVertexArray(vTerrain); gl.bindBuffer(gl.ARRAY_BUFFER, bCarres);
    const tout = new Float32Array(listes.flat()); gl.bufferData(gl.ARRAY_BUFFER, tout, gl.DYNAMIC_DRAW);
    let o = 0; listes.forEach((l, q) => { const c = l.length / 4; if (c) { attr(1, 4, gl.FLOAT, false, 16, o * 16, 1); gl.drawElementsInstanced(gl.TRIANGLES, q ? 1536 : 6144, gl.UNSIGNED_SHORT, q ? (q - 1) * 3072 : 0, c); } o += c; });
  };

  /* ---------- Eau douce : une maille par case mouillée ---------- */
  const lac = { v: [], i: [] };
  {
    const id = new Int32Array((m + 1) ** 2).fill(-1), mouille = (i, j) => i >= 0 && j >= 0 && i < m && j < m && eau[j * m + i] !== SANS_EAU;
    const coin = (i, j) => { const k = j * (m + 1) + i; if (id[k] < 0) { let s = 0, c = 0; for (let q = 0; q < 4; q++) { const a = i - (q & 1), b = j - (q >> 1); if (mouille(a, b)) { s += eau[b * m + a]; c++; } } id[k] = lac.v.length / 3; lac.v.push((i / m - .5) * taille, metres(s / c), (j / m - .5) * taille); } return id[k]; };
    for (let j = 0; j < m; j++) for (let i = 0; i < m; i++) if (mouille(i, j)) { const a = coin(i, j), b = coin(i + 1, j), c = coin(i, j + 1), d = coin(i + 1, j + 1); lac.i.push(a, b, d, a, d, c); }
  }
  const vLac = vao(() => { tampon(new Float32Array(lac.v)); attr(0, 3, gl.FLOAT, false, 0, 0); tampon(new Uint32Array(lac.i), gl.ELEMENT_ARRAY_BUFFER); }), nLac = lac.i.length;

  /* ---------- Forêts : vraies zones, arbres placés au hasard dedans ---------- */
  const F = arbres(), lotsArbres = [], lotsRocs = [];
  let vArbres, vRocs;
  // Mélangés dans leur case (10007 est premier) : de loin, n'en dessiner qu'une partie éclaircit la forêt sans trou.
  const ranger = (paquets, cote, pas, ecrire) => { let o = 0; const lots = []; for (const [k, l] of paquets) { const nb = l.length / pas; let y0 = 1e9, y1 = -1e9; for (let i = 0; i < nb; i++) { const y = ecrire(l, i * 10007 % nb * pas, o + i); y0 = Math.min(y0, y); y1 = Math.max(y1, y); } const [c, s] = [Math.floor(k / 8), k % 8], x = (c % 64) * cote - D2, z = Math.floor(c / 64) * cote - D2; lots.push({ s, o, nb, b: [x - 12, y0 - 14, z - 12, x + cote + 12, y1 + 22, z + cote + 12] }); o += nb; } return lots; };
  {
    const pas = leger ? 13 : 8.3, N = Math.floor(taille / pas), L = new Map(), COTE = 250;
    for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) {
      const x = (i + hash(i, j, 1)) * pas - D2, z = (j + hash(i, j, 2)) * pas - D2, k = caseMat(x, z) * 4;
      if (mat[k + 2] < 128 || mat[k + 3] & 192) continue;
      const c = mat[k + 3] & 7, d = [.45, .84, .72, .78, .95][c], q = hash(i, j, 3) / d, y = alt(x, z);
      if (q > 1 || y < .8 || Math.hypot(alt(x + 3, z) - y, alt(x, z + 3) - y) > 2.6) continue;
      const v = hash(i, j, 4) - .5, w = hash(i, j, 5) - .5, s = c === 0 ? (q < .7 ? 3 : 4) : c === 1 ? (q < .3 + borne((y - 25) / 90, 0, .5) ? 0 : 1) : c === 2 ? (q < .7 ? 0 : 1) : c === 3 ? 0 : q < .72 ? 2 : 1;
      const C = s === 0 ? [[60, 78, 44], [58, 78, 44], [74, 86, 48], [58, 76, 60], [52, 80, 40]][c] : s === 1 ? (c === 2 ? [178 + v * 60, 122 + w * 60, 44] : c === 4 ? [66, 104, 40] : [96 + w * 40, 116, 46]) : s === 2 ? [62, 102, 40] : s === 3 ? [124, 122, 62] : [92, 120, 68];
      const cle = (Math.floor((z + D2) / COTE) * 64 + Math.floor((x + D2) / COTE)) * 8 + s; let l = L.get(cle); if (!l) L.set(cle, l = []);
      l.push(x, y - .15, z, hash(i, j, 6), hash(i, j, 7), c === 3 ? 1 : c === 2 && y > 70 ? .5 : 0, ...C.map(a => borne(a * (1 + v * .34) + w * 12, 0, 255)));
    }
    let total = 0; for (const l of L.values()) total += l.length / 9;
    const b = new ArrayBuffer(total * 20), f = new Float32Array(b), o = new Uint8Array(b);
    lotsArbres.push(...ranger(L, COTE, 9, (l, i, k) => { f.set([l[i], l[i + 1], l[i + 2]], k * 5); o.set([l[i + 3] * 255, l[i + 4] * 255, l[i + 5] * 255, 0, l[i + 6], l[i + 7], l[i + 8], 0], k * 20 + 12); return l[i + 1]; }));
    const bi = tampon(b); vArbres = vao(() => { gl.bindBuffer(gl.ARRAY_BUFFER, tampon(F.sommets)); attr(0, 4, gl.FLOAT, false, 32, 0); attr(1, 4, gl.FLOAT, false, 32, 16); }); vArbres.bi = bi;
  }
  /* ---------- Rochers et falaises : vraies places et vrais angles, tailles approchées ---------- */
  const RO = rochers();
  {
    const L = new Map(), COTE = 500, s = new Int16Array(rocs.length);
    for (let i = 0; i < rocs.length; i += 8) { const g = rocs[i + 7] & 3, k = (Math.floor(borne(rocs[i + 2] / 10 + D2, 0, taille - 1) / COTE) * 64 + Math.floor(borne(rocs[i] / 10 + D2, 0, taille - 1) / COTE)) * 8 + g; let l = L.get(k); if (!l) L.set(k, l = []); for (let q = 0; q < 8; q++) l.push(rocs[i + q]); }
    lotsRocs.push(...ranger(L, COTE, 8, (l, i, k) => { for (let q = 0; q < 8; q++) s[k * 8 + q] = l[i + q]; return l[i + 1] / 10; }));
    const bi = tampon(s); vRocs = vao(() => { gl.bindBuffer(gl.ARRAY_BUFFER, tampon(RO.sommets)); attr(0, 4, gl.FLOAT, false, 32, 0); attr(1, 4, gl.FLOAT, false, 32, 16); }); vRocs.bi = bi;
  }
  const dessinerArbres = ombre => {
    gl.useProgram((ombre ? PO : P).arbres.p); gl.bindVertexArray(vArbres); gl.bindBuffer(gl.ARRAY_BUFFER, vArbres.bi);
    for (const { s, o, nb, b } of lotsArbres) {
      if (!visible(...b)) continue;
      const d = ombre ? 0 : loinDe(...b), pres = d < (leger ? 90 : 210), c = d > 5200 ? 0 : Math.ceil(nb * borne(1.35 - d / 4200, .3, 1)); if (!c) continue;
      const [a, q] = F.debut[s * 2 + (pres ? 0 : 1)]; attr(2, 3, gl.FLOAT, false, 20, o * 20, 1); attr(3, 4, gl.UNSIGNED_BYTE, true, 20, o * 20 + 12, 1); attr(4, 4, gl.UNSIGNED_BYTE, true, 20, o * 20 + 16, 1); gl.drawArraysInstanced(gl.TRIANGLES, a, q, c);
    }
  };
  const dessinerRocs = ombre => {
    gl.useProgram((ombre ? PO : P).rochers.p); gl.bindVertexArray(vRocs); gl.bindBuffer(gl.ARRAY_BUFFER, vRocs.bi);
    for (const { s, o, nb, b } of lotsRocs) {
      if (!visible(...b)) continue;
      const d = loinDe(...b); if (d > (s ? 6500 : leger ? 500 : 1400)) continue;
      const [a, q] = RO.debut[(s === 0 ? 0 : 2) + (d < 40 && !leger && !ombre ? 0 : 1)]; attr(2, 3, gl.SHORT, false, 16, o * 16, 1); attr(3, 3, gl.SHORT, false, 16, o * 16 + 6, 1); attr(4, 2, gl.SHORT, false, 16, o * 16 + 12, 1); gl.drawArraysInstanced(gl.TRIANGLES, a, q, nb);
    }
  };

  /* ---------- Herbe autour du marcheur, routes, pylônes ---------- */
  // Deux tapis : serré et détaillé autour des pieds, plus simple au-delà.
  const herbes = (leger ? [[70, .3, herbe(3)], [90, .7, herbe(4, 1)]] : [[120, .23, herbe(5)], [170, .55, herbe(5, 1)]]).map(([g, c, t]) => ({ g, c, nb: t.length / 4, v: vao(() => { tampon(t); attr(0, 4, gl.FLOAT, false, 16, 0); }) }));
  const rubans = { v: [], i: [] };
  for (const k of ['route', 'rail']) for (const [w, pts] of carte.traces[k] || []) {
    let s = 0; const debut = rubans.v.length / 6, S = [];
    for (let q = 0; q < pts.length - 1; q++) { const [ax, az] = pts[q], [bx, bz] = pts[q + 1], l = Math.hypot(bx - ax, bz - az), c = Math.max(1, Math.round(l / 4)); for (let e = 0; e < c; e++) S.push([mix(ax, bx, e / c), mix(az, bz, e / c)]); if (q === pts.length - 2) S.push([bx, bz]); }
    S.forEach(([x, z], q) => { const a = S[Math.max(0, q - 1)], b = S[Math.min(S.length - 1, q + 1)], l = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1, nx = (b[1] - a[1]) / l, nz = -(b[0] - a[0]) / l; if (q) s += Math.hypot(x - S[q - 1][0], z - S[q - 1][1]); for (const c of [-1, 0, 1]) { const X = x + nx * c * w / 2, Z = z + nz * c * w / 2; rubans.v.push(X, alt(X, Z) + .13, Z, c, s, k === 'rail' ? -1 : w); } if (q) { const v = debut + q * 3; rubans.i.push(v - 3, v - 2, v, v - 2, v + 1, v, v - 2, v - 1, v + 1, v - 1, v + 2, v + 1); } });
  }
  const vRoutes = vao(() => { tampon(new Float32Array(rubans.v)); attr(0, 3, gl.FLOAT, false, 24, 0); attr(1, 3, gl.FLOAT, false, 24, 12); tampon(new Uint32Array(rubans.i), gl.ELEMENT_ARRAY_BUFFER); }), nRoutes = rubans.i.length;

  // Traits : [ax, ay, az, bx, by, bz, largeur en m, largeur mini en px, motif] + couleur.
  const coin = tampon(new Float32Array([-1, 0, 1, 0, -1, 1, 1, 1])), traits = {};
  const tracer = (nom, l, options = {}) => {
    const b = new ArrayBuffer(l.length * 40), f = new Float32Array(b), o = new Uint8Array(b);
    l.forEach((t, i) => { f.set(t[0], i * 10); f.set(t[1], i * 10 + 3); f.set(t[2], i * 10 + 6); o.set(t[3], i * 40 + 36); });
    const g = traits[nom] ??= { b: gl.createBuffer(), vu: true }; Object.assign(g, options, { nb: l.length });
    gl.bindBuffer(gl.ARRAY_BUFFER, g.b); gl.bufferData(gl.ARRAY_BUFFER, b, gl.DYNAMIC_DRAW);
    g.v ??= vao(() => { gl.bindBuffer(gl.ARRAY_BUFFER, coin); attr(0, 2, gl.FLOAT, false, 0, 0); gl.bindBuffer(gl.ARRAY_BUFFER, g.b); attr(1, 3, gl.FLOAT, false, 40, 0, 1); attr(2, 3, gl.FLOAT, false, 40, 12, 1); attr(3, 3, gl.FLOAT, false, 40, 24, 1); attr(4, 4, gl.UNSIGNED_BYTE, true, 40, 36, 1); });
  };
  const rgb = (c, a = 1) => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16)).concat(Math.round(a * 255));
  const solides = [];
  {
    const S = [], Pyl = (carte.pylones || []).map(([x, y, z, a]) => ({ x, z, bras: pylone(S, x, y, z, a * Math.PI / 180) })), cables = [];
    for (const [, pts] of carte.traces.ligne || []) {
      const le = [], cumul = [0]; for (let q = 1; q < pts.length; q++) cumul.push(cumul[q - 1] + Math.hypot(pts[q][0] - pts[q - 1][0], pts[q][1] - pts[q - 1][1]));
      for (const p of Pyl) { let best = 25, t = null; for (let q = 1; q < pts.length; q++) { const [ax, az] = pts[q - 1], dx = pts[q][0] - ax, dz = pts[q][1] - az, l2 = dx * dx + dz * dz || 1, k = borne(((p.x - ax) * dx + (p.z - az) * dz) / l2, 0, 1), d = Math.hypot(p.x - ax - dx * k, p.z - az - dz * k); if (d < best) { best = d; t = cumul[q - 1] + k * Math.sqrt(l2); } } if (t !== null) le.push([t, p]); }
      le.sort((a, b) => a[0] - b[0]);
      for (let q = 1; q < le.length; q++) {
        const A = le[q - 1][1].bras; let B = le[q][1].bras; const l = Math.hypot(A[0][0] - B[0][0], A[0][2] - B[0][2]); if (l > 700) continue;
        if (Math.hypot(A[0][0] - B[1][0], A[0][2] - B[1][2]) + Math.hypot(A[1][0] - B[0][0], A[1][2] - B[0][2]) < l + Math.hypot(A[1][0] - B[1][0], A[1][2] - B[1][2])) B = [B[1], B[0], B[3], B[2]];
        for (let c = 0; c < 4; c++) { const pt = t => [mix(A[c][0], B[c][0], t), mix(A[c][1], B[c][1], t) - 4 * t * (1 - t) * l * .035, mix(A[c][2], B[c][2], t)]; for (let e = 0; e < 10; e++) cables.push([pt(e / 10), pt((e + 1) / 10), [.03, .45, 0], [18, 20, 20, 190]]); }
      }
    }
    if (S.length) solides.push({ v: vao(() => { tampon(new Float32Array(S)); attr(0, 3, gl.FLOAT, false, 36, 0); attr(1, 3, gl.FLOAT, false, 36, 12); attr(2, 3, gl.FLOAT, false, 36, 24); }), nb: S.length / 9, place: [0, 0, 0, 0], portee: 4000 });
    tracer('cables', cables, { loin: 900 });
    const M = carte.metro || { voies: [], gares: [] }, bleu = rgb('#6db1f0'), vif = rgb('#b9f34a');
    tracer('metro', [...M.voies.map(([a, b, c, d]) => [[a, -48, b], [c, -48, d], [3.2, 1.5, 60], bleu]), ...M.gares.map(([x, z]) => [[x, -48, z], [x, Math.max(4, alt(x, z)), z], [2.2, 1, 0], vif]), ...M.gares.map(([x, z]) => [[x - 34, -47, z], [x + 34, -47, z], [16, 3.5, 0], vif])], { vu: false, dessous: 1 });
  }

  /* ---------- Caméra ---------- */
  // Survol : on regarde un point du sol. Marche : on est dedans, les yeux à 1,60 m.
  const cam = { mode: 'survol', x: 0, z: 0, d: taille * 1.3, az: 0, inc: 1.55, sol: 0, px: 0, py: 0, pz: 0, vy: 0, regard: 0, pas: 0 }, but = { x: 0, z: 0, d: taille * 1.3, az: 0, inc: 1.55 };
  let vol = null, suivi = null, heure = 9.5, L = lumiere(heure), ombresAJour = false, grilleVue = 0, forceCalque = 0, rayonX = 0, rayonXBut = 0, img = 0, dernier = 0, eveille = 0, derive = false, echelle = Math.min(devicePixelRatio || 1, leger ? 1.5 : 2), moyenne = 16, focale = 1, vite = 1, dx = 0, dy = 0, tempsEau = 0;
  const maxEchelle = echelle, touches = new Set(), manche = [0, 0];
  const pose = c => { if (c.mode === 'marche') return { E: [c.px, c.py, c.pz], az: c.az, p: c.regard }; const k = Math.cos(c.inc) * c.d; return { E: [c.x - Math.sin(c.az) * k, c.sol + Math.sin(c.inc) * c.d, c.z - Math.cos(c.az) * k], az: c.az, p: -c.inc }; };
  const solCible = (x, z) => Math.max(0, alt(borne(x, -D2, D2), borne(z, -D2, D2)));
  const limiter = b => { b.x = borne(b.x, -D2 * 1.1, D2 * 1.1); b.z = borne(b.z, -D2 * 1.1, D2 * 1.1); b.d = borne(b.d, 9, taille * 1.7); b.inc = borne(b.inc, .06, 1.5705); };
  const eveil = (ms = 5000) => { eveille = Math.max(eveille, performance.now() + ms); demander(); };
  const demander = () => { if (!img && !mort) img = requestAnimationFrame(trame); };

  function avancer(dt, t) {
    if (vol) {
      const k = doux(borne((t - vol.t) / vol.duree, 0, 1));
      if (vol.survol) { const a = vol.de, b = vol.vers; cam.x = mix(a.x, b.x, k); cam.z = mix(a.z, b.z, k); cam.d = Math.exp(mix(Math.log(a.d), Math.log(b.d), k)) * (1 + vol.bosse * Math.sin(k * Math.PI)); cam.az = a.az + tour(b.az - a.az) * k; cam.inc = mix(a.inc, b.inc, k); cam.sol = mix(a.sol, solCible(b.x, b.z), k); }
      if (k >= 1) { const f = vol; vol = null; f.fin?.(); if (f.survol) Object.assign(but, { x: cam.x, z: cam.z, d: cam.d, az: cam.az, inc: cam.inc }); }
      return true;
    }
    const av = (touches.has('KeyW') || touches.has('ArrowUp')) - (touches.has('KeyS') || touches.has('ArrowDown')) - manche[1], co = (touches.has('KeyD') || touches.has('ArrowRight')) - (touches.has('KeyA') || touches.has('ArrowLeft')) + manche[0], S = Math.sin(cam.az), C = Math.cos(cam.az);
    if (cam.mode === 'marche') {
      const f = Math.min(1, Math.hypot(av, co)), v = (touches.has('ShiftLeft') || Math.hypot(...manche) > .9 ? 5.5 : 2.8) * vite * f, l = Math.hypot(av, co) || 1, dx = (S * av + C * co) / l * v * dt, dz = (C * av - S * co) / l * v * dt, ici = alt(cam.px, cam.pz);
      // On ne grimpe pas un mur : au-delà d'une pente de 55°, on glisse le long.
      const libre = (x, z) => Math.max(Math.abs(x), Math.abs(z)) < D2 * 1.05 && (alt(x, z) - ici) / (Math.hypot(x - cam.px, z - cam.pz) || 1) < 1.45;
      if (libre(cam.px + dx, cam.pz + dz)) { cam.px += dx; cam.pz += dz; } else if (libre(cam.px + dx, cam.pz)) cam.px += dx; else if (libre(cam.px, cam.pz + dz)) cam.pz += dz;
      const sol = Math.max(alt(cam.px, cam.pz) + OEIL, niveauEau(cam.px, cam.pz) + .32);
      if (cam.vy || cam.py > sol + .7) { cam.vy -= 9.8 * dt; cam.py += cam.vy * dt; if (cam.py <= sol) { cam.py = sol; cam.vy = 0; } } else cam.py = mix(cam.py, sol + (calme ? 0 : Math.sin(cam.pas * 1.9) * .035 * f), 1 - Math.exp(-dt * 16));
      cam.pas += v * dt / Math.max(1, vite * .5);
      return f > 0 || !!cam.vy;
    }
    if (av || co) { const v = cam.d * .75 * dt; but.x += (S * av + C * co) * v; but.z += (C * av - S * co) * v; }
    const tr = touches.has('KeyE') - touches.has('KeyQ'), zo = touches.has('PageDown') - touches.has('PageUp'); but.az += tr * dt * 1.3; but.d *= Math.exp(zo * dt * 1.4);
    if (derive) but.az += dt * .035;
    if (suivi) {
      const { pts, v } = suivi, bout = pts.at(-1)[3], ici = s => { let a = 0, b = pts.length - 1; while (b - a > 1) { const c = a + b >> 1; pts[c][3] <= s ? a = c : b = c; } const k = borne((s - pts[a][3]) / (pts[b][3] - pts[a][3] || 1), 0, 1); return [mix(pts[a][0], pts[b][0], k), mix(pts[a][2], pts[b][2], k)]; };
      suivi.s = Math.min(bout, suivi.s + v * dt); const p = ici(suivi.s), q = ici(Math.min(bout, suivi.s + 90)), r = ici(Math.max(0, suivi.s - 50));
      Object.assign(but, { x: p[0], z: p[1], d: 190, inc: .36 }); but.az += tour(Math.atan2(q[0] - r[0], q[1] - r[1]) - but.az) * (1 - Math.exp(-dt * 1.6)); suivi.pas?.(suivi.s);
      if (suivi.s >= bout) { const f = suivi.fin; suivi = null; f?.(); }
    }
    limiter(but);
    const k = 1 - Math.exp(-dt * 11); let bouge = derive || suivi || av || co || tr || zo;
    for (const c of ['x', 'z', 'd', 'az', 'inc']) { const e = (but[c] - cam[c]) * k; if (Math.abs(e) > (c === 'az' || c === 'inc' ? 1e-5 : cam.d * 1e-5)) bouge = true; cam[c] += e; }
    cam.sol = mix(cam.sol, solCible(cam.x, cam.z), 1 - Math.exp(-dt * 5));
    return !!bouge;
  }

  /* ---------- Une image ---------- */
  let centreX = 0, centreY = 0, V = { E: [0, 0, 0], az: 0, p: -1 }, f = [0, 0, 1], r = [1, 0, 0], u = [0, 1, 0], fx = 1, fy = 1, larg = 1, haute = 1;
  // ox, oy : décalage du centre de l'image, pour que l'île reste au milieu de la place libre entre les panneaux.
  const matrice = (E, r, u, f, sx, sy, a, b, persp, ox = 0, oy = 0) => { const d = v => -(v[0] * E[0] + v[1] * E[1] + v[2] * E[2]), l = [[...r.map((x, i) => x * sx + f[i] * ox), d(r) * sx + d(f) * ox], [...u.map((x, i) => x * sy + f[i] * oy), d(u) * sy + d(f) * oy], [...f.map(x => x * a), d(f) * a + b], persp ? [...f, d(f)] : [0, 0, 0, 1]], o = []; for (let c = 0; c < 4; c++) for (let k = 0; k < 4; k++) o.push(l[k][c]); return o; };
  const plansDe = M => [[1, 0], [-1, 0], [1, 1], [-1, 1], [1, 2], [-1, 2]].map(([s, k]) => [0, 1, 2, 3].map(c => M[c * 4 + 3] + s * M[c * 4 + k]));
  const envoyer = () => { gl.bindBuffer(gl.UNIFORM_BUFFER, ubo); gl.bufferSubData(gl.UNIFORM_BUFFER, 0, cadre); };

  function dessiner() {
    larg = canvas.clientWidth; haute = canvas.clientHeight; if (!larg || !haute) return;
    const w = Math.round(larg * echelle), H = Math.round(haute * echelle); if (canvas.width !== w || canvas.height !== H) { canvas.width = w; canvas.height = H; }
    if (vol && !vol.survol) { const k = doux(borne((performance.now() - vol.t) / vol.duree, 0, 1)), a = vol.de, b = vol.vers; V = { E: a.E.map((x, i) => mix(x, b.E[i], i === 1 ? k * k * (3 - 2 * k) : k)), az: a.az + tour(b.az - a.az) * k, p: mix(a.p, b.p, k * k) }; V.E[1] = Math.max(V.E[1], alt(V.E[0], V.E[2]) + 1.4); }
    else { V = pose(cam); if (cam.mode === 'survol') V.E[1] = Math.max(V.E[1], solCible(V.E[0], V.E[2]) + 2.5); }
    oeil = V.E; const sa = Math.sin(V.az), ca = Math.cos(V.az), sp = Math.sin(V.p), cp = Math.cos(V.p); f = [sa * cp, sp, ca * cp]; r = [ca, 0, -sa]; u = [-sa * sp, cp, -ca * sp];
    const marche = cam.mode === 'marche' || vol && !vol.survol, auSol = Math.max(1, oeil[1] - solCible(oeil[0], oeil[2]));
    fy = 1 / Math.tan((marche ? 1.22 : .72) / 2 * (larg < haute ? 1.25 : 1)); fx = fy * haute / larg; focale = fy * H / 2;
    const zn = marche ? .13 : borne(auSol * .12, .3, 60), zf = 42000, a = (zf + zn) / (zf - zn), b = -2 * zf * zn / (zf - zn), ox = marche ? 0 : dx, oy = marche ? 0 : dy, M = matrice(oeil, r, u, f, fx, fy, a, b, true, ox, oy);
    centreX = ox; centreY = oy;
    // Ombres précises autour de ce qu'on regarde, quand on est assez près.
    const D = marche ? 95 : borne(cam.d * .62, 40, 520), presActif = L.dir[1] > .05 && (marche || cam.d < 1100), centre = marche ? oeil.map((x, i) => x + f[i] * (i === 1 ? 0 : D * .72)) : [cam.x, cam.sol, cam.z], lf = L.dir.map(x => -x), lr = (q => q.map(x => x / Math.hypot(...q)))([lf[2], 0, -lf[0]]), lu = [lf[1] * lr[2] - lf[2] * lr[1], lf[2] * lr[0] - lf[0] * lr[2], lf[0] * lr[1] - lf[1] * lr[0]];
    for (const q of [lr, lu]) { const g = 2 * D / OMBRE, k = centre[0] * q[0] + centre[1] * q[1] + centre[2] * q[2], e = Math.round(k / g) * g - k; for (let i = 0; i < 3; i++) centre[i] += q[i] * e; }
    const Mo = matrice(centre, lr, lu, lf, 1 / D, 1 / D, 1 / (D * 2 + 260), 0, false);
    const brume = marche ? 1.7e-4 : mix(1.5e-4, 4.6e-5, borne(auSol / 1500, 0, 1));
    cadre.set(M, 0); cadre.set(Mo, 16); cadre.set([...oeil, taille, ...L.dir, L.jour, ...L.lum, L.expo, ...L.haut, brume, ...L.loin, tempsEau, ...L.bas, n, presActif ? 1 : 0, forceCalque, grilleVue, 0, 0, 0, rayonX, 0], 32);
    if (!ombresAJour) { envoyer(); versTexture('tO', leger ? 1024 : 2048, P.ombres); ombresAJour = true; }
    if (presActif) {
      cadre.set(Mo, 0); cadre[56] = 0; envoyer(); plans = plansDe(Mo);
      gl.bindFramebuffer(gl.FRAMEBUFFER, fbOmbre); gl.viewport(0, 0, OMBRE, OMBRE); gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.depthFunc(gl.LEQUAL); gl.clear(gl.DEPTH_BUFFER_BIT); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(2, 3);
      if (rayonX < .5) { dessinerArbres(true); dessinerRocs(true); } dessinerSolides(true); gl.disable(gl.POLYGON_OFFSET_FILL); gl.bindFramebuffer(gl.FRAMEBUFFER, null);
      cadre.set(M, 0); cadre[56] = 1;
    }
    envoyer(); plans = plansDe(M);
    gl.viewport(0, 0, w, H); gl.enable(gl.DEPTH_TEST); gl.depthFunc(gl.LEQUAL); gl.depthMask(true); gl.disable(gl.BLEND); gl.clear(gl.DEPTH_BUFFER_BIT | gl.COLOR_BUFFER_BIT);
    choisirCarres(); gl.useProgram(P.terrain.p); dessinerCarres();
    if (rayonX < .5) { dessinerRocs(); dessinerArbres(); }
    dessinerSolides();
    if ((marche || cam.d < 130) && rayonX < .5) { gl.useProgram(P.herbe.p); for (const q of herbes) { gl.uniform2f(P.herbe.u('champ'), q.g, q.c); gl.bindVertexArray(q.v); gl.drawArraysInstanced(gl.TRIANGLES, 0, q.nb, q.g ** 2); } }
    gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA); gl.depthMask(false);
    if (nRoutes && auSol < 520 && rayonX < .5) { gl.useProgram(P.routes.p); gl.bindVertexArray(vRoutes); gl.drawElements(gl.TRIANGLES, nRoutes, gl.UNSIGNED_INT, 0); }
    gl.disable(gl.BLEND); gl.useProgram(P.ciel.p); gl.uniformMatrix4fv(P.ciel.u('inv'), false, [r[0] / fx, r[1] / fx, r[2] / fx, 0, u[0] / fy, u[1] / fy, u[2] / fy, 0, 0, 0, 0, 0, ...[0, 1, 2].map(i => f[i] + oeil[i] - r[i] * ox / fx - u[i] * oy / fy), 1]); gl.bindVertexArray(vide); gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.enable(gl.BLEND); gl.depthMask(true);
    if (nLac) { gl.useProgram(P.nappe.p); gl.uniform1f(P.nappe.u('nappe'), 1); gl.bindVertexArray(vLac); gl.drawElements(gl.TRIANGLES, nLac, gl.UNSIGNED_INT, 0); }
    gl.useProgram(P.mer.p); gl.uniform1f(P.mer.u('nappe'), 0); gl.bindVertexArray(vide); gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
    gl.depthMask(false); gl.useProgram(P.traits.p); gl.uniform3f(P.traits.u('ecran'), w / 2, H / 2, focale);
    for (const g of Object.values(traits)) {
      if (!g.nb || !g.vu || g.loin && auSol > g.loin) continue;
      gl.bindVertexArray(g.v);
      if (g.dessous) { gl.depthFunc(gl.GREATER); gl.uniform1f(P.traits.u('force'), g.dessous); gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, g.nb); gl.depthFunc(gl.LEQUAL); }
      gl.uniform1f(P.traits.u('force'), g.loin ? borne(2 - 2 * auSol / g.loin, 0, 1) : 1); gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, g.nb);
    }
    gl.depthMask(true); gl.bindVertexArray(null);
    surVue(api);
  }
  function dessinerSolides(ombre) { const Q = (ombre ? PO : P).solide; gl.useProgram(Q.p); for (const s of solides) { if (Math.hypot(oeil[0] - s.place[0], oeil[2] - s.place[2]) > (s.portee || 1e9) && s.place[0]) continue; gl.uniform4f(Q.u('place'), ...s.place); if (!ombre) gl.uniform1f(Q.u('eclat'), s.eclat || 0); gl.vertexAttrib1f(3, 8); gl.bindVertexArray(s.v); gl.drawArrays(gl.TRIANGLES, 0, s.nb); } }
  const fbOmbre = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, fbOmbre); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, T.tP, 0); gl.drawBuffers([gl.NONE]); gl.readBuffer(gl.NONE); gl.bindFramebuffer(gl.FRAMEBUFFER, null);
  cadre[35] = taille; cadre[55] = n; envoyer(); versTexture('tN', n, P.normales); gl.activeTexture(gl.TEXTURE0 + UNITES.indexOf('tN')); gl.bindTexture(gl.TEXTURE_2D, T.tN); gl.generateMipmap(gl.TEXTURE_2D);

  function trame(t) {
    img = 0; if (mort) return;
    const brut = t - dernier, dt = borne(brut / 1000, .001, .05), suite = brut < 120; dernier = t;
    const bouge = avancer(dt, performance.now()); if (!calme) tempsEau = (tempsEau + dt) % 3600;
    if (Math.abs(rayonXBut - rayonX) > .004) { rayonX += (rayonXBut - rayonX) * (1 - Math.exp(-dt * 6)); eveil(300); } else rayonX = rayonXBut;
    // Si l'appareil peine, on baisse un peu la finesse pendant le mouvement ; l'image fixe reste nette.
    if (suite) { moyenne = mix(moyenne, brut, .06); if (moyenne > 25 && echelle > .7) { echelle *= .9; moyenne = 18; } else if (moyenne < 10 && echelle < maxEchelle) echelle = Math.min(maxEchelle, echelle * 1.06); }
    if (bouge) eveille = Math.max(eveille, performance.now() + 2500);
    const encore = vol || performance.now() < eveille;
    if (!encore) echelle = maxEchelle;
    dessiner();
    if (encore) demander();
  }

  /* ---------- Souris, doigts, clavier ---------- */
  const rayon = (px, py) => { const x = (px / larg * 2 - 1 - centreX) / fx, y = (1 - py / haute * 2 - centreY) / fy, d = f.map((v, i) => v + r[i] * x + u[i] * y), l = Math.hypot(...d); return d.map(v => v / l); };
  const pointer = (px, py) => {
    const d = rayon(px, py); let t = 0, avant = 0;
    for (let i = 0; i < 400; i++) { const y = oeil[1] + d[1] * t, sol = solCible(oeil[0] + d[0] * t, oeil[2] + d[2] * t); if (y <= sol) { for (let k = 0; k < 14; k++) { const q = (avant + t) / 2; oeil[1] + d[1] * q <= solCible(oeil[0] + d[0] * q, oeil[2] + d[2] * q) ? t = q : avant = q; } const x = oeil[0] + d[0] * t, z = oeil[2] + d[2] * t; return Math.max(Math.abs(x), Math.abs(z)) <= D2 ? { x, z, y: solCible(x, z) } : null; } avant = t; t += Math.max(.4, (y - sol) * .5); if (t > 20000 || d[1] >= 0 && y > 600) return null; }
    return null;
  };
  // Toute action de la personne reprend la main sur les mouvements automatiques.
  const arreter = () => { derive = false; if (suivi) { const f = suivi.fin; suivi = null; f?.(); } };
  const doigts = new Map(); let geste = null, mancheId = null;
  const enMarche = () => cam.mode === 'marche' && !vol;
  const regarder = (dx, dy, k = .0023) => { cam.az = tour(cam.az + dx * k); cam.regard = borne(cam.regard - dy * k, -1.5, 1.5); eveil(); };
  const tourner = (dx, dy) => { but.az += dx * .0055; but.inc += dy * .0045; };
  const glisser = (dx, dy) => { const k = 2 * cam.d / (fy * haute), s = dy * k / Math.max(.3, Math.sin(cam.inc)); but.x -= Math.cos(cam.az) * dx * k - Math.sin(cam.az) * s; but.z -= -Math.sin(cam.az) * dx * k - Math.cos(cam.az) * s; };
  const ecoutes = [], sur = (o, k, fn, opt) => { o.addEventListener(k, fn, opt); ecoutes.push(() => o.removeEventListener(k, fn, opt)); };
  sur(canvas, 'pointerdown', e => {
    canvas.focus({ preventScroll: true }); arreter();
    try { canvas.setPointerCapture(e.pointerId); } catch { /* doigt déjà levé */ }
    doigts.set(e.pointerId, [e.offsetX, e.offsetY]); geste = { bouge: doigts.size > 1 ? 99 : 0, bouton: e.button, tourne: e.button || e.ctrlKey || e.shiftKey };
    if (enMarche()) { if (e.pointerType === 'mouse') canvas.requestPointerLock?.()?.catch?.(() => {}); else if (e.offsetX < larg * .42 && mancheId === null) { mancheId = e.pointerId; geste.origine = [e.offsetX, e.offsetY]; } }
    eveil();
  });
  sur(canvas, 'pointermove', e => {
    if (enMarche() && document.pointerLockElement === canvas) return regarder(e.movementX, e.movementY);
    const p = doigts.get(e.pointerId); if (!p) return;
    const q = [e.offsetX, e.offsetY], dx = q[0] - p[0], dy = q[1] - p[1]; doigts.set(e.pointerId, q); if (geste) geste.bouge += Math.abs(dx) + Math.abs(dy);
    if (vol) return;
    if (enMarche()) { if (e.pointerId === mancheId) { const o = geste?.origine || q, a = (q[0] - o[0]) / 46, b = (q[1] - o[1]) / 46, l = Math.max(1, Math.hypot(a, b)); manche[0] = a / l; manche[1] = b / l; eveil(); } else regarder(dx, dy, .0042); return; }
    if (doigts.size === 2) { const o = [...doigts].find(([k]) => k !== e.pointerId)[1], a = Math.hypot(p[0] - o[0], p[1] - o[1]), b = Math.hypot(q[0] - o[0], q[1] - o[1]); if (a > 8 && b > 8) but.d *= a / b; but.az -= tour(Math.atan2(q[1] - o[1], q[0] - o[0]) - Math.atan2(p[1] - o[1], p[0] - o[0])); but.inc += dy * .0022; }
    else geste?.tourne ? tourner(dx, dy) : glisser(dx, dy);
    limiter(but); eveil();
  });
  const lever = e => { if (e.pointerId === mancheId) { mancheId = null; manche[0] = manche[1] = 0; } const seul = doigts.size === 1; doigts.delete(e.pointerId); if (e.type === 'pointerup' && seul && geste && geste.bouge < 6 && !vol && document.pointerLockElement !== canvas && !enMarche()) { const p = pointer(e.offsetX, e.offsetY); surClic(p, e.altKey ? 1 : geste.bouton); } if (!doigts.size) geste = null; };
  sur(canvas, 'pointerup', lever); sur(canvas, 'pointercancel', lever); sur(canvas, 'contextmenu', e => e.preventDefault());
  sur(canvas, 'wheel', e => { e.preventDefault(); arreter(); if (vol || cam.mode === 'marche') return; const s = Math.exp(borne(e.deltaY * (e.deltaMode ? 30 : 1), -300, 300) * .0013), p = pointer(e.offsetX, e.offsetY); if (p) { but.x += (p.x - but.x) * (1 - s); but.z += (p.z - but.z) * (1 - s); } but.d *= s; limiter(but); eveil(); }, { passive: false });
  const ECRIT = /INPUT|TEXTAREA|SELECT/, UTILES = /^(Key[WASDQE]|Arrow|Shift|Space|Page)/;
  sur(window, 'keydown', e => { if (ECRIT.test(document.activeElement?.tagName) || e.ctrlKey || e.metaKey || e.altKey || !UTILES.test(e.code)) return; if (document.activeElement?.tagName === 'BUTTON' && e.code === 'Space') return; e.preventDefault(); arreter(); touches.add(e.code); if (e.code === 'Space' && enMarche() && !cam.vy) cam.vy = 4.3; eveil(); });
  sur(window, 'keyup', e => touches.delete(e.code)); sur(window, 'blur', () => touches.clear());
  sur(canvas, 'webglcontextlost', e => { e.preventDefault(); if (!mort) { mort = true; surPanne(); } });
  const taillee = new ResizeObserver(() => demander()); taillee.observe(canvas);

  /* ---------- Ce que la page peut demander ---------- */
  const api = {
    alt, taille, cam, eau: niveauEau, eveil, pointer, tracer: (nom, l, o) => { tracer(nom, l, o); demander(); }, rgb,
    get mode() { return cam.mode; }, get pret() { return !vol; }, get heure() { return heure; }, get cap() { return ((V.az * 180 / Math.PI) % 360 + 360) % 360; }, get oeil() { return oeil; }, get vue() { return V; },
    get climat() { return mat[caseMat(oeil[0], oeil[2]) * 4 + 3] & 7; },
    // Lue juste après le dessin : ensuite le navigateur vide l'image.
    photo() { dessiner(); return new Promise(ok => canvas.toBlob(ok, 'image/webp', .82)); },
    lumiere(x) { heure = x; L = lumiere(x); ombresAJour = false; demander(); },
    vitesse(x) { vite = x; }, grille(on) { grilleVue = on ? 1 : 0; demander(); },
    metro(on) { rayonXBut = on ? 1 : 0; traits.metro.vu = !!on; if (calme) rayonX = rayonXBut; eveil(on ? 9000 : 1200); },
    // image : canvas ou bitmap, nord en haut.
    calque(image, force = 1) { if (image) { const c = document.createElement('canvas'); c.width = image.width; c.height = image.height; c.getContext('2d').drawImage(image, 0, 0); texture('tCalque', { interne: gl.RGBA8, image: c, mips: true }); } forceCalque = image ? force : 0; demander(); },
    voir(k) { if (k in traits) traits[k].vu = true; demander(); }, cacher(k) { if (k in traits) traits[k].vu = false; demander(); },
    // sommets : ceux de plan3d (12 nombres par sommet, z vers le sud).
    bases(l) {
      for (const s of solides.splice(0)) if (s.base) { gl.deleteBuffer(s.b); gl.deleteVertexArray(s.v); } else solides.push(s);
      for (const { sommets, x, y, z, rot, eclat } of l) { const S = sommets.slice(); for (let i = 0; i < S.length; i += 12) { S[i + 2] *= -1; S[i + 5] *= -1; } let b; const v = vao(() => { b = tampon(S); attr(0, 3, gl.FLOAT, false, 48, 0); attr(1, 3, gl.FLOAT, false, 48, 12); attr(2, 3, gl.FLOAT, false, 48, 24); attr(3, 1, gl.FLOAT, false, 48, 44); }); solides.push({ base: 1, b, v, nb: S.length / 12, place: [x, y, z, rot], eclat }); }
      demander();
    },
    projeter(x, y, z) { const d = [x - oeil[0], y - oeil[1], z - oeil[2]], w = d[0] * f[0] + d[1] * f[1] + d[2] * f[2]; if (w < .5) return null; return [((d[0] * r[0] + d[1] * r[1] + d[2] * r[2]) * fx / w + centreX + 1) * larg / 2, (1 - centreY - (d[0] * u[0] + d[1] * u[1] + d[2] * u[2]) * fy / w) * haute / 2, w]; },
    // Place prise par les panneaux, en pixels.
    marges(gauche, droite, bas) { dx = (gauche - droite) / (canvas.clientWidth || 1); dy = bas / (canvas.clientHeight || 1); demander(); },
    cache(x, y, z) { const d = [x - oeil[0], y - oeil[1], z - oeil[2]]; for (let i = 1; i < 46; i++) { const t = (i / 46) ** 1.3, X = oeil[0] + d[0] * t, Z = oeil[2] + d[2] * t; if (oeil[1] + d[1] * t < alt(X, Z) - 1) return true; } return false; },
    zoomer(k) { arreter(); if (cam.mode === 'marche') return; but.d *= k; limiter(but); eveil(); },
    // pts : [x, y, z, distance depuis le départ].
    suivre(pts, pas, fin) { arreter(); const aller = () => { suivi = { pts, pas, fin, s: 0, v: Math.max(45, pts.at(-1)[3] / 50) }; eveil(); }; api.survoler({ x: pts[0][0], z: pts[0][2], d: 190, inc: .36, az: Math.atan2(pts[Math.min(pts.length - 1, 12)][0] - pts[0][0], pts[Math.min(pts.length - 1, 12)][2] - pts[0][2]) }, 1400, aller); },
    get suit() { return !!suivi; }, arreter,
    survoler(vers = {}, duree = 1300, fin) {
      arreter(); document.pointerLockElement === canvas && document.exitPointerLock();
      const b = { x: cam.mode === 'marche' ? cam.px : but.x, z: cam.mode === 'marche' ? cam.pz : but.z, d: cam.mode === 'marche' ? 320 : but.d, az: cam.az, inc: cam.mode === 'marche' ? .55 : but.inc, ...vers }; limiter(b);
      if (calme) duree = 1;
      if (cam.mode === 'marche') { const c = { ...cam, mode: 'survol', ...b, sol: solCible(b.x, b.z) }; vol = { t: performance.now(), duree, de: pose(cam), vers: pose(c), fin() { Object.assign(cam, c); Object.assign(but, b); fin?.(); } }; }
      else vol = { survol: 1, t: performance.now(), duree, de: { ...cam }, vers: b, bosse: Math.min(.55, Math.hypot(b.x - cam.x, b.z - cam.z) / taille), fin };
      eveil(duree + 1500);
    },
    marcher(x, z, az = cam.az, duree = 1700) {
      arreter(); let q = 0; while (alt(x, z) < -.4 && q++ < 200) { x *= .985; z *= .985; }   // jamais au large : on revient vers l'île
      const c = { ...cam, mode: 'marche', px: x, pz: z, py: alt(x, z) + OEIL, az, regard: -.04, vy: 0 }, de = V;
      vol = { t: performance.now(), duree: calme ? 1 : duree, de, vers: pose(c), fin() { Object.assign(cam, c); } }; cam.mode = 'marche'; eveil(duree + 2500);
    },
    entree(fin) { Object.assign(cam, { d: taille * 1.24, inc: 1.56, az: 0 }); Object.assign(but, { d: cam.d, inc: cam.inc, az: 0 }); api.survoler({ d: taille * .92, inc: .62, az: -.42 }, 2600, () => { derive = !calme; eveil(calme ? 100 : 16000); setTimeout(() => { derive = false; }, 16000); fin?.(); }); },
    async photo(type = 'image/webp') { echelle = maxEchelle; dessiner(); return new Promise(ok => canvas.toBlob(ok, type, .9)); },
    dessiner, infos: { arbres: lotsArbres.reduce((s, l) => s + l.nb, 0), rochers: rocs.length / 8 },
    detruire() { mort = true; cancelAnimationFrame(img); taillee.disconnect(); ecoutes.forEach(x => x()); document.pointerLockElement === canvas && document.exitPointerLock(); gl.getExtension('WEBGL_lose_context')?.loseContext(); },
  };
  return api;
}
