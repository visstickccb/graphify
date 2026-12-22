// Analyse du vrai relief : où construire, par où passer, qui peut voir quoi. Tout vient du fichier de carte :
// hauteur du sol, eau, routes, monuments. Ce que le fichier ne dit pas n'est pas noté.
import { metres, SANS_EAU } from './carte-relief.js';

export const N = 512;   // côté de la grille d'analyse
export const BIOMES = ['Aride', 'Tempéré', 'Toundra', 'Arctique', 'Jungle'];
const borne = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v));

// Distance exacte de chaque case à la plus proche case marquée (Felzenszwalb, deux passes).
export function distances(marques, pas, n = N) {
  const f = Float64Array.from(marques, x => x ? 0 : 1e12), g = new Float64Array(n), v = new Int32Array(n), z = new Float64Array(n + 1);
  const passe = (o, s) => {
    for (let q = 0; q < n; q++) g[q] = f[o + q * s];
    let k = 0; v[0] = 0; z[0] = -Infinity; z[1] = Infinity;
    for (let q = 1; q < n; q++) { let x; while ((x = (g[q] + q * q - g[v[k]] - v[k] * v[k]) / (2 * (q - v[k]))) <= z[k]) k--; v[++k] = q; z[k] = x; z[k + 1] = Infinity; }
    for (let q = 0, i = 0; q < n; q++) { while (z[i + 1] < q) i++; f[o + q * s] = (q - v[i]) ** 2 + g[v[i]]; }
  };
  for (let i = 0; i < n; i++) passe(i, n);
  for (let j = 0; j < n; j++) passe(j * n, 1);
  return Float32Array.from(f, x => x > 1e11 ? Infinity : Math.sqrt(x) * pas);
}

export function terrain({ n, m, taille, h, eau, mat }, traces = {}) {
  const D2 = taille / 2, pas = taille / N, px = i => (i + .5) * pas - D2;
  const ind = v => Math.min(N - 1, Math.max(0, Math.floor((v + D2) / pas))), cle = (x, z) => ind(z) * N + ind(x);
  const alt = (x, z) => { const a = borne((x + D2) / taille * n, 0, n - 1e-6), b = borne((z + D2) / taille * n, 0, n - 1e-6), i = a | 0, j = b | 0, u = a - i, v = b - j, k = j * (n + 1) + i; return metres((h[k] * (1 - u) + h[k + 1] * u) * (1 - v) + (h[k + n + 1] * (1 - u) + h[k + n + 2] * u) * v); };
  const fine = (x, z) => Math.floor(borne((z + D2) / taille, 0, .999999) * m) * m + Math.floor(borne((x + D2) / taille, 0, .999999) * m);
  const profondeur = (x, z) => { const y = alt(x, z), e = eau[fine(x, z)]; return Math.max(0, -y, e === SANS_EAU ? 0 : metres(e) - y); };
  const biome = (x, z) => mat[fine(x, z) * 4 + 3] & 7;
  const pente = (x, z, e = 4) => Math.hypot(alt(x + e, z) - alt(x - e, z), alt(x, z + e) - alt(x, z - e)) / (2 * e);

  const sol = new Float32Array(N * N), prof = new Float32Array(N * N), M = { monument: new Uint8Array(N * N), douce: new Uint8Array(N * N), route: new Uint8Array(N * N), falaise: new Uint8Array(N * N) }, foret = new Float32Array(N * N);
  for (let j = 0, k = 0; j < N; j++) for (let i = 0; i < N; i++, k++) { const x = px(i), z = px(j); sol[k] = alt(x, z); prof[k] = profondeur(x, z); }
  // Une case d'analyse hérite de tout ce que contient sa zone de la grille fine.
  for (let b = 0; b < m; b++) for (let a = 0; a < m; a++) { const f = b * m + a, k = Math.floor(b / m * N) * N + Math.floor(a / m * N), q = mat[f * 4 + 3]; if (q & 128) M.monument[k] = 1; if (q & 32) M.falaise[k] = 1; if (eau[f] !== SANS_EAU) M.douce[k] = 1; foret[k] += mat[f * 4 + 2] / 255 * (N / m) ** 2; }
  const routes = [];   // points tous les 12 m sur les vraies routes, pas sur les sentiers
  for (const [w, p] of traces.route || []) for (let q = 1; q < p.length; q++) { const [ax, az] = p[q - 1], dx = p[q][0] - ax, dz = p[q][1] - az, c = Math.max(1, Math.ceil(Math.hypot(dx, dz) / 6)); for (let e = 0; e < c; e++) { const x = ax + dx * e / c, z = az + dz * e / c; if (Math.max(Math.abs(x), Math.abs(z)) < D2) { M.route[cle(x, z)] = w >= 10 ? 2 : Math.max(1, M.route[cle(x, z)]); if (w >= 10 && !(e % 2)) routes.push([x, z]); } } }
  let _d; const d = () => _d ??= { route: distances(M.route.map(x => x === 2), pas), monument: distances(M.monument, pas), douce: distances(M.douce, pas) };

  // Vois-tu B depuis A ? ha et hb : hauteurs au-dessus du sol.
  const voit = (ax, az, ha, bx, bz, hb) => { const L = Math.hypot(bx - ax, bz - az), a = alt(ax, az) + ha, b = alt(bx, bz) + hb, s = Math.max(2, Math.ceil(L / 7)); for (let i = 1; i < s; i++) { const t = i / s; if (alt(ax + (bx - ax) * t, az + (bz - az) * t) > a + (b - a) * t) return false; } return true; };
  return { taille, pas, D2, px, cle, alt, profondeur, biome, pente, sol, prof, M, foret, routes, d, voit };
}

