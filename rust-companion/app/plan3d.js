// Dessin 3D d'un plan, en WebGL pur. L'image n'est recalculée que lorsqu'on bouge : rien ne tourne en fond.
import { cote, estCote, H, pieces } from './plan.js';

const COUL = { paille: [.80, .66, .38], bois: [.62, .43, .26], pierre: [.63, .62, .58], metal: [.47, .53, .57], blinde: [.33, .38, .42] };
const OBJ = { tole: [.74, .36, .20], boisee: [.70, .48, .27], blindee: [.25, .29, .33], garage: [.80, .60, .22], echelle: [.80, .60, .22], barreaux: [.35, .38, .4], tc: [.95, .58, .18], coffre: [.55, .38, .22], four: [.42, .40, .38], sac: [.30, .46, .66], lit: [.30, .46, .66], etabli1: [.72, .62, .34], etabli2: [.72, .62, .34], etabli3: [.72, .62, .34], tourelle: [.70, .24, .20], rempart: [.52, .51, .48], portail: [.55, .38, .22] };
// Largeur, profondeur, hauteur des objets posés, en mètres (approximatif, pour se repérer).
const TAILLE = { tc: [.9, .55, 1.6], coffre: [1.5, .7, .75], four: [.9, .9, 1.2], sac: [.7, 1.8, .15], lit: [.95, 1.9, .55], etabli1: [1.7, .8, 1.1], etabli2: [1.9, .9, 1.3], etabli3: [2.1, 1, 1.5], tourelle: [.7, .7, 1.1] };
const EP = .1;
// Un pan de mur = rectangles [début, fin, bas, haut] le long du côté.
const PANS = { mur: [[0, 3, 0, 3]], porte: [[0, .95, 0, 3], [2.05, 3, 0, 3], [.95, 2.05, 2.15, 3]], fenetre: [[0, 3, 0, 1], [0, 3, 2, 3], [0, .9, 1, 2], [2.1, 3, 1, 2]], cadre: [[0, .16, 0, 3], [2.84, 3, 0, 3], [.16, 2.84, 2.84, 3]], demi: [[0, 3, 0, 1.5]], muret: [[0, 3, 0, 1]], tole: [[.95, 2.05, .02, 2.15]], boisee: [[.95, 2.05, .02, 2.15]], blindee: [[.95, 2.05, .02, 2.15]], garage: [[.16, 2.84, .02, 2.84]], barreaux: [[.9, 1.0, 1, 2], [1.3, 1.4, 1, 2], [1.7, 1.8, 1, 2], [2.0, 2.1, 1, 2]], rempart: [[0, 3, 0, 5.5]], portail: [[0, .25, 0, 5.5], [2.75, 3, 0, 5.5], [.25, 2.75, 0, 4.4]] };

