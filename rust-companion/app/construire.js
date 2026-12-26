// Créateur de base : où une pièce peut se poser, ce qui tient encore debout, et le plan glissé dans un lien.
// Pur calcul, testé dans tests/construire.mjs. Un plan = { nom, cellules, p: [{ t, mat, niv, r }] }, avec les mêmes références que plan.js.
import { cote, estCote, OBJET, pieces, voisins } from './plan.js';

export const MATS = ['paille', 'bois', 'pierre', 'metal', 'blinde'];
export const SOLS = ['fondation', 'sol', 'trappe'], PANS = ['mur', 'porte', 'fenetre', 'cadre', 'demi', 'muret'];
export const CADRE = { tole: 'porte', boisee: 'porte', blindee: 'porte', garage: 'cadre', barreaux: 'fenetre', echelle: 'trappe' };
export const MEUBLES = ['tc', 'coffre', 'four', 'sac', 'lit', 'etabli1', 'etabli2', 'etabli3', 'tourelle'];
export const LIMITE = { cellules: 150, pieces: 1500, niveaux: 12 };
const TYPES = [...SOLS, ...PANS, ...Object.keys(OBJET)], h3 = 3 * Math.sqrt(3) / 2;

export const vide = nom => ({ nom, cellules: {}, p: [] });
// Le plan tel que le lisent les calculs et le dessin. L'ordre des pièces ne change pas : une pièce garde son numéro.
export const lisible = b => ({ ...b, etapes: [{ t: '', d: '', p: b.p.map(x => [x.t, x.mat, x.niv, [x.r]]) }] });
export const depuisBuild = b => ({ nom: b.nom, cellules: b.cellules, p: pieces(b).map(({ t, mat, niv, r }) => ({ t, mat, niv, r })) });
export const milieu = pts => [0, 1].map(i => pts.reduce((s, p) => s + p[i], 0) / pts.length);
const nomDe = r => Array.isArray(r) ? r[0] : r;

/* ---------- Aimantation ---------- */

// Deux formes convexes se chevauchent-elles, à 5 cm près ?
export function chevauche(A, B) {
  for (const P of [A, B]) for (let i = 0; i < P.length; i++) {
    const [[ax, ay], [bx, by]] = cote(P, i), n = [by - ay, ax - bx], l = Math.hypot(...n), d = X => X.map(p => (p[0] * n[0] + p[1] * n[1]) / l), a = d(A), b = d(B);
    if (Math.max(...a) < Math.min(...b) + .05 || Math.max(...b) < Math.min(...a) + .05) return false;
  }
  return true;
}
const dedans = (P, q) => P.every((_, i) => { const [a, b] = cote(P, i); return (b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0]) >= 0; });

function repere(b) {
  const V = voisins(b.cellules), sols = new Map(), pans = new Map(), portes = new Map();
  b.p.forEach((p, i) => { if (estCote(p.t)) (CADRE[p.t] ? portes : pans).set(`${V.cle(...p.r)}@${p.niv}`, i); else if (SOLS.includes(p.t)) sols.set(`${p.r}@${p.niv}`, i); });
  return { V, sols, pans, portes };
}
const porteur = p => p && ['mur', 'porte', 'fenetre', 'cadre'].includes(p.t);

