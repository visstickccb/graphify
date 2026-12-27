// Dessin 3D d'une base, en WebGL2 pur. L'image n'est recalculée que lorsque quelque chose bouge : rien ne tourne en fond.
import { bruit } from './ile-formes.js';
import { programmes } from './plan-nuances.js';
import { cote, estCote, H, pieces } from './plan.js';

const PAS = 12, OMBRE = 2048;   // valeurs par sommet : position, normale, couleur, étape, niveau, matière
const M = { paille: 0, bois: 1, pierre: 2, metal: 3, blinde: 4, tole: 5, planche: 6, tissu: 7, uni: 8, lueur: 9 };
const COUL = { paille: [.68, .57, .37], bois: [.58, .44, .31], pierre: [.70, .67, .60], metal: [.49, .52, .54], blinde: [.35, .385, .42] };
const BOIS = [.55, .38, .23], FER = [.42, .45, .47], NOIR = [.13, .14, .14], ROUILLE = [.58, .31, .21], JAUNE = [.66, .53, .27], BOUT = .095;   // BOUT : bouchon au bout des murs, pour fermer les angles
// Largeur, profondeur, hauteur des objets posés, en mètres (approximatif, pour se repérer).
export const TAILLE = { tc: [.95, .55, 1.65], coffre: [1.5, .7, .75], four: [.95, .95, 1.35], sac: [.75, 1.8, .16], lit: [.95, 1.95, .6], etabli1: [1.7, .8, 1.1], etabli2: [1.9, .9, 1.35], etabli3: [2.1, 1, 1.6], tourelle: [.75, .75, 1.15] };
const EP = .1;
// Un pan de mur = rectangles [début, fin, bas, haut] le long du côté.
const PANS = { mur: [[0, 3, 0, 3]], porte: [[0, .95, 0, 3], [2.05, 3, 0, 3], [.95, 2.05, 2.15, 3]], fenetre: [[0, 3, 0, 1], [0, 3, 2, 3], [0, .9, 1, 2], [2.1, 3, 1, 2]], cadre: [[0, .16, 0, 3], [2.84, 3, 0, 3], [.16, 2.84, 2.84, 3]], demi: [[0, 3, 0, 1.5]], muret: [[0, 3, 0, 1]] };
// Montants en relief : [début, fin, bas, haut, épaisseur en plus].
const RELIEF = {
  bois: [[0, 3, .22, .4, .035], [0, 3, 2.6, 2.78, .035]], metal: [[0, .1, 0, 3, .02], [2.9, 3, 0, 3, .02], [0, 3, 1.42, 1.54, .02]], blinde: [[0, 3, 0, .2, .045], [0, 3, 2.8, 3, .045], [0, .16, .2, 2.8, .045], [2.84, 3, .2, 2.8, .045]], paille: [[0, 3, .5, .6, .02], [0, 3, 2.3, 2.4, .02]], pierre: [],
};
const VANTAUX = {
  tole: { c: ROUILLE, m: M.tole, l: [[.95, 2.05, .02, 2.15, .03], [.95, 1.05, .02, 2.15, .05], [1.95, 2.05, .02, 2.15, .05], [.95, 2.05, 1.0, 1.12, .05], [.95, 2.05, 2.05, 2.15, .05], [1.8, 1.88, .9, 1.05, .09]] },
  boisee: { c: [.66, .45, .26], m: M.bois, l: [[.95, 2.05, .02, 2.15, .03], [.98, 2.02, .4, .55, .055], [.98, 2.02, 1.6, 1.75, .055], [1.84, 1.9, 1.0, 1.12, .09]] },
  blindee: { c: [.30, .34, .39], m: M.blinde, l: [[.95, 2.05, .02, 2.15, .055], [1.02, 1.98, .12, .95, .085], [1.02, 1.98, 1.15, 1.6, .085], [1.3, 1.7, 1.72, 1.86, .09], [1.78, 1.86, .95, 1.15, .13]] },
  garage: { c: JAUNE, m: M.tole, l: [...Array(9)].flatMap((_, i) => [[.16, 2.84, .02 + i * .313, .29 + i * .313, .05], [.16, 2.84, .29 + i * .313, .333 + i * .313, .025]]) },
  barreaux: { c: FER, m: M.uni, l: [[.9, 2.1, 1, 1.05, .03], [.9, 2.1, 1.95, 2, .03], ...[...Array(6)].map((_, i) => [1 + i * .19, 1.04 + i * .19, 1, 2, .02])] },
  rempart: { c: [.62, .60, .55], m: M.pierre, l: [[0, 3, 0, 5.2, .28], [0, .7, 5.2, 5.55, .2], [1.15, 1.85, 5.2, 5.6, .2], [2.3, 3, 5.2, 5.55, .2], [0, .4, 0, 2.6, .5], [2.6, 3, 0, 2.6, .5]] },
  portail: { c: BOIS, m: M.bois, l: [[0, .3, 0, 5.4, .3], [2.7, 3, 0, 5.4, .3], [.3, 2.7, 0, 4.4, .09], [.3, 2.7, .7, 1, .14], [.3, 2.7, 3.2, 3.5, .14], [1.44, 1.56, 0, 4.4, .13]] },
};
// Meubles : boîtes [x, y, z du bas, largeur, profondeur, hauteur, couleur, matière], le dos vers -y.
const pied = (l, p, h, c, m = M.planche) => [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([a, b]) => [a * (l / 2 - .06), b * (p / 2 - .06), 0, .1, .1, h, c, m]);
const MEUBLE = {
  tc: [[0, 0, .1, .95, .55, 1.5, [.72, .44, .2], M.planche], [0, 0, 1.6, 1.02, .62, .07, BOIS, M.planche], [-.235, .285, .16, .44, .03, 1.36, [.84, .52, .24], M.planche], [.235, .285, .16, .44, .03, 1.36, [.84, .52, .24], M.planche], [-.05, .31, .85, .04, .03, .2, NOIR, M.uni], [.05, .31, .85, .04, .03, .2, NOIR, M.uni], ...pied(.95, .55, .12, NOIR, M.uni)],
  coffre: [[0, 0, 0, 1.5, .7, .5, BOIS, M.planche], [0, 0, .52, 1.54, .74, .2, [.62, .43, .26], M.planche], [-.5, 0, 0, .09, .78, .74, FER, M.tole], [.5, 0, 0, .09, .78, .74, FER, M.tole], [0, .37, .4, .16, .05, .2, JAUNE, M.tole]],
  four: [[0, 0, 0, .95, .95, .34, [.56, .52, .46], M.pierre], [0, -.05, .34, .8, .8, .4, [.56, .52, .46], M.pierre], [0, -.1, .74, .6, .6, .3, [.5, .46, .41], M.pierre], [0, -.12, 1.04, .34, .34, .32, NOIR, M.uni], [0, .36, .36, .36, .03, .24, [1, .42, .1], M.lueur]],
  sac: [[0, 0, 0, .75, 1.8, .1, [.24, .36, .5], M.tissu], [0, -.02, .1, .66, 1.3, .06, [.3, .44, .6], M.tissu], [0, -.72, .1, .5, .28, .1, [.68, .66, .6], M.tissu]],
  lit: [...pied(.95, 1.95, .5, FER, M.uni), [0, 0, .24, .95, 1.95, .1, FER, M.tole], [0, 0, .34, .88, 1.86, .16, [.62, .6, .54], M.tissu], [0, .22, .48, .9, 1.35, .06, [.3, .4, .5], M.tissu], [0, -.72, .5, .6, .32, .1, [.78, .76, .7], M.tissu], [0, -.95, .3, .95, .05, .55, FER, M.uni]],
  etabli1: [...pied(1.7, .8, .9, BOIS), [0, 0, .86, 1.7, .8, .09, [.68, .5, .3], M.planche], [0, 0, .2, 1.5, .6, .05, BOIS, M.planche], [-.55, .2, .95, .22, .2, .16, [.3, .42, .5], M.tole], [.4, -.1, .95, .5, .3, .05, FER, M.tole], [.5, 0, .25, .5, .4, .28, [.5, .26, .16], M.tole]],
  etabli2: [...pied(1.9, .9, .9, FER, M.tole), [0, 0, .86, 1.9, .9, .1, [.5, .52, .5], M.metal], [0, -.4, .96, 1.9, .06, .4, [.36, .44, .5], M.tole], [-.6, .1, .96, .3, .3, .24, [.66, .3, .16], M.tole], [.45, .05, .96, .6, .35, .12, FER, M.tole], [0, 0, .2, 1.7, .7, .3, [.3, .36, .38], M.tole]],
  etabli3: [[0, 0, 0, 2.1, 1, .92, [.32, .36, .4], M.blinde], [0, 0, .92, 2.14, 1.04, .08, [.55, .58, .6], M.metal], [0, -.44, 1, 2.1, .1, .6, [.26, .3, .34], M.blinde], [0, -.36, 1.34, 1.5, .04, .12, [.5, .85, 1], M.lueur], [-.7, .1, 1, .4, .4, .3, [.7, .5, .18], M.tole], [.5, .1, 1, .7, .4, .14, FER, M.tole]],
  tourelle: [[-.26, .2, 0, .09, .09, .5, NOIR, M.uni], [.26, .2, 0, .09, .09, .5, NOIR, M.uni], [0, -.3, 0, .09, .09, .5, NOIR, M.uni], [0, 0, .44, .62, .56, .1, FER, M.tole], [0, 0, .54, .3, .3, .16, NOIR, M.uni], [0, -.02, .7, .42, .5, .32, [.68, .24, .18], M.tole], [0, .42, .8, .07, .5, .07, NOIR, M.uni], [.12, .24, .94, .06, .03, .05, [1, .15, .1], M.lueur]],
};

