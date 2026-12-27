// Raid du jour : chaque base tient debout et se raide, le raid parfait est jouable avec les règles du jeu, et rien ne coûte moins que lui.
import assert from 'assert/strict';
import { readFileSync } from 'fs';
import { soufreUnite } from '../app/calculs.js';
import { depuisBuild, tenues } from '../app/construire.js';
import { base, baseDuJour, creerPartie, degreDuJour, genre, numero, SOUFRE } from '../app/raid-regles.js';

const lire = f => JSON.parse(readFileSync(new URL('../app/data/' + f, import.meta.url))), { structures, explosifs } = lire('raid.json'), objets = new Map(lire('objets.json').objets.map(o => [o.id, o]));
for (const x of explosifs) assert.equal(SOUFRE[x.id], soufreUnite(objets, x.id), `prix du soufre à recopier : ${x.id}`);
assert.equal(numero(new Date(2026, 11, 27, 23, 59)), 1); assert.equal(numero(new Date(2026, 11, 28)), 2); assert.equal(numero(new Date(2027, 2, 28, 12)), 92, 'le changement d’heure ne saute pas de jour');
assert.deepEqual([1, 2, 3, 7, 8].map(degreDuJour), [2, 0, 0, 2, 2], 'dimanche dur, lundi et mardi simples, samedi et dimanche durs');
assert.deepEqual(baseDuJour(5, structures), baseDuJour(5, structures), 'la même base pour tout le monde');

const vues = { portes: 0, mur: 0, toit: 0, etage: 0, longs: 0 }, t = Date.now(); let pire = 0; const N = 150, formes = new Set();
const jouer = (P, coups) => { for (const { i, x } of coups) { assert.ok(P.aPortee(i), 'pièce hors de portée'); for (let k = 0; k < 2000 && !P.a.tombees.has(i); k++) P.a.tirer(i, x); } return P; };
for (let n = 1; n <= N; n++) {
  const { b, sac, essais } = baseDuJour(n, structures), P = creerPartie(b, sac, structures), m = P.parfait; pire = Math.max(pire, essais); formes.add(JSON.stringify(b.p));
  assert.equal(tenues(b).size, b.p.length); assert.equal(b.p.filter(p => p.t === 'tc').length, 1); assert.ok(!P.gagne() && !P.perdu() && P.reste() === P.budget && P.budget > m.cout);
  assert.ok(P.caches(0).size < P.caches(0, 'tous').size, 'les toits cachent les pièces fermées');
  jouer(P, m.pas); assert.ok(P.gagne(), `n° ${n}`); assert.equal(P.depense(), m.cout); assert.equal(P.etoiles(), 3);
  vues[genre(b, m)]++; vues.longs += m.pas.length > 3; vues.etage += b.p.some(p => p.niv === 2);
  // Un raideur qui tire au hasard ne fait jamais mieux que le raid parfait.
  const H = creerPartie(b, sac, structures); let g = n * 7919; while (!H.gagne() && !H.perdu()) { const o = H.ouvert(), l = b.p.map((_, i) => i).filter(i => H.aPortee(i, o) && H.tarif(i).some(q => q.cout <= H.reste())), i = l[(g = g * 48271 % 2147483647) % l.length]; jouer(H, [{ i, x: H.tarif(i).filter(q => q.cout <= H.reste())[0].x }]); }
  assert.ok(H.reste() >= 0); if (H.gagne()) assert.ok(H.depense() >= m.cout, `n° ${n}`);
}
assert.equal(formes.size, N, 'jamais deux fois la même');
for (const k of ['portes', 'mur', 'toit', 'etage', 'longs']) assert.ok(vues[k] > N * .08, `trop peu de ${k} : ${JSON.stringify(vues)}`);
// Une base dessinée dans l'atelier se joue aussi.
for (const x of lire('builds.json').builds) { const P = creerPartie(depuisBuild(x), ['explosive.timed', 'ammo.rocket.basic', 'explosive.satchel'], structures); if (P.parfait) { jouer(P, P.parfait.pas); assert.ok(P.gagne(), x.id); } }
console.log(`raid du jour : ${N} jours, ${JSON.stringify(vues)}, ${pire} essais au pire, ${((Date.now() - t) / N).toFixed(1)} ms par jour`);
// Le film : une base qui se prête au jeu, et trois lettres dont une seule est la bonne.
globalThis.document = { documentElement: {} }; globalThis.matchMedia = () => ({});
const { baseAFilmer, choisir } = await import('../app/film-du-jour.js'); let g = 5;
for (let k = 0; k < 30; k++) { const P = baseAFilmer(structures, () => (g = g * 48271 % 2147483647) / 2147483647), l = choisir(P, ([x, , y]) => [x, y]); assert.ok(P.n >= 100000 && P.n < 1e6 && P.parfait.pas.length < 6); assert.equal(new Set(l.map(o => o.c)).size, 3); assert.equal(l.filter(o => o.bonne && o.c === P.b.p[P.tc].r[0]).length, 1); assert.ok(l[0].x <= l[1].x && l[1].x <= l[2].x); }