// Toutes les places libres pour un outil { t, forme } à un étage. Chacune : { r | pts, c: centre }.
export function places(b, { t, forme = 4 }, niv) {
  const { V, sols, pans } = repere(b), C = b.cellules, noms = Object.keys(C).filter(n => C[n].length < 5), L = [];   // plus de 4 côtés : une enceinte, qui ne porte rien
  if (SOLS.includes(t)) {
    if ((t === 'fondation') !== !niv) return [];
    if (!noms.length) return niv ? [] : [{ pts: forme === 4 ? [[-1.5, -1.5], [1.5, -1.5], [1.5, 1.5], [-1.5, 1.5]] : [[-1.5, -h3 / 3], [1.5, -h3 / 3], [0, h3 * 2 / 3]], c: [0, 0] }];
    for (const n of noms) {
      const pris = sols.has(`${n}@${niv}`);
      // Au-dessus d'une pièce déjà dessinée : il faut un mur dessous ou un sol à côté.
      if (!pris && C[n].length === forme && niv + (t === 'fondation') > 0 && (!niv || C[n].some((_, i) => porteur(b.p[pans.get(`${V.cle(n, i)}@${niv - 1}`)]) || (V.de(n, i) && sols.has(`${V.de(n, i)[0]}@${niv}`))))) L.push({ r: n, pts: C[n], c: milieu(C[n]) });
      if (pris && t === 'trappe' && b.p[sols.get(`${n}@${niv}`)].t === 'sol' && C[n].length === forme) L.push({ r: n, pts: C[n], c: milieu(C[n]) });
      if (!pris) continue;
      C[n].forEach((_, i) => {
        if (V.de(n, i)) return;
        const [p, q] = cote(C[n], i), k = [(q[1] - p[1]) / 3, (p[0] - q[0]) / 3], d = forme === 4 ? 3 : h3;
        const pts = forme === 4 ? [q, p, [p[0] + k[0] * d, p[1] + k[1] * d], [q[0] + k[0] * d, q[1] + k[1] * d]] : [q, p, [(p[0] + q[0]) / 2 + k[0] * d, (p[1] + q[1]) / 2 + k[1] * d]];
        if (noms.length < LIMITE.cellules && !noms.some(m => chevauche(C[m], pts)) && !L.some(x => !x.r && Math.hypot(x.c[0] - milieu(pts)[0], x.c[1] - milieu(pts)[1]) < .1)) L.push({ pts: coller(C, pts), c: milieu(pts) });
      });
    }
  } else if (estCote(t)) {
    const vus = new Set();
    for (const n of noms) C[n].forEach((_, i) => {
      const k = V.cle(n, i); if (vus.has(k)) return;
      const w = V.de(n, i); if (!sols.has(`${n}@${niv}`) && !(w && sols.has(`${w[0]}@${niv}`)) && !(niv && porteur(b.p[pans.get(`${k}@${niv - 1}`)]))) return;
      const [p, q] = cote(C[n], i); vus.add(k); L.push({ r: [n, i], c: [(p[0] + q[0]) / 2, (p[1] + q[1]) / 2] });
    });
  } else if (t === 'echelle') { for (const n of noms) if (['trappe', 'sol'].includes(b.p[sols.get(`${n}@${niv}`)]?.t)) L.push({ r: n, c: milieu(C[n]) }); }
  return L;
}
// Un sommet à moins de 5 cm d'un autre prend exactement sa place : les côtés communs restent reconnus.
const coller = (C, pts) => pts.map(p => { for (const P of Object.values(C)) for (const q of P) if (Math.hypot(q[0] - p[0], q[1] - p[1]) < .05) return q; return p.map(x => Math.round(x * 1000) / 1000); });

// La place la plus proche du pointeur, [x, y] en mètres sur le plan. Un meuble se cale dos au mur le plus proche ; quart = quarts de tour en plus.
export function viser(b, outil, niv, [x, y], quart = 0, taille = [1, 1]) {
  if (!MEUBLES.includes(outil.t)) {
    const l = places(b, outil, niv).map(o => ({ ...o, d: Math.hypot(o.c[0] - x, o.c[1] - y) })).sort((a, c) => a.d - c.d)[0];
    return l && l.d < (Object.keys(b.cellules).length ? 3.2 : 1e9) ? l : null;
  }
  const { sols } = repere(b), n = Object.keys(b.cellules).find(k => sols.has(`${k}@${niv}`) && dedans(b.cellules[k], [x, y])); if (!n) return null;
  const P = b.cellules[n], g = milieu(P), bords = P.map((_, i) => { const [p, q] = cote(P, i), l = Math.hypot(q[0] - p[0], q[1] - p[1]), k = [-(q[1] - p[1]) / l, (q[0] - p[0]) / l]; return { k, d: (x - p[0]) * k[0] + (y - p[1]) * k[1], p, a: Math.atan2(q[1] - p[1], q[0] - p[0]) }; }), pres = bords.reduce((a, c) => c.d < a.d ? c : a);
  const a = pres.a + quart * Math.PI / 2, demi = k => (Math.abs(k[0] * Math.cos(a) + k[1] * Math.sin(a)) * taille[0] + Math.abs(k[1] * Math.cos(a) - k[0] * Math.sin(a)) * taille[1]) / 2 + .12;
  let u = [x, y]; for (let k = 0; k < 6; k++) for (const o of bords) { const m = (u[0] - o.p[0]) * o.k[0] + (u[1] - o.p[1]) * o.k[1] - demi(o.k); if (m < 0 || (o === pres && m < .45 && !k)) u = [u[0] - o.k[0] * m, u[1] - o.k[1] * m]; }
  return { r: [n, ...[u[0] - g[0], u[1] - g[1]].map(z => Math.round(z * 100) / 100), Math.round(a * 180 / Math.PI) % 360], c: u };
}

/* ---------- Modifier ---------- */

