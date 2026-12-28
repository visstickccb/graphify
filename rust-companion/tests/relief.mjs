// Paquet du relief (aller-retour exact) et raccords du métro.
import assert from 'assert/strict';
import { deballer, emballer, metro, SANS_EAU } from '../app/carte-relief.js';

const n = 32, m = 16, hasard = (() => { let g = 7; return k => (g = g * 48271 % 2147483647) % k; })();
const r = { n, m, taille: 1000, h: Int16Array.from({ length: (n + 1) ** 2 }, () => hasard(65536) - 32768), eau: Int16Array.from({ length: m * m }, () => hasard(3) ? SANS_EAU : hasard(20000)), mat: Uint8Array.from({ length: m * m * 4 }, () => hasard(256)), rocs: Int16Array.from({ length: 24 }, () => hasard(60000) - 30000) };
const d = await deballer(await emballer(r));
for (const k of ['n', 'm', 'taille']) assert.equal(d[k], r[k], k);
for (const k of ['h', 'eau', 'mat', 'rocs']) assert.deepEqual([...d[k]], [...r[k]], k);

// Un tunnel est-ouest de trois pièces, la dernière étant une gare inconnue du fichier : chaque raccord ne compte qu'une fois.
const piece = (id, x, z) => ({ cat: 'Dungeon', id, pos: [x * 108, -60, z * 108], rot: [0, 0, 0], ech: [1, 1, 1] });
const M = metro({ prefabs: [piece(3539287062, 0, 0), piece(3539287062, 1, 0), piece(1139994616, 2, 0), piece(2628217885, 5, 5)] });
assert.equal(M.voies.length, 2); assert.deepEqual(M.gares, [[216, 0]]);
console.log('relief ok');
