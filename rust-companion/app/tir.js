// Un coup dans la 3D : le projectile part, touche, la pièce encaisse. Partagé par l'atelier et le raid du jour.
import { milieu } from './construire.js';
import { estCote } from './plan.js';
import { son } from './son.js';

export const TIR = { 'explosive.timed': ['charge', 1.6, 4], 'explosive.satchel': ['charge', 1.15, 3], 'grenade.beancan': ['charge', .75, 2], 'ammo.rocket.basic': ['roquette', 1.35], 'ammo.rocket.hv': ['roquette', 1], 'ammo.rocket.fire': ['roquette', .8], 'ammo.rifle.explosive': ['balle', .28] };
// W = la vue, a = l'assaut (assaut.js). Rend null si on l'a interrompu, sinon { r } avec ce que rend a.tirer.
export async function tirer(W, a, { i, x, de, vers, fois = 1, vite = () => 1, vivant = () => true }) {
  const [type, force, bips] = TIR[x], d = vers.map((q, k) => q - de[k]), L = Math.hypot(...d) || 1, dir = d.map(q => q / L);
  type === 'balle' ? son.tir() : type === 'roquette' && son.depart();
  await new Promise(ok => W.tirer(de, vers.map((q, k) => q - dir[k] * .12), type, ok, vite())); if (!vivant()) return null;
  if (bips) for (let k = 0; k < bips; k++) { son.bip(); W.fumer(vers.map((q, n) => q - dir[n] * .25), { vie: .12, t0: .16, t1: .05, a: 1, c: [3, .25, .1], feu: 1, monte: 0 }); await new Promise(ok => setTimeout(ok, 230 / vite())); if (!vivant()) return null; }
  let r; for (let k = 0; k < fois && !r?.tombe.length; k++) r = a.tirer(i, x); W.explosion(vers.map((q, k) => q - dir[k] * .2), force); son.boum(force);
  if (r?.tombe.length) { son.casse(); r.tombe.forEach((k, n) => W.briser(k, n ? [0, -.2, 0] : dir, n ? .5 : force)); }
  return { r };
}
// D'où part le tir pour franchir ce pas : devant le mur si on est dehors, du milieu de la pièce sinon. V = voisins(b.cellules), c = le centre de la pièce visée.
export function poste(b, V, pas, c) {
  const p = b.p[pas.i]; if (pas.de !== 'dehors') { const [n, h] = pas.de.split('@'), g = milieu(b.cellules[n]); return estCote(p.t) ? [g[0], h * 3 + 1.4, -g[1]] : [c[0] + .3, c[1] + (p.niv > +h ? -2.2 : 2.2), c[2] + .3]; }
  if (!estCote(p.t)) return [c[0] + 3, c[1] + 6, c[2] + 5];
  const [q, o] = [b.cellules[p.r[0]][p.r[1]], b.cellules[p.r[0]][(p.r[1] + 1) % b.cellules[p.r[0]].length]], k = [(o[1] - q[1]) / 3, (q[0] - o[0]) / 3], s = V.de(...p.r) && `${p.r[0]}@${p.niv}` !== pas.vers ? -1 : 1; return [c[0] + k[0] * 11 * s, 1.5, c[2] - k[1] * 11 * s];
}
// Un tir parti du pointeur : de la caméra, mais jamais de plus de 13 m.
export function duPointeur(W, x, y, vers) { const c = W.rayon(x, y).o, L = Math.hypot(...vers.map((q, k) => q - c[k])), f = Math.max(0, 1 - 13 / L), de = vers.map((q, k) => c[k] + (q - c[k]) * f); de[1] = Math.max(.8, de[1] - 1.2); return de; }