export function poser(b, { t, mat }, niv, place) {
  if (b.p.length >= LIMITE.pieces) return b;
  const { V, sols, pans, portes } = repere(b), P = b.p.slice(), C = { ...b.cellules }, enlever = new Set();
  let r = place.r;
  if (SOLS.includes(t)) {
    if (!r) { let i = 1; while (C['c' + i]) i++; C[r = 'c' + i] = place.pts; }
    const k = sols.get(`${r}@${niv}`);
    if (k != null) { if (P[k].t === t && P[k].mat === mat) return b; P[k] = { ...P[k], t, mat }; P.forEach((p, i) => { if (t !== 'trappe' && p.t === 'echelle' && p.r === r && p.niv === niv) enlever.add(i); }); } else P.push({ t, mat, niv, r });
  } else if (estCote(t)) {
    const k = `${V.cle(...r)}@${niv}`, pan = pans.get(k), porte = portes.get(k), cadre = CADRE[t] || t;
    if (pan == null) P.push({ t: cadre, mat: mat || 'pierre', niv, r }); else if (P[pan].t !== cadre || (!CADRE[t] && P[pan].mat !== mat)) P[pan] = { ...P[pan], t: cadre, mat: CADRE[t] ? P[pan].mat : mat }; else if (!CADRE[t]) return b;
    if (porte != null && (CADRE[t] || CADRE[P[porte].t] !== cadre)) enlever.add(porte);
    if (CADRE[t]) P.push({ t, mat: null, niv, r });
  } else if (t === 'echelle') {
    const k = sols.get(`${r}@${niv}`); if (k == null || P.some(p => p.t === t && p.r === r && p.niv === niv)) return b;
    P[k] = { ...P[k], t: 'trappe' }; P.push({ t, mat: null, niv, r });
  } else { if (t === 'tc') P.forEach((p, i) => p.t === 'tc' && enlever.add(i)); P.push({ t, mat: null, niv, r }); }
  return nettoyer({ ...b, cellules: C, p: P.filter((_, i) => !enlever.has(i)) });
}
// Cellules sans aucune pièce : on les oublie.
const nettoyer = b => { const u = new Set(b.p.map(p => nomDe(p.r))); return { ...b, cellules: Object.fromEntries(Object.entries(b.cellules).filter(([n]) => u.has(n))) }; };

// Ce qui repose encore sur quelque chose. shortcut: on suit les appuis, pas le pourcentage de stabilité du jeu ; à reprendre si Facepunch publie ses règles.
export function tenues(b) {
  const { V, sols, pans } = repere(b), oui = new Set(), a = k => k != null && oui.has(k);
  const tient = p => {
    if (['fondation', 'rempart', 'portail'].includes(p.t)) return true;
    if (p.t === 'sol' || p.t === 'trappe') return b.cellules[p.r].some((_, i) => { const m = pans.get(`${V.cle(p.r, i)}@${p.niv - 1}`), w = V.de(p.r, i); return (a(m) && porteur(b.p[m])) || (w && a(sols.get(`${w[0]}@${p.niv}`))); });
    if (estCote(p.t)) { const k = V.cle(...p.r); if (CADRE[p.t]) return a(pans.get(`${k}@${p.niv}`)) && b.p[pans.get(`${k}@${p.niv}`)].t === CADRE[p.t]; const w = V.de(...p.r), m = pans.get(`${k}@${p.niv - 1}`); return a(sols.get(`${p.r[0]}@${p.niv}`)) || (w && a(sols.get(`${w[0]}@${p.niv}`))) || (a(m) && porteur(b.p[m])); }
    return a(sols.get(`${nomDe(p.r)}@${p.niv}`)) && (p.t !== 'echelle' || b.p[sols.get(`${p.r}@${p.niv}`)].t === 'trappe');
  };
  for (let n = -1; n !== oui.size;) { n = oui.size; b.p.forEach((p, i) => { if (!oui.has(i) && tient(p)) oui.add(i); }); }
  return oui;
}
export function retirer(b, i) {
  const p = { ...b, p: b.p.filter((_, k) => k !== i) }, oui = tenues(p);
  return nettoyer({ ...p, p: p.p.filter((_, k) => oui.has(k)) });
}
export const ameliorer = (b, i, mat) => b.p[i]?.mat && b.p[i].mat !== mat ? { ...b, p: b.p.map((p, k) => k === i ? { ...p, mat } : p) } : b;
export const toutEn = (b, mat) => ({ ...b, p: b.p.map(p => p.mat ? { ...p, mat } : p) });

// Raccourcis : un mur sur chaque côté extérieur encore vide, un sol au-dessus de chaque pièce.
export function entourer(b, mat, niv) {
  const { V, sols, pans } = repere(b), P = b.p.slice();
  for (const [n, pts] of Object.entries(b.cellules)) if (sols.has(`${n}@${niv}`)) pts.forEach((_, i) => { const w = V.de(n, i); if (!(w && sols.has(`${w[0]}@${niv}`)) && !pans.has(`${V.cle(n, i)}@${niv}`)) P.push({ t: 'mur', mat, niv, r: [n, i] }); });
  return P.length > LIMITE.pieces ? b : { ...b, p: P };
}
export function couvrir(b, mat, niv) {
  const { sols } = repere(b), P = b.p.slice();
  for (const n of Object.keys(b.cellules)) if (sols.has(`${n}@${niv}`) && !sols.has(`${n}@${niv + 1}`)) P.push({ t: 'sol', mat, niv: niv + 1, r: n });
  const s = { ...b, p: P }, oui = tenues(s);
  return P.length > LIMITE.pieces || niv + 1 > LIMITE.niveaux ? b : { ...s, p: P.filter((_, i) => oui.has(i)) };
}