// Prisme : base convexe (points en plan) entre deux hauteurs.
function prisme(T, pts, z0, z1, c, e, n, m) {
  const tri = (a, b, d, N) => { for (const p of [a, b, d]) T.push(...p, ...N, ...c, e, n, m); };
  for (let i = 0; i < pts.length; i++) {
    const [ax, ay] = pts[i], [bx, by] = pts[(i + 1) % pts.length], l = Math.hypot(bx - ax, by - ay) || 1, N = [(by - ay) / l, 0, (bx - ax) / l], A = [ax, z0, -ay], B = [bx, z0, -by], C = [bx, z1, -by], D = [ax, z1, -ay];
    tri(A, B, C, N); tri(A, C, D, N);
    if (i > 1) { const [o, q] = [pts[0], pts[i - 1]]; tri([o[0], z1, -o[1]], [q[0], z1, -q[1]], D, [0, 1, 0]); tri([o[0], z0, -o[1]], A, [q[0], z0, -q[1]], [0, -1, 0]); }
  }
}
const centre2 = pts => [0, 1].map(k => pts.reduce((s, p) => s + p[k], 0) / pts.length);
// T : les sommets. plages : où commence et combien en prend chaque pièce, dans l'ordre du plan.
export function maillage(b, sansEnceinte, sans) {
  const T = [], plages = [], lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9];
  for (const { t, mat, niv, r, etape, i: numero } of pieces(b)) {
    if (sans?.has(numero)) { plages.push([0, 0]); continue; }   // tombée : elle garde son numéro
    const debut = T.length, z = niv * H, nom = Array.isArray(r) ? r[0] : r, pts = b.cellules[nom], P = (l, c, m, n = niv) => prisme(T, l, z + c[0], z + c[1], c[2], etape, n, m);
    if (estCote(t)) {
      const [p, q] = cote(pts, r[1]), l = Math.hypot(q[0] - p[0], q[1] - p[1]), d = [(q[0] - p[0]) / l, (q[1] - p[1]) / l], k = [d[1], -d[0]], f = l / 3, V = VANTAUX[t];
      const pan = ([s0, s1, h0, h1], ep, c, m) => { const Q = (s, o) => [p[0] + d[0] * s * f + k[0] * o, p[1] + d[1] * s * f + k[1] * o]; P([Q(s0, ep), Q(s1, ep), Q(s1, -ep), Q(s0, -ep)], [h0, h1, c], m); };
      if (V) for (const x of V.l) pan(x, x[4], V.c, V.m);
      else {
        const corps = mat === 'paille' ? .06 : EP;
        for (const [a, c, h0, h1] of PANS[t]) { pan([a, c, h0, h1], corps, COUL[mat], M[mat]); if (!a) pan([-BOUT, 0, h0, h1], corps - .004, COUL[mat], M[mat]); if (c === 3) pan([3, 3 + BOUT, h0, h1], corps - .004, COUL[mat], M[mat]); }
        const haut = PANS[t] === PANS.demi ? 1.5 : PANS[t] === PANS.muret ? 1 : 3, trou = { porte: [.95, 2.05, 0, 2.15], fenetre: [.9, 2.1, 1, 2] }[t], clair = COUL[mat].map(x => x * .86);
        if (t !== 'cadre') for (const [s0, s1, h0, h1, e] of RELIEF[mat]) if (h1 <= haut) for (const [a, c] of !trou || h1 <= trou[2] || h0 >= trou[3] ? [[s0, s1]] : [[s0, Math.min(s1, trou[0])], [Math.max(s0, trou[1]), s1]]) if (c - a > .05) pan([a, c, h0, h1], corps + e, clair, mat === 'paille' || mat === 'bois' ? M.planche : M[mat]);
        if (trou) for (const x of [[trou[0] - .09, trou[0], trou[2], trou[3] + .09], [trou[1], trou[1] + .09, trou[2], trou[3] + .09], [trou[0], trou[1], trou[3], trou[3] + .09], ...(trou[2] ? [[trou[0] - .09, trou[1] + .09, trou[2] - .08, trou[2]]] : [])]) pan(x, EP + .05, clair, mat === 'paille' ? M.planche : M[mat]);
      }
    } else if (t === 'fondation') { P(pts, [-.8, 0, COUL[mat]], M[mat], -1); }
    else if (t === 'sol') P(pts, [-.14, .012, COUL[mat]], M[mat], niv - .5);
    else if (t === 'trappe' || t === 'echelle') {
      const g = centre2(pts), dans = k => pts.map(p => [g[0] + (p[0] - g[0]) * k, g[1] + (p[1] - g[1]) * k]), i = dans(.84), cadre = (ext, int, c, m) => ext.forEach((p, j) => { const n = (j + 1) % ext.length; P([p, ext[n], int[n], int[j]], c, m, niv - .5); });
      if (t === 'trappe') cadre(pts, i, [-.14, .012, COUL[mat]], M[mat]);
      else {
        cadre(i, dans(.72), [-.1, .03, JAUNE], M.tole); P(dans(.73), [-.06, 0, FER], M.tole, niv - .5);
        const [a, c] = cote(dans(.7), 0), l = Math.hypot(c[0] - a[0], c[1] - a[1]), d = [(c[0] - a[0]) / l, (c[1] - a[1]) / l], k = [-d[1], d[0]], o = [(a[0] + c[0]) / 2, (a[1] + c[1]) / 2], R = (x, y, w, p) => [[x - w, y - p], [x + w, y - p], [x + w, y + p], [x - w, y + p]].map(([u, v]) => [o[0] + d[0] * u + k[0] * v, o[1] + d[1] * u + k[1] * v]);
        for (const x of [-.24, .24]) P(R(x, .1, .025, .025), [-2.95, -.06, FER], M.uni, niv - 1); for (let y = 0; y < 8; y++) P(R(0, .1, .24, .018), [-2.75 + y * .34, -2.71 + y * .34, FER], M.uni, niv - 1);
      }
    } else {
      const g = centre2(pts), a = (r[3] || 0) * Math.PI / 180, X = Math.cos(a), Y = Math.sin(a), o = [g[0] + (r[1] || 0), g[1] + (r[2] || 0)];
      for (const [x, y, h, w, p, e, c, m] of MEUBLE[t]) P([[x - w / 2, y - p / 2], [x + w / 2, y - p / 2], [x + w / 2, y + p / 2], [x - w / 2, y + p / 2]].map(([u, v]) => [o[0] + u * X - v * Y, o[1] + u * Y + v * X]), [h + .012, h + e + .012, c], m);
    }
    plages.push([debut / PAS, (T.length - debut) / PAS]);
    if (!(sansEnceinte && (t === 'rempart' || t === 'portail'))) for (let i = debut; i < T.length; i += PAS) for (let k = 0; k < 3; k++) { lo[k] = Math.min(lo[k], T[i + k]); hi[k] = Math.max(hi[k], T[i + k]); }
  }
  return { T: new Float32Array(T), plages, lo, hi };
}