/* ---------- Où construire ---------- */
// Poids de chaque critère selon ta façon de jouer.
export const STYLES = {
  discret: { nom: 'Discret', aide: 'Loin des routes et des gros monuments, à couvert', p: { plat: 2, routeLoin: 3, monumentLoin: 2, foret: 1.5, cache: 3 } },
  routes: { nom: 'Farm de route', aide: 'Une route et un recycleur à côté', p: { plat: 2, routeProche: 3, recycleur: 3, cache: 1 } },
  monuments: { nom: 'Gros monuments', aide: 'À quelques minutes à pied du gros butin', p: { plat: 2, monumentProche: 4, recycleur: 1, cache: 1 } },
  ferme: { nom: 'Plantations', aide: "Eau douce tout près, pour les pompes et l'arrosage", p: { plat: 3, douce: 4, monumentLoin: 1, cache: 1 } },
};
export function ouConstruire(T, lieux, { style = 'discret', cote = 12, biome = null, nombre = 8 } = {}) {
  const { px, pas, D2 } = T, d = T.d(), p = STYLES[style].p, r = cote / 2, note = new Float32Array(N * N).fill(-1), candidats = [], total = Object.values(p).reduce((a, b) => a + b, 0);
  const grands = lieux.filter(l => l.fam === 'grand'), rec = lieux.filter(l => l.m?.recycleur && l.fam !== 'sur'), surs = lieux.filter(l => l.slug === 'outpost' || l.slug === 'bandit-camp');
  const proche = (l, x, z) => { let b = null, m = Infinity; for (const o of l) { const q = Math.hypot(o.x - x, o.z - z); if (q < m) { m = q; b = o; } } return b && { nom: b.nom, i: b.i, d: m }; };
  const denivele = (x, z) => { let a = 1e9, b = -1e9; for (let j = -2; j <= 2; j++) for (let i = -2; i <= 2; i++) { const X = x + i * r / 2, Z = z + j * r / 2, y = T.alt(X, Z); a = Math.min(a, y); b = Math.max(b, y); } return b - a; };
  for (let j = 3, bord = N - 3; j < bord; j++) for (let i = 3; i < bord; i++) {
    const k = j * N + i;
    // Interdits : eau, abords d'un monument, route, falaise, pente.
    if (T.prof[k] > 0 || T.sol[k] < 1.2 || d.monument[k] < 40 + r || d.route[k] < 14 + r || T.M.falaise[k] || T.M.douce[k]) continue;
    const x = px(i), z = px(j); if (biome !== null && T.biome(x, z) !== biome) continue;
    const dh = denivele(x, z); if (dh > 3) continue;
    const g = proche(grands, x, z)?.d ?? Infinity, c = {
      plat: 1 - borne((dh - .4) / 2.6), routeLoin: borne((d.route[k] - 40) / 760) ** .7, routeProche: Math.exp(-Math.max(0, d.route[k] - 45) / 170), monumentLoin: borne((g - 250) / 1500) ** .7, monumentProche: g < 200 ? .5 : Math.exp(-Math.max(0, g - 330) / 260),
      recycleur: p.recycleur ? Math.exp(-Math.max(0, (proche(rec, x, z)?.d ?? 1e9) - 120) / 330) : 0, douce: Math.exp(-Math.max(0, d.douce[k] - 25) / 110), foret: T.foret[k], cache: .5 };
    let s = 0; for (const q in p) s += p[q] * c[q];
    note[k] = s / total; candidats.push(k);
  }
  candidats.sort((a, b) => note[b] - note[a]);
  const garde = [];
  for (const k of candidats) { const x = px(k % N), z = px(k / N | 0); if (garde.every(o => Math.hypot(o.x - x, o.z - z) > 170)) garde.push({ x, z, k }); if (garde.length >= 48) break; }
  // La discrétion coûte cher à calculer : seulement pour les meilleurs, depuis les routes à moins de 400 m.
  for (const o of garde) {
    const pts = T.routes.filter(([x, z]) => Math.hypot(x - o.x, z - o.z) < 400), vus = pts.filter(([x, z]) => T.voit(x, z, 1.6, o.x, o.z, 6)).length, l = lieux.filter(l => l.fam !== 'nature');
    o.visible = pts.length ? vus / pts.length : 0; o.routesPres = pts.length > 0;
    o.score = note[o.k] + (p.cache || 0) * (.5 - o.visible) / total; o.note = Math.round(o.score * 100);
    Object.assign(o, { dh: denivele(o.x, o.z), alt: T.alt(o.x, o.z), route: d.route[o.k], douce: d.douce[o.k], foret: T.foret[o.k], biome: T.biome(o.x, o.z), grand: proche(grands, o.x, o.z), recycleur: proche(rec, o.x, o.z), sur: proche(surs, o.x, o.z), voisin: proche(l, o.x, o.z) });
  }
  return { note, lieux: garde.sort((a, b) => b.score - a.score).slice(0, nombre), possibles: candidats.length };
}