/* ---------- Lien ---------- */

const flux = async (octets, f) => new Uint8Array(await new Response(new Blob([octets]).stream().pipeThrough(f)).arrayBuffer());
const base64 = o => btoa(Array.from(o, c => String.fromCharCode(c)).join('')).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
export async function versLien(b) {
  const noms = Object.keys(b.cellules), G = new Map();
  for (const p of b.p) { const k = [TYPES.indexOf(p.t), MATS.indexOf(p.mat), p.niv].join(), n = noms.indexOf(nomDe(p.r)); G.set(k, [...G.get(k) || [], ...(!Array.isArray(p.r) ? [n] : [n, ...p.r.slice(1).map((x, i) => estCote(p.t) || i === 2 ? x : Math.round(x * 100))])]); }
  return base64(await flux(new TextEncoder().encode(JSON.stringify([1, b.nom, noms.map(n => b.cellules[n].flat().map(x => Math.round(x * 1000))), [...G].map(([k, l]) => [...k.split(',').map(Number), l])])), new CompressionStream('deflate-raw')));
}
// Un lien vient de n'importe qui : tout est vérifié avant d'entrer dans l'appli.
export async function depuisLien(texte) {
  const faux = () => { throw new Error('Ce lien de base est abîmé'); };
  if (texte.length > 20000) faux();
  let d; try { d = JSON.parse(new TextDecoder().decode(await flux(Uint8Array.from(atob(texte.replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0)), new DecompressionStream('deflate-raw')))); } catch { faux(); }
  const [v, nom, C, G] = Array.isArray(d) ? d : [], entier = (x, a, z) => Number.isInteger(x) && x >= a && x <= z;
  if (v !== 1 || !Array.isArray(C) || !Array.isArray(G) || !C.length || C.length > LIMITE.cellules) faux();
  const cellules = Object.fromEntries(C.map((c, i) => { if (!Array.isArray(c) || c.length < 6 || c.length > 48 || c.length % 2 || !c.every(x => entier(x, -3e5, 3e5))) faux(); return ['c' + (i + 1), c.reduce((r, x, k) => (k % 2 ? r.at(-1).push(x / 1000) : r.push([x / 1000]), r), [])]; })), p = [];
  for (const g of G) {
    if (!Array.isArray(g) || !Array.isArray(g[3])) faux();
    const [ti, mi, niv, l] = g, t = TYPES[ti], bloc = SOLS.includes(t) || PANS.includes(t), pas = estCote(t) ? 2 : MEUBLES.includes(t) ? 4 : 1;
    if (!t || !entier(niv, 0, LIMITE.niveaux) || (bloc ? !MATS[mi] : mi !== -1) || l.length % pas || !l.every(x => entier(x, -3600, 3600)) || p.length + l.length / pas > LIMITE.pieces) faux();
    for (let i = 0; i < l.length; i += pas) { const n = 'c' + (l[i] + 1); if (!cellules[n] || (pas === 2 && !cellules[n][l[i + 1]])) faux(); p.push({ t, mat: bloc ? MATS[mi] : null, niv, r: pas === 1 ? n : pas === 2 ? [n, l[i + 1]] : [n, l[i + 1] / 100, l[i + 2] / 100, l[i + 3]] }); }
  }
  const b = nettoyer({ nom: String(nom || 'Base partagée').slice(0, 60), cellules, p }), oui = tenues(b);
  return { ...b, p: b.p.filter((_, i) => oui.has(i)) };
}

/* ---------- Poser la base sur la carte ---------- */
// Centre et coins des fondations, en mètres.
export function emprise(b) {
  const l = b.p.filter(p => p.t === 'fondation').flatMap(p => b.cellules[[p.r].flat()[0]]); if (!l.length) return null;
  const c = [0, 1].map(k => { const v = l.map(p => p[k]); return (Math.min(...v) + Math.max(...v)) / 2; });
  return { c, coins: l.map(p => [p[0] - c[0], p[1] - c[1]]) };
}
// Terrain le plus bas et le plus haut sous les fondations. rot : radians, dans le sens des aiguilles d'une montre.
export function assise(b, alt, x, z, rot = 0) {
  const C = Math.cos(rot), S = Math.sin(rot), h = emprise(b).coins.map(([p, q]) => alt(x + p * C + q * S, z - p * S + q * C));
  return { bas: Math.min(...h), haut: Math.max(...h) };
}