// Prisme : base convexe (points en plan) entre deux hauteurs. Ajoute triangles et arêtes.
function prisme(T, L, pts, z0, z1, c, e, n) {
  const m = pts.length, tri = (a, b, d, N) => { for (const p of [a, b, d]) T.push(...p, ...N, ...c, e, n); }, seg = (a, b) => { for (const p of [a, b]) L.push(...p, 0, 0, 0, ...c, e, n); };
  for (let i = 0; i < m; i++) {
    const [ax, ay] = pts[i], [bx, by] = pts[(i + 1) % m], l = Math.hypot(bx - ax, by - ay) || 1, N = [(by - ay) / l, 0, (bx - ax) / l];
    const A = [ax, z0, -ay], B = [bx, z0, -by], C = [bx, z1, -by], D = [ax, z1, -ay];
    tri(A, B, C, N); tri(A, C, D, N); seg(A, B); seg(D, C); seg(A, D);
    if (i > 1) { tri([pts[0][0], z1, -pts[0][1]], [ax, z1, -ay], [pts[(i - 1)][0], z1, -pts[i - 1][1]], [0, 1, 0]); tri([pts[0][0], z0, -pts[0][1]], [pts[i - 1][0], z0, -pts[i - 1][1]], [ax, z0, -ay], [0, -1, 0]); }
  }
}
function maillage(b, sansEnceinte) {
  const T = [], L = [], lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9];
  for (const { t, mat, niv, r, etape } of pieces(b)) {
    const debut = T.length;
    const z = niv * H, c = mat ? COUL[mat] : OBJ[t], nom = Array.isArray(r) ? r[0] : r, pts = b.cellules[nom];
    if (estCote(t)) {
      const [p, q] = cote(pts, r[1]), l = Math.hypot(q[0] - p[0], q[1] - p[1]), d = [(q[0] - p[0]) / l, (q[1] - p[1]) / l], k = [d[1], -d[0]], ep = PANS[t] === PANS.mur || mat ? EP : .05;
      for (const [s0, s1, h0, h1] of PANS[t]) { const f = l / 3, P = (s, o) => [p[0] + d[0] * s * f + k[0] * o, p[1] + d[1] * s * f + k[1] * o]; prisme(T, L, [P(s0, ep), P(s1, ep), P(s1, -ep), P(s0, -ep)], z + h0, z + h1, c, etape, niv); }
    } else if (t === 'fondation') prisme(T, L, pts, -.8, 0, c, etape, -1);
    else if (t === 'sol') prisme(T, L, pts, z - .14, z, c, etape, niv - .5);
    else if (t === 'trappe' || t === 'echelle') {
      const g = [pts.reduce((s, p) => s + p[0], 0) / pts.length, pts.reduce((s, p) => s + p[1], 0) / pts.length], dans = k => pts.map(p => [g[0] + (p[0] - g[0]) * k, g[1] + (p[1] - g[1]) * k]), i = dans(.86);
      if (t === 'echelle') prisme(T, L, i, z - .1, z + .02, c, etape, niv - .5); else pts.forEach((p, j) => { const n = (j + 1) % pts.length; prisme(T, L, [p, pts[n], i[n], i[j]], z - .14, z, c, etape, niv - .5); });
    } else {
      const [w, d, h] = TAILLE[t], g = [pts.reduce((s, p) => s + p[0], 0) / pts.length + (r[1] || 0), pts.reduce((s, p) => s + p[1], 0) / pts.length + (r[2] || 0)], a = (r[3] || 0) * Math.PI / 180, X = Math.cos(a), Y = Math.sin(a), P = (x, y) => [g[0] + x * X - y * Y, g[1] + x * Y + y * X];
      prisme(T, L, [P(-w / 2, -d / 2), P(w / 2, -d / 2), P(w / 2, d / 2), P(-w / 2, d / 2)], z, z + h, c, etape, niv);
    }
    if (!(sansEnceinte && (t === 'rempart' || t === 'portail'))) for (let i = debut; i < T.length; i += 11) for (let k = 0; k < 3; k++) { lo[k] = Math.min(lo[k], T[i + k]); hi[k] = Math.max(hi[k], T[i + k]); }
  }
  return { T: new Float32Array(T), L: new Float32Array(L), lo, hi };
}

const VS = `attribute vec3 p,n,c;attribute vec2 e;uniform mat4 m;varying vec3 vn,vc;varying vec2 ve;void main(){gl_Position=m*vec4(p,1.);vn=n;vc=c;ve=e;}`;
const FS = `precision mediump float;varying vec3 vn,vc;varying vec2 ve;uniform float etape,niv,trait,seul;void main(){if(ve.x>etape+.5||ve.y>niv+.4)discard;float neuf=seul>.5&&abs(ve.x-etape)<.5?1.:0.;if(trait>.5){gl_FragColor=vec4(mix(vc*.32,vec3(.45,.62,.12),neuf),1.);return;}float l=.58+.42*max(0.,dot(normalize(vn),normalize(vec3(.45,.85,.35))))+.10*max(0.,dot(normalize(vn),vec3(-.7,.1,.7)));vec3 k=vc*l;gl_FragColor=vec4(mix(k,mix(k,vec3(.73,.95,.29),.62),neuf),1.);}`;