const SOLEIL = (l => l.map(x => x / Math.hypot(...l)))([-.56, .72, .8]), CUBE = [];
prisme(CUBE, [[-.5, -.5], [.5, -.5], [.5, .5], [-.5, .5]], -.5, .5, [0, 0, 0], 0, 0, 0);
const borne = (v, a, b) => Math.min(b, Math.max(a, v)), scal = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const mul = (a, b) => { const r = new Float32Array(16); for (let i = 0; i < 4; i++) for (let j = 0; j < 4; j++) for (let k = 0; k < 4; k++) r[j * 4 + i] += a[k * 4 + i] * b[j * 4 + k]; return r; };
const regard = (X, Y, Z, o) => new Float32Array([X[0], Y[0], Z[0], 0, X[1], Y[1], Z[1], 0, X[2], Y[2], Z[2], 0, -scal(X, o), -scal(Y, o), -scal(Z, o), 1]);

// photo : [largeur, hauteur] d'une image fixe. taille : pareil pour un film, dessiné image par image par l'appelant et cadré comme à l'écran. suivi(dt) est appelée à chaque image tant qu'elle rend vrai.
export function creerVue(canvas, { photo, taille = photo } = {}) {
  const gl = canvas.getContext('webgl2', { antialias: true, alpha: true, preserveDrawingBuffer: !!photo });
  if (!gl) return null;
  const calme = !!photo || matchMedia('(prefers-reduced-motion: reduce)').matches, UNITES = ['tBruit', 'tOmbre', 'tProf', 'tAO'];
  const P = {};
  for (const [nom, src] of Object.entries(programmes)) {
    const p = gl.createProgram(), u = {};
    src.forEach((s, i) => { const o = gl.createShader(i ? gl.FRAGMENT_SHADER : gl.VERTEX_SHADER); gl.shaderSource(o, s); gl.compileShader(o); gl.attachShader(p, o); p[i] = o; });
    gl.linkProgram(p); if (!gl.getProgramParameter(p, gl.LINK_STATUS)) { console.error(nom, gl.getProgramInfoLog(p), gl.getShaderInfoLog(p[0]), gl.getShaderInfoLog(p[1])); return null; }
    gl.useProgram(p); UNITES.forEach((t, i) => { const l = gl.getUniformLocation(p, t); if (l) gl.uniform1i(l, i); });
    P[nom] = { p, u: k => k in u ? u[k] : u[k] = gl.getUniformLocation(p, k) };
  }
  const unite = (i, t, c = gl.TEXTURE_2D) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(c, t); };
  const texture = (i, f, l, h, px, interne, format, type, filtre) => { const t = gl.createTexture(); unite(i, t); gl.texImage2D(gl.TEXTURE_2D, 0, interne, l, h, 0, format, type, px); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, f], [gl.TEXTURE_MAG_FILTER, filtre || gl.LINEAR], [gl.TEXTURE_WRAP_S, px ? gl.REPEAT : gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, px ? gl.REPEAT : gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v); return t; };
  const cible = (tex, attache) => { const f = gl.createFramebuffer(); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTexture2D(gl.FRAMEBUFFER, attache, gl.TEXTURE_2D, tex, 0); if (attache === gl.DEPTH_ATTACHMENT) { gl.drawBuffers([gl.NONE]); gl.readBuffer(gl.NONE); } return f; };
  texture(0, gl.LINEAR_MIPMAP_LINEAR, 256, 256, bruit(), gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE); gl.generateMipmap(gl.TEXTURE_2D);
  const tOmbre = texture(1, gl.LINEAR, OMBRE, OMBRE, null, gl.DEPTH_COMPONENT24, gl.DEPTH_COMPONENT, gl.UNSIGNED_INT);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL);
  const fOmbre = cible(tOmbre, gl.DEPTH_ATTACHMENT);
  let demi = null;   // cibles de l'occlusion, à la moitié de la taille de l'image
  const preparer = (l, h) => {
    if (demi?.l === l && demi.h === h) return;
    if (demi) { demi.t.forEach(t => gl.deleteTexture(t)); demi.f.forEach(f => gl.deleteFramebuffer(f)); }
    const t = [texture(2, gl.NEAREST, l, h, null, gl.DEPTH_COMPONENT24, gl.DEPTH_COMPONENT, gl.UNSIGNED_INT, gl.NEAREST), texture(2, gl.LINEAR, l, h, null, gl.R8, gl.RED, gl.UNSIGNED_BYTE), texture(3, gl.LINEAR, l, h, null, gl.R8, gl.RED, gl.UNSIGNED_BYTE)];
    demi = { l, h, t, f: t.map((x, i) => cible(x, i ? gl.COLOR_ATTACHMENT0 : gl.DEPTH_ATTACHMENT)) };
  };
  const attr = (i, n, pas, o, parInstance) => { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, n, gl.FLOAT, false, pas * 4, o * 4); if (parInstance) gl.vertexAttribDivisor(i, 1); };
  const objet = lier => { const v = gl.createVertexArray(), b = gl.createBuffer(); gl.bindVertexArray(v); gl.bindBuffer(gl.ARRAY_BUFFER, b); lier(); gl.bindVertexArray(null); return { v, b, nb: 0 }; };
  const remplir = (o, T, pas, usage = gl.DYNAMIC_DRAW) => { gl.bindBuffer(gl.ARRAY_BUFFER, o.b); gl.bufferData(gl.ARRAY_BUFFER, T, usage); o.nb = T.length / pas; };
  const sommets = () => { attr(0, 3, PAS, 0); attr(1, 3, PAS, 3); attr(2, 3, PAS, 6); attr(3, 3, PAS, 9); };
  const base = objet(sommets), spectre = objet(sommets), vide = gl.createVertexArray();
  const cubes = (() => { const c = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, c); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(CUBE), gl.STATIC_DRAW); const o = objet(() => { gl.bindBuffer(gl.ARRAY_BUFFER, c); attr(0, 3, PAS, 0); attr(1, 3, PAS, 3); }); gl.bindVertexArray(o.v); gl.bindBuffer(gl.ARRAY_BUFFER, o.b); attr(4, 3, 14, 0, 1); attr(5, 3, 14, 3, 1); attr(6, 4, 14, 6, 1); attr(7, 4, 14, 10, 1); return o; })();
  const taches = objet(() => { attr(4, 3, 10, 0, 1); attr(5, 3, 10, 3, 1); attr(6, 4, 10, 6, 1); });
  const herbes = (() => { const c = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, c); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([...Array(5)].flatMap(() => [-1, 0, 1, 0, 0, 1])), gl.STATIC_DRAW); const o = objet(() => { gl.bindBuffer(gl.ARRAY_BUFFER, c); attr(0, 2, 2, 0); }); gl.bindVertexArray(o.v); gl.bindBuffer(gl.ARRAY_BUFFER, o.b); attr(1, 4, 4, 0, 1); return o; })();

  let T = new Float32Array(0), plages = [], centre = [0, 0, 0], coins = [], R = 6, img = 0, avant = 0, ombreSale = true, disque = [0, 0, 14, 0], pointeur = [0, 0, 0, 0], marque = null, fentes = new Map(), eclats = [], fumees = [], flash = { p: [0, 0, 0], f: 0 }, secousse = 0, suivi = null, C = null, bords = [0, 0, 0, 0], ratio = 1.6, lent = 0;
  const v = { tour: .7, haut: .55, zoom: 1, etape: 99, niv: 99, seul: 0, x: 0, y: 0, z: 0 }, w = { ...v }, DOUX = ['tour', 'haut', 'zoom', 'x', 'y', 'z'];

  // Les panneaux posés sur l'image (en pixels) décalent le centre et réduisent la place libre.
  const decalage = () => { const l = canvas.clientWidth || 1, h = canvas.clientHeight || 1, [g, d, t, b] = bords; return [(g - d) / l, (b - t) / h, Math.max(.3, 1 - (g + d) / l), Math.max(.3, 1 - (t + b) / h)]; };
  // Distance la plus courte qui garde toute la base à l'écran. En vue libre, on prend tous les angles pour que la taille ne saute pas.
  const distance = (f, a) => {
    let d = 1; const [, , mx, my] = decalage(), marge = photo ? .86 : 1.02, ch = Math.cos(w.haut), sh = Math.sin(w.haut);
    for (const t of photo ? [w.tour] : [0, .4, .8, 1.2, 1.6, 2, 2.4, 2.8]) { const c = Math.cos(t), s = Math.sin(t); for (const [x, y, z] of coins) { const X = c * x - s * z, Y = -s * sh * x + ch * y - c * sh * z, Z = s * ch * x + sh * y + c * ch * z; d = Math.max(d, Z + Math.abs(X) * f / a / marge / mx, Z + Math.abs(Y) * f / marge / my); } }
    return d;
  };
  const camera = (l, h) => {
    const f = 1 / Math.tan(.36), a = l / h, [dx, dy] = decalage(), d = distance(f, a) / w.zoom, zn = Math.max(.05, d * .03), zf = d * 5 + 60, ct = Math.cos(w.tour), st = Math.sin(w.tour), ch = Math.cos(w.haut), sh = Math.sin(w.haut), s = secousse * d * .006;
    const X = [ct, 0, -st], Y = [-st * sh, ch, -ct * sh], Z = [st * ch, sh, ct * ch], o = centre.map((c, i) => c + [w.x, w.y, w.z][i] + Z[i] * d + (Math.random() - .5) * s); o[1] = Math.max(.25, o[1]);
    const proj = new Float32Array([f / a, 0, 0, 0, 0, f, 0, 0, -dx, -dy, (zf + zn) / (zn - zf), -1, 0, 0, 2 * zf * zn / (zn - zf), 0]);
    return { X, Y, Z, o, f, a, d, zn, zf, dx, dy, vp: mul(proj, regard(X, Y, Z, o)) };
  };
  const lumiere = () => { const Z = SOLEIL, X = (l => l.map(x => x / Math.hypot(...l)))([Z[2], 0, -Z[0]]), Y = [Z[1] * X[2] - Z[2] * X[1], Z[2] * X[0] - Z[0] * X[2], Z[0] * X[1] - Z[1] * X[0]], r = R + 1.5, o = [centre[0], Math.min(centre[1], R), centre[2]]; return mul(new Float32Array([1 / r, 0, 0, 0, 0, 1 / r, 0, 0, 0, 0, -1 / (r + 14), 0, 0, 0, 0, 1]), regard(X, Y, Z, o)); };

  function dessiner(t = performance.now()) {
    img = 0; const dt = avant ? Math.min(.05, (t - avant) / 1000) : .016; avant = t;
    // Si l'appareil peine pendant une animation, on baisse un peu la finesse plutôt que la fluidité.
    if (dt > .034) { if (++lent > 8 && ratio > .8) { ratio *= .85; lent = 0; } } else lent = 0;
    const r = taille ? 1 : Math.min(ratio, devicePixelRatio || 1), l = Math.round((taille?.[0] || canvas.clientWidth) * r), h = Math.round((taille?.[1] || canvas.clientHeight) * r);
    if (!l || !h) return;
    if (canvas.width !== l || canvas.height !== h) { canvas.width = l; canvas.height = h; }
    let bouge = false;
    for (const k of DOUX) { const e = v[k] - w[k]; if (Math.abs(e) > 1e-4 && !calme) { w[k] += e * (1 - Math.exp(-dt * 14)); bouge = true; } else w[k] = v[k]; }
    if (suivi) { if (suivi(dt)) bouge = true; else suivi = null; }
    if (effets(dt)) bouge = true;
    C = camera(l, h); const lum = lumiere(), nT = base.nb;
    const poser = (Q, vp) => { gl.useProgram(Q.p); gl.uniformMatrix4fv(Q.u('vp'), false, vp); gl.uniformMatrix4fv(Q.u('vpo'), false, lum); gl.uniform3fv(Q.u('oeil'), C.o); gl.uniform3fv(Q.u('soleil'), SOLEIL); gl.uniform4f(Q.u('reg'), v.etape, v.niv, v.seul, 0); gl.uniform4f(Q.u('voile'), 0, 0, 0, 0); gl.uniform2f(Q.u('ecran'), l, h); gl.uniform4f(Q.u('flash'), ...flash.p, 0); gl.uniform3f(Q.u('flashC'), flash.f * 9, flash.f * 5.2, flash.f * 2); gl.uniform4fv(Q.u('disque'), disque); return Q; };
    const base3 = Q => { gl.bindVertexArray(base.v); gl.drawArrays(gl.TRIANGLES, 0, nT); return Q; };
    gl.disable(gl.BLEND); gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.depthFunc(gl.LEQUAL); gl.enable(gl.POLYGON_OFFSET_FILL);
    if (ombreSale) { ombreSale = false; gl.bindFramebuffer(gl.FRAMEBUFFER, fOmbre); gl.viewport(0, 0, OMBRE, OMBRE); gl.clear(gl.DEPTH_BUFFER_BIT); gl.polygonOffset(1.6, 3); base3(poser(P.profondeur, lum)); }
    gl.polygonOffset(0, 0);
    // Profondeur à demi-taille, puis occlusion, puis flou.
    preparer(Math.max(1, l >> 1), Math.max(1, h >> 1)); const { l: a, h: b, t: X, f: F } = demi;
    gl.viewport(0, 0, a, b); gl.bindFramebuffer(gl.FRAMEBUFFER, F[0]); gl.clear(gl.DEPTH_BUFFER_BIT); base3(poser(P.profondeur, C.vp)); poser(P.solProf, C.vp); gl.bindVertexArray(vide); gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
    gl.disable(gl.DEPTH_TEST); gl.bindFramebuffer(gl.FRAMEBUFFER, F[1]); unite(2, X[0]); gl.useProgram(P.ao.p); gl.uniform4f(P.ao.u('proj'), C.a / C.f, 1 / C.f, C.zn, C.zf); gl.uniform2f(P.ao.u('dec'), C.dx, C.dy); gl.uniform2f(P.ao.u('pas'), 1 / a, 1 / b); gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.bindFramebuffer(gl.FRAMEBUFFER, F[2]); unite(2, X[1]); gl.useProgram(P.flou.p); gl.uniform2f(P.flou.u('pas'), 1 / a, 1 / b); gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null); unite(3, X[2]); gl.viewport(0, 0, l, h); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.enable(gl.DEPTH_TEST);
    const piece = base3(poser(P.piece, C.vp));
    if (cubes.nb) { poser(P.eclat, C.vp); gl.bindVertexArray(cubes.v); gl.drawArraysInstanced(gl.TRIANGLES, 0, CUBE.length / PAS, cubes.nb); }
    if (herbes.nb) { poser(P.brin, C.vp); gl.disable(gl.CULL_FACE); gl.bindVertexArray(herbes.v); gl.drawArraysInstanced(gl.TRIANGLES, 0, 15, herbes.nb); }
    gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
    const S = poser(P.sol, C.vp); gl.uniform4fv(S.u('pointeur'), pointeur); gl.bindVertexArray(vide); gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
    // Fissures, pièce visée et pièce fantôme : la même géométrie, redessinée par-dessus.
    gl.useProgram(piece.p); gl.depthMask(false); gl.polygonOffset(-1, -2); gl.bindVertexArray(base.v);
    for (const [i, k] of fentes) if (plages[i] && k > 0) { gl.uniform4f(piece.u('voile'), 0, 0, 0, 2 + k); gl.drawArrays(gl.TRIANGLES, ...plages[i]); }
    if (marque && plages[marque.i]) { gl.uniform4f(piece.u('voile'), ...marque.c, marque.a); gl.drawArrays(gl.TRIANGLES, ...plages[marque.i]); }
    if (spectre.nb) { gl.uniform4f(piece.u('reg'), 1e6, 1e6, 0, 0); gl.uniform4f(piece.u('voile'), .73, .95, .29, .46); gl.depthMask(true); gl.bindVertexArray(spectre.v); gl.drawArrays(gl.TRIANGLES, 0, spectre.nb); gl.depthMask(false); }
    if (taches.nb) { const Q = poser(P.tache, C.vp); gl.uniform3fv(Q.u('droite'), C.X); gl.uniform3fv(Q.u('dessus'), C.Y); gl.bindVertexArray(taches.v); gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, taches.nb); }
    gl.depthMask(true); gl.polygonOffset(0, 0); gl.bindVertexArray(null);
    if (bouge) demander(); else avant = 0;
  }
  const demander = () => { if (!img && !taille) img = requestAnimationFrame(dessiner); };

  /* ---------- Explosions, débris, fumée ---------- */
  const al = (a, b = 0) => b + Math.random() * (a - b);
  function effets(dt) {
    let vie = false;
    if (flash.f > .01) { flash.f *= Math.exp(-dt * 11); vie = true; } else flash.f = 0;
    if (secousse > .01) { secousse *= Math.exp(-dt * 6); vie = true; } else secousse = 0;
    if (eclats.length || cubes.nb) {
      eclats = eclats.filter(e => (e.vie -= dt) > 0);
      for (const e of eclats) if (e.v) {
        if (!e.libre) e.v[1] -= 13 * dt; for (let k = 0; k < 3; k++) e.p[k] += e.v[k] * dt;
        const sol = e.t[1] * .35 - .32; if (e.p[1] < sol && !e.libre) { e.p[1] = sol; e.v[1] *= -.28; e.v[0] *= .55; e.v[2] *= .55; e.w *= .4; if (Math.abs(e.v[1]) < .5) e.v = null; }
        const a = e.w * dt / 2, [x, y, z, k] = e.q, [i, j, m] = e.axe.map(u => u * Math.sin(a)), c = Math.cos(a); e.q = [c * x + i * k + j * z - m * y, c * y + j * k + m * x - i * z, c * z + m * k + i * y - j * x, c * k - i * x - j * y - m * z];
      }
      remplir(cubes, new Float32Array(eclats.flatMap(e => { const k = Math.min(1, e.vie * 1.6); return [...e.p, ...e.t.map(x => x * k), ...e.q, ...e.c, e.m]; })), 14); vie = eclats.some(e => e.v || e.vie < .7) || vie || eclats.length > 0;
    }
    if (fumees.length || taches.nb) {
      fumees = fumees.filter(f => (f.age += dt) < f.vie);
      for (const f of fumees) { for (let k = 0; k < 3; k++) f.p[k] += f.v[k] * dt; f.v = f.v.map(x => x * Math.exp(-dt * f.frein)); f.v[1] += f.monte * dt; f.r += f.w * dt; }
      const o = C?.o || [0, 0, 0], loin = f => (f.p[0] - o[0]) ** 2 + (f.p[1] - o[1]) ** 2 + (f.p[2] - o[2]) ** 2; fumees.sort((a, b) => loin(b) - loin(a));
      remplir(taches, new Float32Array(fumees.flatMap(f => { const k = f.age / f.vie; return [...f.p, f.t0 + (f.t1 - f.t0) * Math.sqrt(k), f.r, f.a * Math.min(1, k * 12) * (1 - k) ** f.fin, ...f.c, f.feu]; })), 10); vie = vie || fumees.length > 0;
    }
    return vie;
  }
  const bouffee = (p, o) => { if (fumees.length < 700) fumees.push({ p: [...p], v: [0, 0, 0], age: 0, vie: 1, t0: .3, t1: 1, a: .8, c: [.2, .2, .2], feu: 0, r: al(6), w: al(1, -1), frein: 2, monte: .6, fin: 1.4, ...o }); };
  const sens = () => { const a = al(6.283), y = al(1, -.25), r = Math.sqrt(1 - y * y); return [Math.cos(a) * r, y, Math.sin(a) * r]; };
  function explosion(p, force = 1) {
    flash = { p: [...p], f: Math.min(2.2, force * 1.3) }; secousse = Math.min(2.4, secousse + force);
    for (let i = 0; i < 9 * force + 3; i++) { const d = sens(), s = al(5, 1) * Math.sqrt(force); bouffee(p, { v: d.map(x => x * s), vie: al(.55, .28), t0: .2 * force, t1: al(1.5, .7) * force, a: 1, c: [2.4, al(1.05, .6), .18], feu: 1, frein: 5, fin: .8 }); }
    for (let i = 0; i < 12 * force + 3; i++) { const d = sens(), s = al(3.4, .6) * Math.sqrt(force), g = al(.16, .05); bouffee(p, { v: d.map(x => x * s), vie: al(2.3, 1.1), t0: .35, t1: al(2.3, 1.1) * Math.sqrt(force), a: .62, c: [g, g * .95, g * .88], frein: 2.6, monte: .9 }); }
    for (let i = 0; i < 16 * force; i++) { const d = sens(), s = al(13, 4); bouffee(p, { v: [d[0] * s, Math.abs(d[1]) * s, d[2] * s], vie: al(.7, .25), t0: .06, t1: .02, a: 1, c: [3, 1.6, .4], feu: 1, frein: 1.2, monte: -9, fin: .5 }); }
    demander();
  }
  // La pièce i vole en éclats, poussée dans le sens d. Les éclats gardent sa couleur et sa matière.
  function briser(i, d = [0, 0, 0], force = 1) {
    const [a, n] = plages[i] || [0, 0]; if (!n) return;
    const nb = Math.min(26, Math.max(6, Math.round(n / 5))), surface = [];
    for (let k = 0; k < nb; k++) { const t = (a + 3 * Math.floor(Math.random() * n / 3)) * PAS, u = Math.sqrt(Math.random()), x = Math.random(), q = [1 - u, u * (1 - x), u * x]; surface.push({ p: [0, 1, 2].map(c => q[0] * T[t + c] + q[1] * T[t + PAS + c] + q[2] * T[t + 2 * PAS + c]), c: [...T.subarray(t + 6, t + 9)], m: T[t + 11] }); }
    for (const s of surface) { const e = al(4.4, 1.2) * force, h = sens(); eclats.push({ p: s.p, t: s.m === 0 || s.m === 1 ? [al(.16, .08), al(1.1, .4), .07] : s.m > 2 ? [al(.8, .3), al(.8, .3), .06] : [al(.6, .22), al(.5, .2), al(.42, .16)], c: s.c.map(x => x * al(1.05, .8)), m: s.m === 0 ? 6 : s.m, q: (q => q.map(x => x / Math.hypot(...q)))([al(1, -1), al(1, -1), al(1, -1), 1]), axe: sens(), w: al(11, 3), v: h.map((x, k) => x * e * .7 + d[k] * e * 1.5 + (k === 1 ? 1.4 * force : 0)), vie: al(5, 2.6) }); }
    for (let k = 0; k < 7; k++) { const s = surface[k % surface.length], g = al(.5, .32); bouffee(s.p, { v: sens().map(x => x * .9), vie: al(1.8, .9), t0: .4, t1: al(1.9, 1), a: .38, c: [g * .8, g * .74, g * .64], monte: .15 }); }
    if (eclats.length > 420) eclats.splice(0, eclats.length - 420);
    demander();
  }
  // Un objet qui file de a vers b, avec sa traînée. type : roquette, balle ou charge lancée.
  function tirer(a, b, type, fin, vite = 1) {
    const L = Math.hypot(...b.map((x, k) => x - a[k])) || 1, d = b.map((x, k) => (x - a[k]) / L), dur = L / { roquette: 24, balle: 90, charge: 13 }[type] / vite, ang = Math.acos(borne(d[2], -1, 1)), ax = Math.hypot(d[1], d[0]) > 1e-3 ? [-d[1], d[0], 0].map(x => x / Math.hypot(d[1], d[0])) : [0, 1, 0], q = [...ax.map(x => x * Math.sin(ang / 2)), Math.cos(ang / 2)];
    const fait = [{ roquette: [.13, .13, .75], balle: [.035, .035, 1.1], charge: [.36, .28, .16] }[type]].map(t => ({ p: [...a], t, c: type === 'charge' ? [.34, .32, .2] : type === 'balle' ? [1, .7, .3] : [.3, .34, .24], m: type === 'balle' ? 9 : 5, q, axe: [0, 0, 1], w: type === 'charge' ? 7 : 0, v: d.map(x => x * L / dur), libre: true, vie: dur }))[0];
    if (type === 'charge') { fait.libre = false; fait.v = [d[0] * L / dur, (b[1] - a[1]) / dur + 6.5 * dur, d[2] * L / dur]; }
    eclats.push(fait); let t = 0, reste = 0;
    ajouterSuivi(dt => { t += dt; if (type === 'roquette') for (reste += dt; reste > .012; reste -= .012) bouffee(fait.p.map((x, k) => x - d[k] * .5), { v: d.map(x => -x * 2 + al(.5, -.5)), vie: al(1.1, .5), t0: .1, t1: al(.62, .34), a: .5, c: [.42, .41, .4], monte: .2 }), Math.random() < .5 && bouffee(fait.p.map((x, k) => x - d[k] * .45), { vie: .1, t0: .22, t1: .05, a: 1, c: [2.6, 1.2, .3], feu: 1 }); if (t < dur) return true; fin?.(); return false; });
  }
  const suivis = new Set(), ajouterSuivi = f => { suivis.add(f); suivi = dt => { for (const g of [...suivis]) if (!g(dt)) suivis.delete(g); return suivis.size > 0; }; demander(); };

  /* ---------- Pointer dans la scène ---------- */
  const rayon = (px, py) => { if (!C) C = camera(canvas.clientWidth || 1, canvas.clientHeight || 1); const x = (px / canvas.clientWidth * 2 - 1 - C.dx) * C.a / C.f, y = (1 - py / canvas.clientHeight * 2 - C.dy) / C.f, d = [0, 1, 2].map(i => C.X[i] * x + C.Y[i] * y - C.Z[i]), n = Math.hypot(...d); return { o: C.o, d: d.map(q => q / n) }; };
  const api = {
    v, canvas, dessiner, demander, explosion, briser, tirer, animer: ajouterSuivi,
    // cadrer : false garde la caméra où elle est (pendant la construction).
    charger(b, { cadrer = true, sans } = {}) {
      const m = maillage(b, !!photo, sans); T = m.T; plages = m.plages; remplir(base, T, PAS, gl.STATIC_DRAW); ombreSale = true;
      const vide = !T.length, lo = vide ? [-3, 0, -3] : m.lo, hi = vide ? [3, 3, 3] : m.hi; R = Math.max(5, Math.hypot(hi[0] - lo[0], hi[2] - lo[2]) / 2 + 1, hi[1] * .8);
      if (cadrer || !coins.length) {
        centre = [(lo[0] + hi[0]) / 2, (Math.max(0, lo[1]) + hi[1]) / 2, (lo[2] + hi[2]) / 2]; const d = [0, 1, 2].map(k => Math.max((hi[k] - (k === 1 ? 0 : lo[k])) / 2, photo ? 0 : [4.5, 1.5, 4.5][k])); coins = [...Array(8)].map((_, i) => d.map((x, k) => i >> k & 1 ? x : -x)); v.x = v.y = v.z = 0;
      }
      const g = [(lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2], r = Math.max(photo ? 10 : 20, R * 1.9 + 7);
      if (cadrer || Math.hypot(disque[0] - g[0], disque[1] - g[1]) + r > disque[2] + 4 || !herbes.nb) disque = [...g, r, 0];
      semer(b);
      demander();
    },
    // Montre une pièce avant de la poser (plan de quelques pièces), ou rien.
    fantome(b) { if (!b && !spectre.nb) return; remplir(spectre, b ? maillage(b).T : new Float32Array(0), PAS); demander(); },
    marquer(i, c = [.73, .95, .29], a = .4) { if ((marque?.i ?? null) === i && marque?.c === c) return; marque = i == null ? null : { i, c, a }; demander(); },
    fissurer(m) { fentes = m; demander(); },
    quadriller(p) { pointeur = p ? [p[0], -p[1], .5, 0] : [0, 0, 0, 0]; demander(); },
    // Étage ou étape visible : l'ombre doit suivre.
    montrer(o) { if (Object.entries(o).some(([k, x]) => v[k] !== x)) { Object.assign(v, o); ombreSale = true; demander(); } },
    marges(...m) { if (m.some((x, i) => Math.abs(x - bords[i]) > 1)) { bords = m; demander(); } },
    // Regarde le point p depuis m mètres, plus loin sur un écran étroit.
    cadrer(p, m) { m *= Math.max(1, .8 * canvas.clientHeight / canvas.clientWidth); v.x = p[0] - centre[0]; v.y = p[1] - centre[1]; v.z = p[2] - centre[2]; v.zoom = distance(1 / Math.tan(.36), canvas.clientWidth / canvas.clientHeight) / m; demander(); },
    rayon,
    // Pièce sous le pointeur : { i, p: point touché }, ou null.
    viser(px, py) {
      const { o, d } = rayon(px, py); let best = 1e9, i = null;
      plages.forEach(([a, n], k) => { if (!n || T[a * PAS + 9] > v.etape + .5 || T[a * PAS + 10] > v.niv + .4) return; for (let q = a; q < a + n; q += 3) { const s = q * PAS, A = [T[s], T[s + 1], T[s + 2]], e = [0, 1, 2].map(c => T[s + PAS + c] - A[c]), f = [0, 1, 2].map(c => T[s + 2 * PAS + c] - A[c]), h = [d[1] * f[2] - d[2] * f[1], d[2] * f[0] - d[0] * f[2], d[0] * f[1] - d[1] * f[0]], det = scal(e, h); if (Math.abs(det) < 1e-9) continue; const g = [0, 1, 2].map(c => o[c] - A[c]), u = scal(g, h) / det; if (u < 0 || u > 1) continue; const z = [g[1] * e[2] - g[2] * e[1], g[2] * e[0] - g[0] * e[2], g[0] * e[1] - g[1] * e[0]], w2 = scal(d, z) / det; if (w2 < 0 || u + w2 > 1) continue; const t = scal(f, z) / det; if (t > .01 && t < best) { best = t; i = k; } } });
      return i == null ? null : { i, p: o.map((x, k) => x + d[k] * best) };
    },
    // Point du plan à la hauteur h : [x, y] en mètres, ou null si on regarde au-dessus de l'horizon.
    auSol(px, py, h = 0) { const { o, d } = rayon(px, py), t = (h - o[1]) / d[1]; return t > 0 && t < 400 ? [o[0] + d[0] * t, -(o[2] + d[2] * t)] : null; },
    projeter(p) { if (!C) return [0, 0]; const m = C.vp, q = k => m[k] * p[0] + m[k + 4] * p[1] + m[k + 8] * p[2] + m[k + 12], z = q(3); return [(q(0) / z + 1) / 2 * canvas.clientWidth, (1 - q(1) / z) / 2 * canvas.clientHeight, z]; },
    milieu(i) { const [a, n] = plages[i] || [0, 0], lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; for (let q = a * PAS; q < (a + n) * PAS; q += PAS) for (let k = 0; k < 3; k++) { lo[k] = Math.min(lo[k], T[q + k]); hi[k] = Math.max(hi[k], T[q + k]); } return lo.map((x, k) => (x + hi[k]) / 2); },
    fumer: bouffee,
    calmer() { eclats = []; fumees = []; suivis.clear(); suivi = null; flash.f = secousse = 0; fentes = new Map(); marque = null; demander(); },
    detruire() { cancelAnimationFrame(img); gl.getExtension('WEBGL_lose_context')?.loseContext(); },
  };
  // Touffes d'herbe autour de la base, jamais dedans.
  let graine = '';
  function semer(b) {
    const cle = disque.join() + Object.keys(b.cellules).length; if (cle === graine) return; graine = cle;
    let g = 11; const alea = () => (g = g * 48271 % 2147483647) / 2147483647, L = [], C2 = Object.values(b.cellules).filter(p => p.length < 5).map(p => ({ c: centre2(p), r: p.length === 4 ? 1.95 : 1.55 }));
    for (let i = 0; i < Math.min(photo ? 4000 : 15000, disque[2] ** 2 * 22); i++) { const a = alea() * 6.283, r = Math.sqrt(alea()) * disque[2] * .85, x = disque[0] + Math.cos(a) * r, z = disque[1] + Math.sin(a) * r, s = .5 + alea() * .8; if (!C2.some(o => Math.hypot(o.c[0] - x, -o.c[1] - z) < o.r)) L.push(x, z, s, a * 7); }
    remplir(herbes, new Float32Array(L), 4, gl.STATIC_DRAW);
  }
  return api;
}

