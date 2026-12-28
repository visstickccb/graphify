// Créateur de base et raid simulé : aimantation, appuis, liens, tirs.
import assert from 'assert/strict';
import { readFileSync } from 'fs';
import * as K from '../app/construire.js';
import { creerAssaut } from '../app/assaut.js';
import { chemin, compter, estCote, voisins } from '../app/plan.js';
import { melange, soufreUnite } from '../app/calculs.js';

const lire = f => JSON.parse(readFileSync(new URL('../app/data/' + f, import.meta.url)));
const { builds } = lire('builds.json'), raid = lire('raid.json'), O = lire('objets.json'), objets = O.objets ? new Map(O.objets.map(o => [o.id, o])) : new Map(Object.entries(O));
const soufre = Object.fromEntries(raid.explosifs.map(x => [x.id, soufreUnite(objets, x.id) || Infinity])), tous = raid.explosifs.map(x => x.id);

// Les plans de la bibliothèque tiennent tous debout, et survivent à un aller-retour par lien.
for (const x of builds) {
  const b = K.depuisBuild(x); assert.equal(K.tenues(b).size, b.p.length, x.id);
  const lien = await K.versLien(b), r = await K.depuisLien(lien);
  assert.deepEqual(compter(K.lisible(r)), compter(x), x.id); assert.ok(lien.length < 1900, `${x.id} : lien de ${lien.length} caractères, trop long pour Discord`);
}
for (const t of ['', 'abc', 'a'.repeat(30000), await K.versLien({ nom: 'x', cellules: {}, p: [] })]) await assert.rejects(K.depuisLien(t), /abîmé/);

// Une petite base posée au pointeur.
let b = K.vide('Essai'); const la = (t, mat, niv, xy, forme = 4) => { const p = K.viser(b, { t, forme }, niv, xy); assert.ok(p, `${t} en ${xy}`); b = K.poser(b, { t, mat }, niv, p); };
la('fondation', 'pierre', 0, [9, 9]); la('fondation', 'pierre', 0, [2.6, .2]); la('fondation', 'pierre', 0, [.1, 2.4], 3);
assert.equal(Object.keys(b.cellules).length, 3); assert.equal([...voisins(b.cellules).tous.values()].filter(l => l.length === 2).length, 2, 'deux côtés communs');
b = K.entourer(b, 'pierre', 0); assert.equal(b.p.filter(p => p.t === 'mur').length, 7);
la('tole', null, 0, [3, -1.5]); assert.deepEqual(['porte', 'tole'].map(t => b.p.filter(p => p.t === t).length), [1, 1]); assert.equal(b.p.filter(p => p.t === 'mur').length, 6, 'le mur devient un encadrement');
la('mur', 'metal', 0, [3, -1.5]); assert.equal(b.p.filter(p => p.t === 'tole').length, 0, 'plus d’encadrement, plus de porte'); la('tole', null, 0, [3, -1.5]);
b = K.couvrir(b, 'pierre', 0); assert.equal(b.p.filter(p => p.t === 'sol').length, 3); la('tc', null, 0, [-1, -1]); la('tc', null, 0, [-1, 0]); assert.equal(b.p.filter(p => p.t === 'tc').length, 1, 'une seule armoire');
const avant = b.p.length, fond = b.p.findIndex(p => p.t === 'fondation'); assert.ok(K.retirer(b, fond).p.length < avant - 1, 'sans fondation, ce qui est dessus tombe');

// Trois mille gestes au hasard : jamais deux pièces au même endroit, rien dans le vide, aucune forme qui se chevauche.
let g = 5; const h = n => (g = g * 48271 % 2147483647) % n, T = ['fondation', 'fondation', 'sol', ...K.SOLS, ...K.PANS, ...Object.keys(K.CADRE), ...K.MEUBLES];
let f = K.vide('Hasard');
for (let i = 0; i < 3000; i++) {
  const t = T[h(T.length)], niv = t === 'fondation' ? 0 : h(4), place = K.viser(f, { t, forme: h(2) ? 4 : 3 }, niv, [h(180) / 10 - 9, h(180) / 10 - 9], h(4), [1, .6]);
  f = h(25) || f.p.length < 60 ? place ? K.poser(f, { t, mat: K.SOLS.includes(t) || K.PANS.includes(t) ? K.MATS[h(5)] : null }, niv, place) : f : K.retirer(f, h(f.p.length));
}
const V = voisins(f.cellules), pris = new Set(), C = Object.values(f.cellules);
for (const p of f.p) { if (K.MEUBLES.includes(p.t)) continue; const k = `${estCote(p.t) ? V.cle(...p.r) : p.r}@${p.niv}/${K.CADRE[p.t] ? 'v' : 'b'}`; assert.ok(!pris.has(k), k); pris.add(k); }
C.forEach((a, i) => C.slice(i + 1).forEach(c => assert.ok(!K.chevauche(a, c)))); assert.equal(K.tenues(f).size, f.p.length); assert.ok(f.p.length > 150, `${f.p.length} pièces`);
assert.deepEqual(compter(K.lisible(await K.depuisLien(await K.versLien(f)))), compter(K.lisible(f)));

// Raid : le coût annoncé est celui du chemin, et l'armoire est ouverte une fois tous les coups tirés.
for (const x of builds) {
  const A = creerAssaut(K.depuisBuild(x), { structures: raid.structures, soufre }), s = A.suite(tous);
  const prix = id => melange(raid.structures.find(y => y.id === id || y.objet === id), tous, e => soufre[e])?.cout ?? Infinity;
  assert.equal(s.cout, chemin(x, prix).cout, x.id);
  for (const { i, x: e } of s.coups) assert.ok(A.tirer(i, e), `${x.id} : tir sans effet`);
  assert.ok(Math.abs(A.soufre() - s.cout) < 1e-6); assert.equal(A.suite(tous).cout, 0, x.id); assert.ok(s.pas.every(p => p.i == null || A.tombees.has(p.i)));
}
const A = creerAssaut(b, { structures: raid.structures, soufre }), mur = b.p.findIndex(p => p.t === 'mur' && p.mat === 'pierre'), s = raid.structures.find(y => y.id === 'mur.pierre');
A.tirer(mur, 'explosive.timed'); assert.ok(Math.abs(A.pv[mur] - Math.max(0, s.pv - s.d['explosive.timed'])) < 1e-6);

// Poser une base sur le terrain : pente de 10 % vers l'est, base de 6 m, tournée ou non.
{
  let b = K.vide('Pente'); for (const xy of [[0, 0], [3, 0]]) b = K.poser(b, { t: 'fondation', mat: 'bois' }, 0, K.viser(b, { t: 'fondation', forme: 4 }, 0, xy)); const alt = x => x * .1, h = r => { const a = K.assise(b, alt, 100, 0, r); return +(a.haut - a.bas).toFixed(3); };
  assert.equal(h(0), .6); assert.equal(h(Math.PI / 2), .3); assert.equal(K.emprise(K.vide('x')), null);
}
console.log(`construire ok (${f.p.length} pièces au hasard)`);