const mul = (a, b) => { const r = new Float32Array(16); for (let i = 0; i < 4; i++) for (let j = 0; j < 4; j++) for (let k = 0; k < 4; k++) r[j * 4 + i] += a[k * 4 + i] * b[j * 4 + k]; return r; };
export function creerVue(canvas, options = {}) {
  const gl = canvas.getContext('webgl', { antialias: true, alpha: true, preserveDrawingBuffer: !!options.photo });
  if (!gl) return null;
  const sh = (t, s) => { const o = gl.createShader(t); gl.shaderSource(o, s); gl.compileShader(o); return o; }, pr = gl.createProgram();
  gl.attachShader(pr, sh(gl.VERTEX_SHADER, VS)); gl.attachShader(pr, sh(gl.FRAGMENT_SHADER, FS)); gl.linkProgram(pr); gl.useProgram(pr);
  const U = Object.fromEntries(['m', 'etape', 'niv', 'trait', 'seul'].map(k => [k, gl.getUniformLocation(pr, k)])), bT = gl.createBuffer(), bL = gl.createBuffer();
  let nT = 0, nL = 0, centre = [0, 0, 0], coins = [], img = 0;
  const v = { tour: .7, haut: .55, zoom: 1, etape: 99, niv: 99, seul: 0 };
  const lier = b => { gl.bindBuffer(gl.ARRAY_BUFFER, b); let o = 0; for (const [k, n] of [['p', 3], ['n', 3], ['c', 3], ['e', 2]]) { const l = gl.getAttribLocation(pr, k); if (l >= 0) { gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, n, gl.FLOAT, false, 44, o); } o += n * 4; } };
  const dessiner = () => {
    img = 0;
    const r = options.photo ? 1 : Math.min(2, devicePixelRatio || 1), w = Math.round((options.photo?.[0] || canvas.clientWidth) * r), h = Math.round((options.photo?.[1] || canvas.clientHeight) * r);
    if (!w || !h) return;
    if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
    gl.viewport(0, 0, w, h); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.enable(gl.DEPTH_TEST);
    const f = 1 / Math.tan(.36), a = w / h, d = distance(f, a) / v.zoom, zn = d * .05, zf = d * 5, P = new Float32Array([f / a, 0, 0, 0, 0, f, 0, 0, 0, 0, (zf + zn) / (zn - zf), -1, 0, 0, 2 * zf * zn / (zn - zf), 0]);
    const ct = Math.cos(v.tour), st = Math.sin(v.tour), ch = Math.cos(v.haut), s2 = Math.sin(v.haut), X = [ct, 0, -st], Y = [-st * s2, ch, -ct * s2], Z = [st * ch, s2, ct * ch], o = centre.map((c, i) => c + Z[i] * d), dot = q => -(q[0] * o[0] + q[1] * o[1] + q[2] * o[2]);
    gl.uniformMatrix4fv(U.m, false, mul(P, new Float32Array([X[0], Y[0], Z[0], 0, X[1], Y[1], Z[1], 0, X[2], Y[2], Z[2], 0, dot(X), dot(Y), dot(Z), 1])));
    gl.uniform1f(U.etape, v.etape); gl.uniform1f(U.niv, v.niv); gl.uniform1f(U.seul, v.seul);
    gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1, 1); gl.uniform1f(U.trait, 0); lier(bT); gl.drawArrays(gl.TRIANGLES, 0, nT);
    gl.disable(gl.POLYGON_OFFSET_FILL); gl.uniform1f(U.trait, 1); lier(bL); gl.drawArrays(gl.LINES, 0, nL);
  };
  // Distance la plus courte qui garde toute la base à l'écran. En vue libre, on prend tous les angles pour que la taille ne saute pas.
  const distance = (f, a) => {
    let d = 1; const marge = options.photo ? .9 : 1.08, ch = Math.cos(v.haut), sh2 = Math.sin(v.haut);
    for (const t of options.photo ? [v.tour] : [0, .4, .8, 1.2, 1.6, 2, 2.4, 2.8]) { const c = Math.cos(t), s = Math.sin(t); for (const [x, y, z] of coins) { const X = c * x - s * z, Y = -s * sh2 * x + ch * y - c * sh2 * z, Z = s * ch * x + sh2 * y + c * ch * z; d = Math.max(d, Z + Math.abs(X) * f / a / marge, Z + Math.abs(Y) * f / marge); } }
    return d;
  };
  const demander = () => { if (!img) img = requestAnimationFrame(dessiner); };
  return {
    v, dessiner, demander, canvas,
    charger(b) {
      const { T, L, lo, hi } = maillage(b, options.photo);
      centre = lo.map((x, k) => (x + hi[k]) / 2); coins = [...Array(8)].map((_, i) => [0, 1, 2].map(k => (i >> k & 1 ? hi[k] : lo[k]) - centre[k]));
      gl.bindBuffer(gl.ARRAY_BUFFER, bT); gl.bufferData(gl.ARRAY_BUFFER, T, gl.STATIC_DRAW); gl.bindBuffer(gl.ARRAY_BUFFER, bL); gl.bufferData(gl.ARRAY_BUFFER, L, gl.STATIC_DRAW);
      nT = T.length / 11; nL = L.length / 11;
    },
    detruire() { cancelAnimationFrame(img); gl.getExtension('WEBGL_lose_context')?.loseContext(); },
  };
}