/* ---------- Itinéraire ---------- */
export function itineraire(T, a, b, { routes = 'libre', monuments = true, vehicule = false } = {}) {
  const { px, pas, cle, sol, prof, M } = T, d = T.d(), debut = cle(...a), fin = cle(...b), cout = new Float32Array(N * N).fill(Infinity), pere = new Int32Array(N * N).fill(-1), fait = new Uint8Array(N * N);
  const min = routes === 'suivre' ? .45 : 1, but = [fin % N, fin / N | 0], h = k => Math.hypot(k % N - but[0], (k / N | 0) - but[1]) * pas * min;
  const facteur = k => {
    let f = 1;
    if (prof[k] > 1.1) f *= vehicule ? 1e9 : 3.4;   // on nage : lent et sans arme
    if (routes === 'suivre') f *= M.route[k] ? .45 : 1; else if (routes === 'eviter' && d.route[k] < 60) f *= 2.6;
    if (monuments && M.monument[k] && Math.hypot(k % N - but[0], (k / N | 0) - but[1]) * pas > 120) f *= 5;
    return f;
  };
  // Tas binaire : [priorité, case].
  const P = [], K = [], pousser = (p, k) => { let i = P.length; for (; i;) { const q = i - 1 >> 1; if (P[q] <= p) break; P[i] = P[q]; K[i] = K[q]; i = q; } P[i] = p; K[i] = k; }, tirer = () => { const k = K[0], p = P.pop(), x = K.pop(), l = P.length; if (l) { let i = 0; for (let q; (q = 2 * i + 1) < l; i = q) { if (q + 1 < l && P[q + 1] < P[q]) q++; if (P[q] >= p) break; P[i] = P[q]; K[i] = K[q]; } P[i] = p; K[i] = x; } return k; };
  const V = [[1, 0], [-1, 0], [0, 1], [0, -1], [1, 1], [1, -1], [-1, 1], [-1, -1], [2, 1], [2, -1], [-2, 1], [-2, -1], [1, 2], [1, -2], [-1, 2], [-1, -2]].map(([x, y]) => [x, y, Math.hypot(x, y) * pas]), raide = vehicule ? .5 : 1.05;
  cout[debut] = 0; pousser(h(debut), debut);
  while (P.length) {
    const k = tirer(); if (k === fin) break; if (fait[k]) continue; fait[k] = 1;
    const i = k % N, j = k / N | 0;
    for (const [x, y, l] of V) {
      const I = i + x, J = j + y; if (I < 0 || J < 0 || I >= N || J >= N) continue;
      const q = J * N + I, p = Math.abs(Math.max(0, sol[q]) - Math.max(0, sol[k])) / l; if (fait[q] || p > raide) continue;
      const c = cout[k] + l * (1 + 3.5 * p * p) * (facteur(q) + facteur(k)) / 2; if (c < cout[q]) { cout[q] = c; pere[q] = k; pousser(c + h(q), q); }
    }
  }
  if (fin !== debut && pere[fin] < 0) return null;
  let pts = []; for (let k = fin; k >= 0; k = pere[k]) pts.unshift([px(k % N), px(k / N | 0)]);
  pts[0] = a; if (pts.length < 2) pts.push(b); else pts[pts.length - 1] = b;
  for (let q = 0; q < 2; q++) pts = [pts[0], ...pts.slice(1).flatMap((p, i) => [[pts[i][0] * .75 + p[0] * .25, pts[i][1] * .75 + p[1] * .25], [pts[i][0] * .25 + p[0] * .75, pts[i][1] * .25 + p[1] * .75]]), pts.at(-1)];
  // Points réguliers, avec leur hauteur : pour le tracé, le profil et le survol.
  const trajet = []; let l = 0, montee = 0, nage = 0, route = 0, reste = 0;
  for (let q = 1; q < pts.length; q++) { const [ax, az] = pts[q - 1], dx = pts[q][0] - ax, dz = pts[q][1] - az, s = Math.hypot(dx, dz); for (; reste <= s; reste += 8) { const t = s ? reste / s : 0, x = ax + dx * t, z = az + dz * t; trajet.push([x, Math.max(T.alt(x, z), T.alt(x, z) + T.profondeur(x, z)), z]); } reste -= s; }
  trajet.push([b[0], Math.max(T.alt(...b), 0), b[1]]);
  for (let q = 1; q < trajet.length; q++) { const [A, B] = [trajet[q - 1], trajet[q]], s = Math.hypot(B[0] - A[0], B[1] - A[1], B[2] - A[2]), k = cle(B[0], B[2]); l += s; montee += Math.max(0, B[1] - A[1]); if (T.profondeur(B[0], B[2]) > 1.1) nage += s; if (M.route[k]) route += s; B.push(l); } trajet[0].push(0);
  return { trajet, longueur: l, montee, nage, route };
}

/* ---------- Ce qu'on voit d'un point ---------- */
export function champDeVision(T, x, z, hauteur = 1.6, rayon = 500) {
  const { px, pas, cle } = T, vu = new Uint8Array(N * N), c = Math.ceil(rayon / pas), k0 = cle(x, z), i0 = k0 % N, j0 = k0 / N | 0; let total = 0, oui = 0;
  for (let j = Math.max(0, j0 - c); j <= Math.min(N - 1, j0 + c); j++) for (let i = Math.max(0, i0 - c); i <= Math.min(N - 1, i0 + c); i++) { const X = px(i), Z = px(j); if (Math.hypot(X - x, Z - z) > rayon) continue; total++; const v = T.voit(x, z, hauteur, X, Z, 1.6); vu[j * N + i] = v ? 2 : 1; if (v) oui++; }
  const pres = T.routes.filter(([X, Z]) => Math.hypot(X - x, Z - z) < rayon);
  return { vu, part: total ? oui / total : 0, routes: pres.length ? pres.filter(([X, Z]) => T.voit(X, Z, 1.6, x, z, hauteur)).length / pres.length : null };
}
