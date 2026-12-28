// Vérifie les données du jeu : aucun identifiant perdu, aucune recette vide, et les chiffres de raid connus. node tests/donnees.mjs
import assert from 'assert/strict';
import { readdirSync, readFileSync } from 'fs';
import { decomposer, melange, soufreUnite, unites } from '../app/calculs.js';
import { LIEUX } from '../outils/monuments.mjs';

const app = new URL('../app/', import.meta.url), J = f => JSON.parse(readFileSync(new URL(`data/${f}.json`, app)));
const { objets, categories } = J('objets'), O = new Map(objets.map(o => [o.id, o])), raid = J('raid'), jeu = J('jeu'), { builds } = J('builds'), { monuments, prefabs } = J('monuments'), { sources } = J('sources');
const connu = (id, ou) => assert.ok(O.has(id), `${ou} : objet « ${id} » inconnu`);

// Objets : identifiants uniques, catégorie connue, recettes et recyclage vers des objets qui existent.
assert.equal(O.size, objets.length); assert.ok(O.size > 900);
for (const o of objets) {
  assert.ok(o.nom && Object.hasOwn(categories, o.cat), `${o.id} : nom ou catégorie`);
  if (o.fab) { assert.ok(Object.keys(o.fab.i).length, `${o.id} : recette vide`); assert.ok(o.fab.n >= 1); for (const [i, q] of Object.entries(o.fab.i)) { connu(i, o.id); assert.ok(q > 0, `${o.id} : ${i}`); } decomposer(O, { [o.id]: 1 }); }
  for (const i of [...Object.keys(o.rec?.i || {}), ...(o.avec || [])]) connu(i, o.id);
  for (const t of o.trouve || []) if (t[2] != null && Array.isArray(t)) assert.ok(t[2] > 0 && t[2] <= 100, `${o.id} : chance ${t}`);
}

// Raid : soufre par explosif et nombre d'unités, recoupés sur les tableaux de joueurs (voir sources.json).
for (const [id, s] of Object.entries({ 'explosive.timed': 2200, 'ammo.rocket.basic': 1400, 'ammo.rocket.hv': 200, 'ammo.rocket.fire': 300, 'explosive.satchel': 480, 'grenade.beancan': 120, 'ammo.rifle.explosive': 25 })) assert.equal(soufreUnite(O, id), s, id);
const S = new Map(raid.structures.map(s => [s.id, s])), ordre = ['explosive.timed', 'ammo.rocket.basic', 'explosive.satchel', 'ammo.rifle.explosive'];
for (const [id, n] of Object.entries({ 'objet.door.hinged.metal': [1, 2, 4, 63], 'objet.wall.frame.garagedoor': [2, 3, 9, 150], 'objet.door.hinged.toptier': [3, 5, 15, 250], 'mur.pierre': [2, 4, 10, 185], 'mur.metal': [4, 8, 23, 400], 'mur.blinde': [8, 15, 46, 799] })) assert.deepEqual(ordre.map(e => unites(S.get(id), e)), n, id);
const prix = e => soufreUnite(O, e), tous = raid.explosifs.map(x => x.id);
for (const s of raid.structures) {
  if (s.objet) connu(s.objet, s.id); else assert.ok(jeu.blocs.some(b => b.id === s.bloc), s.id);
  const m = melange(s, tous, prix), d = Object.entries(m.unites).reduce((t, [e, n]) => t + s.d[e] * n, 0);
  assert.ok(d >= s.pv - 1e-6, `${s.id} : le mélange ne casse pas`);
  for (const e of tous) assert.ok(m.cout <= unites(s, e) * prix(e), `${s.id} : ${e} seul coûte moins que « le moins cher »`);
}

// Entretien, électricité, builds, monuments et sources.
for (const id of [...jeu.entretenus, ...Object.keys(jeu.entretienFixe)]) { connu(id, 'entretien'); assert.ok(O.get(id).fab, `${id} : pas de prix`); }
for (const b of jeu.blocs) for (const c of Object.values(b.cout)) for (const r of Object.keys(c)) connu(r, b.id);
for (const b of builds) for (const k of Object.keys(b.compte)) { const [id, mat] = k.split(':'); if (mat) assert.ok(jeu.blocs.find(x => x.id === id)?.cout[mat], `${b.id} : ${k}`); else connu(id, b.id); }
const M = new Set(monuments.map(m => m.id)); assert.equal(M.size, monuments.length);
for (const s of Object.keys(LIEUX)) assert.ok(M.has(s), `lieu sans fiche : ${s}`);
for (const s of Object.values(prefabs).flat()) if (typeof s === 'string' && Object.hasOwn(LIEUX, s)) assert.ok(M.has(s), s);
for (const f of readdirSync(new URL('pages/', app))) for (const [, s] of readFileSync(new URL('pages/' + f, app), 'utf8').matchAll(/source="([a-z]+)"/g)) assert.ok(sources[s]?.date && sources[s].type, `${f} : source « ${s} »`);
console.log(`données ok (${objets.length} objets, ${raid.structures.length} structures, ${monuments.length} monuments)`);
