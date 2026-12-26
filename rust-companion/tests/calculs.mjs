import assert from 'assert/strict';
import * as C from '../app/calculs.js';

const O = new Map(Object.entries({
  'explosive.timed': { fab: { e: 3, t: 30, n: 1, i: { explosives: 20, cloth: 5, techparts: 2 } } },
  explosives: { fab: { e: 3, t: 5, n: 1, i: { gunpowder: 50, lowgradefuel: 3, sulfur: 10, 'metal.fragments': 10 } } },
  gunpowder: { fab: { e: 1, t: 2, n: 10, i: { charcoal: 30, sulfur: 20 } } },
  'ammo.rocket.basic': { fab: { e: 3, t: 10, n: 1, i: { metalpipe: 2, gunpowder: 150, explosives: 10 } } },
}));
// Références connues : 2 200 de soufre par C4, 1 400 par roquette.
assert.equal(C.decomposer(O, { 'explosive.timed': 1 }).base.sulfur, 2200);
assert.equal(C.decomposer(O, { 'ammo.rocket.basic': 1 }).base.sulfur, 1400);
const lot = C.decomposer(O, { 'explosive.timed': 1, 'ammo.rocket.basic': 2 });
assert.equal(lot.base.sulfur, 5000); assert.equal(lot.etapes.at(-1).id === 'explosives', false);
assert.deepEqual(C.decomposer(O, { gunpowder: 11 }).base, { charcoal: 60, sulfur: 40 });          // arrondi au lot
assert.deepEqual(C.decomposer(O, { gunpowder: 5 }, new Set(['gunpowder'])).base, { gunpowder: 5 });  // arrêt demandé
assert.equal(C.dureeFab({ e: 1, t: 8 }, 1), 8); assert.equal(C.dureeFab({ e: 1, t: 8 }, 2), 4); assert.equal(C.dureeFab({ e: 1, t: 8 }, 3), 2);

const mur = { pv: 500, d: { c4: 275, roq: 137.5, sat: 51.5 } };
assert.equal(C.unites(mur, 'c4'), 2); assert.equal(C.unites(mur, 'roq'), 4); assert.equal(C.unites(mur, 'rien'), Infinity);
const prix = { c4: 2200, roq: 1400, sat: 480 }, m = C.melange(mur, ['c4', 'roq', 'sat'], e => prix[e]);
assert.ok(m.cout <= 4400);
assert.ok(Object.entries(m.unites).reduce((s, [e, n]) => s + mur.d[e] * n, 0) >= 500);
assert.equal(m.cout, Object.entries(m.unites).reduce((s, [e, n]) => s + prix[e] * n, 0));
assert.equal(C.melange({ pv: 10, d: {} }, ['c4'], () => 1), null);
// Porte en tôle : 63 balles explosives à 25 de soufre, sans balle comptée en trop.
O.set('balle', { fab: { e: 3, t: 3, n: 2, i: { gunpowder: 20, sulfur: 10 } } });
assert.equal(C.soufreUnite(O, 'balle'), 25); assert.equal(C.soufreUnite(O, 'gunpowder'), 2);
assert.deepEqual(C.melange({ pv: 250, d: { balle: 250 / 63, sat: 62.5 } }, ['sat', 'balle'], e => ({ balle: 25, sat: 480 })[e]), { unites: { balle: 63 }, cout: 1575 });

assert.equal(C.fraction(10), .1); assert.ok(Math.abs(C.fraction(65) - (1.5 + 7.5) / 65) < 1e-12);
assert.ok(Math.abs(C.fraction(200) - (1.5 + 7.5 + 25 + 10 * .333) / 200) < 1e-12);
// Exemples donnés par Facepunch : 6 joueurs +4 %, 12 joueurs +20 %, 300 % au maximum.
for (const [j, t] of [[1, 0], [4, 0], [6, .04], [12, .2], [500, 3]]) assert.ok(Math.abs(C.taxe(j) - t) < 1e-12, 'taxe ' + j);
const e = C.entretien([{ cout: { stones: 300 }, n: 10, bloc: true }, { cout: { wood: 100 }, n: 1, fixe: .2 }], { joueurs: 6, echelle: 2 });
assert.ok(Math.abs(e.jour.stones - 300 * 10 * .1 * 1.04 * 2) < 1e-9); assert.ok(Math.abs(e.jour.wood - 100 * .2 * 1.04 * 2) < 1e-9);
assert.deepEqual(C.autonomie({ stones: 240, wood: 24 }, { stones: 240, wood: 12 }), { heures: 12, limite: 'wood' });

assert.deepEqual(C.recycler({ pile: 20, rec: { scrap: 5 }, fab: null }, 2, .6), { scrap: 12 });
assert.equal(C.recycler({ pile: 1, fab: { n: 1, i: { 'metal.fragments': 100, scrap: 10 } } }, 1, .5)['metal.fragments'], 50);

assert.equal(C.grille(-2250, 2250, 4500), 'A0'); assert.equal(C.grille(-2250 + C.CASE * 26.5, 2250 - C.CASE * 3.5, 4500), 'AA3'); assert.equal(C.grille(9999, 0, 4500), '');
assert.equal(C.longueur([[0, 0], [3, 4], [3, 10]]), 11);
assert.deepEqual(C.circuit([{ o: { produit: 100 }, n: 1 }, { o: { consomme: 10 }, n: 4 }, { o: { capacite: 9000, debit: 50 }, n: 1 }]).solde, 60);
// Wipe du mois : 7 janvier 2027 annoncé par Facepunch, 19 h à Londres, donc 18 h UTC l'été.
for (const [t, w] of [['2026-12-22T10:00Z', '2027-01-07T19:00'], ['2026-12-03T18:59Z', '2026-12-03T19:00'], ['2026-12-03T19:00Z', '2027-01-07T19:00'], ['2026-07-10T00:00Z', '2026-08-06T18:00'], ['2026-09-30T00:00Z', '2026-10-01T18:00']]) assert.equal(new Date(C.wipeForce(Date.parse(t))).toISOString().slice(0, 16), w, t);
console.log('calculs ok');