// Souris, doigts et clavier. clic(x, y, bouton) et survol(x, y | null) reçoivent des pixels de l'image.
export function piloter(vue, { clic, survol, molette = false } = {}) {
  const el = vue.canvas, v = vue.v, doigts = new Map(); let ecart = 0, bouge = 0, bouton = 0;
  const borner = () => { v.zoom = borne(v.zoom, .4, 7); v.haut = borne(v.haut, -.05, 1.52); vue.demander(); };
  const glisser = (dx, dy) => { const k = .0016 * 14 / v.zoom, c = Math.cos(v.tour), s = Math.sin(v.tour); v.x -= (c * dx + s * dy) * k; v.z -= (-s * dx + c * dy) * k; for (const a of ['x', 'z']) v[a] = borne(v[a], -40, 40); };
  const ecoute = {
    pointerdown: e => { try { el.setPointerCapture(e.pointerId); } catch { /* doigt déjà levé */ } doigts.set(e.pointerId, [e.clientX, e.clientY]); ecart = 0; if (doigts.size === 1) { bouge = 0; bouton = e.button; } else bouge = 99; },
    pointermove: e => {
      const p = doigts.get(e.pointerId); if (!p) { survol?.(e.offsetX, e.offsetY); return; }
      const dx = e.clientX - p[0], dy = e.clientY - p[1]; bouge += Math.abs(dx) + Math.abs(dy); doigts.set(e.pointerId, [e.clientX, e.clientY]); if (bouge < 5) return;
      if (doigts.size > 1) { const [a, b] = [...doigts.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]); if (ecart) v.zoom *= d / ecart; ecart = d; glisser(dx / 2, dy / 2); }
      else if (bouton === 2 || e.shiftKey) glisser(dx, dy); else { v.tour -= dx * .008; v.haut += dy * .006; }
      borner();
    },
    pointerup: e => { const seul = doigts.size === 1; doigts.delete(e.pointerId); ecart = 0; if (seul && bouge < 5) clic?.(e.offsetX, e.offsetY, bouton, e.pointerType); }, pointercancel: e => { doigts.delete(e.pointerId); ecart = 0; }, pointerleave: () => survol?.(null), contextmenu: e => e.preventDefault(),
    // La molette ne zoome que si la vue est active, sinon elle fait défiler la page.
    wheel: e => { if (!molette && !e.ctrlKey && document.activeElement !== el) return; e.preventDefault(); v.zoom *= Math.exp(-e.deltaY * .0012); borner(); },
    keydown: e => { const d = { ArrowLeft: ['tour', .12], ArrowRight: ['tour', -.12], ArrowUp: ['haut', .08], ArrowDown: ['haut', -.08] }[e.key]; if (!d) return; e.preventDefault(); v[d[0]] += d[1]; borner(); },
  };
  for (const [k, f] of Object.entries(ecoute)) el.addEventListener(k, f, { passive: false });
  const o = new ResizeObserver(vue.demander); o.observe(el);
  return { zoomer: k => { v.zoom *= k; borner(); }, fin: () => { o.disconnect(); for (const [k, f] of Object.entries(ecoute)) el.removeEventListener(k, f); } };
}
