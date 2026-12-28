// Vérifie chaque plan : pas de pièce en double ou dans le vide, chaque porte dans son cadre, aucun trou menant à l'armoire.
import assert from 'assert/strict';
import { readFileSync } from 'fs';
import { chemin, estCote, pieces, voisins } from '../app/plan.js';

const { builds } = JSON.parse(readFileSync(new URL('../app/data/builds.json', import.meta.url)));
const CADRE = { tole: 'porte', boisee: 'porte', blindee: 'porte', garage: 'cadre', barreaux: 'fenetre', echelle: 'trappe' };
const PORTES = { 'depart-2x1': 2, hexagone: 3, 'compact-2x2': 4, 'ruche-2x2': 5, 'coffre-fort': null, 'coeur-3x3': 6, forteresse: 8, 'base-raid': 2, tour: 3 };
const dedans = (p, q) => p.every((a, i) => { const b = p[(i + 1) % p.length]; return (b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0]) > -.05; });

for (const b of builds) {
  const V = voisins(b.cellules), pose = new Map(), ou = p => `${estCote(p.t) ? V.cle(...p.r) : Array.isArray(p.r) ? p.r[0] : p.r}@${p.niv}`;
  for (const p of pieces(b)) {
    const n = Array.isArray(p.r) ? p.r[0] : p.r;
    assert.ok(b.cellules[n], `${b.id} : cellule ${n} inconnue`);
    const k = ou(p), l = pose.get(k) || [];
    if (CADRE[p.t]) { assert.ok(l.includes(CADRE[p.t]), `${b.id} : ${p.t} sans ${CADRE[p.t]} en ${k}`); assert.ok(!l.includes(p.t), `${b.id} : ${p.t} en double en ${k}`); }
    else if (p.mat) assert.ok(!l.some(t => estCote(t) === estCote(p.t) && !CADRE[t] && ['fondation', 'sol', 'trappe', 'mur', 'porte', 'fenetre', 'cadre', 'demi', 'muret'].includes(t)), `${b.id} : ${p.t} en double en ${k} (${l})`);
    else if (!estCote(p.t)) assert.ok(dedans(b.cellules[n], [0, 1].map(i => b.cellules[n].reduce((s, q) => s + q[i], 0) / b.cellules[n].length + (p.r[i + 1] || 0))), `${b.id} : ${p.t} sort de ${n}`);
    pose.set(k, [...l, p.t]);
  }
  for (const p of pieces(b)) if (!estCote(p.t) && !p.mat && !CADRE[p.t]) assert.ok((pose.get(`${p.r[0]}@${p.niv}`) || []).some(t => ['fondation', 'sol', 'trappe'].includes(t)), `${b.id} : ${p.t} posé dans le vide`);
  const partout = chemin(b, () => 1), portes = chemin(b, s => s.includes('.') && !/^(door|wall\.frame|floor\.ladder)/.test(s) ? Infinity : 1);
  assert.ok(partout.cout >= 1, `${b.id} : l'armoire est ouverte sur dehors`);
  assert.equal(portes?.cout ?? null, PORTES[b.id], `${b.id} : ${portes?.casse}`);
}
console.log(`builds ok (${builds.length})`);
