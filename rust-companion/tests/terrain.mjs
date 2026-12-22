// Analyses du relief sur une île inventée : une plaine coupée par une crête nord-sud, avec un seul passage au nord.
import assert from 'assert/strict';
import { champDeVision, itineraire, N, ouConstruire, terrain } from '../app/terrain.js';
import { SANS_EAU } from '../app/carte-relief.js';

const n = 512, m = 512, taille = 3000, v = metres => Math.round((metres + 500) / 1000 * 32766), h = new Int16Array((n + 1) ** 2), passage = z => z > 700 && z < 900;
for (let j = 0; j <= n; j++) for (let i = 0; i <= n; i++) { const x = (i / n - .5) * taille, z = (j / n - .5) * taille, bord = 1400 - Math.max(Math.abs(x), Math.abs(z)); h[j * (n + 1) + i] = v(bord < 0 ? -20 : 10 + (passage(z) ? 0 : 120 * Math.max(0, 1 - Math.abs(x) / 60))); }
const mat = new Uint8Array(m * m * 4); for (let k = 0; k < m * m; k++) { mat[k * 4 + 3] = 1; if (k % m < 120) mat[k * 4 + 2] = 255; }
const T = terrain({ n, m, taille, h, eau: new Int16Array(m * m).fill(SANS_EAU), mat, rocs: new Int16Array(0) }, { route: [[10, [[600, -1300], [600, 1300]]]] });

const t = itineraire(T, [-500, 0], [500, 0], {});
assert.ok(t.trajet.some(([, , z]) => z > 690), 'le trajet passe par le col'); assert.ok(t.trajet.every(([x, y, z]) => Math.abs(x) > 60 || passage(z) || y < 60), 'et jamais par la crête');
assert.ok(t.longueur > 1700 && t.longueur < 2600, `longueur ${t.longueur}`);
assert.ok(itineraire(T, [500, -900], [560, 900], { routes: 'suivre' }).route > itineraire(T, [500, -900], [560, 900], { routes: 'eviter' }).route, 'suivre ou éviter la route change le trajet');

const V = champDeVision(T, -300, 0, 1.6, 700), en = (x, z) => V.vu[T.cle(x, z)];
assert.equal(en(-500, 0), 2, 'la plaine se voit'); assert.notEqual(en(300, 0), 2, 'derrière la crête, non');
assert.ok(champDeVision(T, -300, 0, 200, 700).part > V.part, 'de plus haut, on voit plus');

for (const style of ['discret', 'routes', 'monuments', 'ferme']) {
  const r = ouConstruire(T, [], { style });
  assert.equal(r.note.length, N * N); assert.ok(r.lieux.length > 2, style);
  for (const o of r.lieux) { assert.ok(o.alt > 5 && (Math.abs(o.x) > 60 || passage(o.z)), `${style} : ni dans l'eau ni sur la crête`); assert.ok(o.dh < 2, 'sol plat'); assert.ok(o.note >= 0 && o.note <= 100); }
  if (style === 'discret') assert.ok(r.lieux[0].x < -200, 'discret : loin de la route, côté forêt');
  if (style === 'routes') assert.ok(r.lieux[0].route < 120, 'routes : au bord de la route');
}
console.log('terrain ok');
