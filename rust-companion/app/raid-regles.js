// Raid du jour : la base du jour, la même pour tout le monde, et les règles du jeu. Pur calcul, testé dans tests/raid-du-jour.mjs.
import { creerAssaut } from './assaut.js';
import { unites } from './calculs.js';
import { CADRE, lisible, tenues } from './construire.js';
import { chemin, estCote, graphe, voisins } from './plan.js';

// Soufre de chaque explosif, recopié de data/objets.json (470 Ko) pour que la page reste légère ; le test vérifie que rien n'a bougé.
export const SOUFRE = { 'explosive.timed': 2200, 'ammo.rocket.basic': 1400, 'ammo.rocket.hv': 200, 'explosive.satchel': 480, 'ammo.rifle.explosive': 25, 'grenade.beancan': 120, 'ammo.rocket.fire': 300 };
export const DRONE = 300;   // ce que coûte un deuxième passage du drone
// Le numéro du jour, à l'heure du joueur : le n° 1 est le 27 décembre 2026.
export const numero = (d = new Date()) => Math.round((Date.UTC(d.getFullYear(), d.getMonth(), d.getDate()) - Date.UTC(2026, 11, 27)) / 864e5) + 1;

/* ---------- Une base au hasard ---------- */
// La balle explosive n'y est pas : la moins chère partout, elle ôterait le choix. Avec ces sacs, chaque pièce a son explosif.
const SACS = [['explosive.satchel', 'grenade.beancan', 'ammo.rocket.basic'], ['explosive.timed', 'ammo.rocket.basic', 'explosive.satchel'], ['explosive.timed', 'ammo.rocket.basic', 'ammo.rocket.fire'], ['explosive.timed', 'explosive.satchel', 'grenade.beancan']];
const MATS = ['bois', 'pierre', 'metal', 'blinde'], SENS = [[0, -1], [1, 0], [0, 1], [-1, 0]];   // un sens par côté d'une case
// dehors, dedans : rang du matériau ; coeur : ce qu'on ajoute autour de l'armoire. failles : murs restés en bois. pas : longueur du raid parfait.
const DEGRES = [
  { cases: [4, 6], dehors: 1, dedans: 1, coeur: 0, portes: ['boisee', 'boisee', 'tole'], sacs: [0, 1], etage: .3, failles: [1, 2], pas: 3 },
  { cases: [6, 9], dehors: 1, dedans: 1, coeur: 1, portes: ['tole', 'tole', 'tole', 'garage'], sacs: [1, 1, 2, 3], etage: .5, failles: [1, 3], pas: 3 },
  { cases: [9, 13], dehors: 2, dedans: 1, coeur: 2, portes: ['tole', 'tole', 'garage', 'blindee'], sacs: [1, 1, 2, 3], etage: .7, failles: [2, 4], pas: 4 },
];
const MEUBLES = [['coffre', 0, .95, 0], ['four', -.8, .8, 0], ['sac', .8, 0, 0], ['etabli1', 0, .9, 0], ['lit', .8, .3, 0]];

function tirage(graine) {
  let g = graine >>> 0; const h = () => { g = g + 0x6D2B79F5 | 0; let t = Math.imul(g ^ g >>> 15, 1 | g); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  return Object.assign(h, { de: l => l[Math.floor(h() * l.length)], entre: (a, b) => a + Math.floor(h() * (b - a + 1)) });
}
function dessiner(h, D) {
  // Les cases poussent les unes contre les autres, plutôt en paquet qu'en couloir.
  const L = [[0, 0]], n = h.entre(...D.cases), la = (x, y) => L.findIndex(c => c[0] === x && c[1] === y);
  while (L.length < n) { const libres = L.flatMap(([x, y]) => SENS.map(([a, b]) => [x + a, y + b])).filter(c => la(...c) < 0); L.push(h.de(libres.flatMap(c => Array(SENS.filter(([a, b]) => la(c[0] + a, c[1] + b) >= 0).length ** 2).fill(c)))); }
  const nom = i => 'c' + (i + 1), cellules = Object.fromEntries(L.map(([x, y], i) => [nom(i), [[-1.5, -1.5], [1.5, -1.5], [1.5, 1.5], [-1.5, 1.5]].map(([a, b]) => [x * 3 + a, y * 3 + b])]));
  const vois = i => SENS.map(([a, b]) => la(L[i][0] + a, L[i][1] + b)), p = [], met = (t, mat, niv, r) => p.push({ t, mat, niv, r }), mat = (k, d = 0) => MATS[Math.min(3, k + d + (h() < .1 ? 1 : 0))];
  // L'armoire au plus à l'abri, puis un arbre de portes qui en part ; l'entrée est la feuille la plus loin.
  const abri = i => vois(i).filter(j => j >= 0).length, tc = h.de(L.map((_, i) => i).filter(i => abri(i) === Math.max(...L.map((_, j) => abri(j))))), par = new Map([[tc, -1]]), prof = new Map([[tc, 0]]), pile = [tc];
  while (pile.length) { const i = pile.at(-1), l = vois(i).filter(j => j >= 0 && !par.has(j)); if (!l.length) { pile.pop(); continue; } const j = h.de(l); par.set(j, i); prof.set(j, prof.get(i) + 1); pile.push(j); }
  const bord = L.map((_, i) => i).filter(i => i !== tc && vois(i).includes(-1)).sort((a, b) => prof.get(b) - prof.get(a))[0], seuil = h.de([0, 1, 2, 3].filter(k => vois(bord)[k] < 0));
  // Des cases sans porte : une épaisseur de mur en plus, que rien n'annonce du dehors.
  const pleines = new Set(L.map((_, i) => i).filter(i => i !== tc && i !== bord && ![...par.values()].includes(i) && h() < .4));
  const porte = (r, t, m, niv = 0) => { met(t === 'garage' ? 'cadre' : 'porte', m, niv, r); met(t, null, niv, r); };
  const haut = new Set(); if (h() < D.etage) { haut.add(tc); for (const j of vois(tc)) if (j >= 0 && h() < .6) haut.add(j); }
  L.forEach((_, i) => {
    met('fondation', 'pierre', 0, nom(i));
    vois(i).forEach((j, k) => {
      const r = [nom(i), k], coeur = i === tc || j === tc;
      if (j < 0) { if (i === bord && k === seuil) porte(r, h.de(D.portes), mat(D.dehors)); else if (h() < .12 && i !== tc) { met('fenetre', mat(D.dehors), 0, r); met('barreaux', null, 0, r); } else met('mur', mat(D.dehors, coeur && D.dehors < 2 ? D.coeur : 0), 0, r); }
      else if (i < j) { if ((par.get(i) === j || par.get(j) === i) && !pleines.has(i) && !pleines.has(j)) porte(r, h.de(D.portes), mat(D.dedans)); else met('mur', mat(D.dedans, coeur ? D.coeur : 0), 0, r); }
      if (haut.has(i) && !haut.has(j)) met('mur', mat(D.dehors), 1, r); else if (haut.has(i) && i < j && h() < .5) porte(r, 'tole', mat(D.dedans), 1);
    });
    const echelle = haut.size > 1 && i !== tc && haut.has(i) && !p.some(x => x.t === 'echelle');
    met(echelle ? 'trappe' : 'sol', mat(D.dehors, i === tc ? D.coeur : 0), 1, nom(i)); if (echelle) met('echelle', null, 1, nom(i)); if (haut.has(i)) met('sol', mat(D.dehors), 2, nom(i));
  });
  // Les murs oubliés : tout l'art est de les repérer pendant que le drone passe.
  const murs = p.filter(x => x.t === 'mur'), dedans = murs.filter(x => !x.niv && vois(+x.r[0].slice(1) - 1)[x.r[1]] >= 0); for (let n = h.entre(...D.failles); n--;) h.de(dedans.length && h() < .7 ? dedans : murs).mat = 'bois';
  // Le butin brouille les pistes : l'armoire n'est pas le seul meuble.
  met('tc', null, 0, [nom(tc), h.de([-.7, 0, .7]), .8, 0]);
  L.forEach((_, i) => { for (const niv of haut.has(i) ? [0, 1] : [0]) if ((i !== tc || niv) && !pleines.has(i) && h() < .65) { const [t, x, y, a] = h.de(MEUBLES); met(t, null, niv, [nom(i), x, y, a]); } });
  return { nom: '', cellules, p };
}
// Une graine donne toujours la même base. Chaque base a son genre de raid parfait (par les portes, par un mur, par le toit) ; on retire tant que ce n'est pas le bon.
export function base(graine, structures, degre = graine % 3) {
  const h = tirage(Math.imul(graine + 7, 2654435761)), D = DEGRES[degre], but = h.de(['portes', 'mur', 'mur', 'toit']);
  for (let k = 0; ; k++) {
    const b = dessiner(h, D), sac = SACS[h.de(D.sacs)], m = tenues(b).size === b.p.length && creerPartie(b, sac, structures).parfait;
    // Au bout de 200 essais, le genre ne compte plus ; au bout de 1000, la longueur non plus.
    if (m && m.pas.length <= 7 && m.pas.every(x => !monte(x)) && m.pas.length >= (k > 1000 ? 2 : D.pas) && (k > 200 || genre(b, m) === but)) return { b, sac, degre, essais: k };
  }
}
export const genre = (b, m) => { const T = m.pas.map(x => b.p[x.i].t); return T.some(t => ['sol', 'trappe', 'echelle'].includes(t)) ? 'toit' : T.some(t => ['mur', 'barreaux'].includes(t)) ? 'mur' : 'portes'; };
const monte = x => x.de !== 'dehors' && x.vers !== 'dehors' && +x.vers.split('@')[1] > +x.de.split('@')[1];
// Du plus simple le lundi au plus dur le week-end.
export const degreDuJour = n => [2, 0, 0, 1, 1, 1, 2][((n - 1) % 7 + 7) % 7];
export const baseDuJour = (n, structures) => base(n * 1009, structures, degreDuJour(n));

/* ---------- Une partie ---------- */
export function creerPartie(b, sac, structures) {
  const a = creerAssaut(b, { structures, soufre: SOUFRE }), V = voisins(b.cellules), dur = b.p.map(p => estCote(p.t) || ['sol', 'trappe', 'echelle'].includes(p.t));
  // Ce que coûte la pièce i avec chaque explosif du sac.
  const tarif = i => dur[i] && a.S[i] ? sac.map(x => ({ x, n: unites(a.S[i], x) })).filter(o => Number.isFinite(o.n)).map(o => ({ ...o, cout: o.n * SOUFRE[o.x] })) : [];
  const moindre = i => tarif(i).reduce((m, o) => o.cout < m.cout ? o : m, { cout: Infinity }), memo = b.p.map((_, i) => moindre(i));
  // Une porte blindée dans un mur en pierre : c'est le mur qu'on casse. On compare la porte et son cadre.
  const lieu = p => estCote(p.t) ? V.cle(...p.r) : [p.r].flat()[0], passer = p => { const k = CADRE[p.t] ? b.p.findIndex(q => q.t === CADRE[p.t] && q.niv === p.niv && lieu(q) === lieu(p)) : -1; return k >= 0 && memo[k].cout < memo[p.i].cout ? k : p.i; };
  const c = chemin(lisible(b), (id, p) => memo[passer(p)].cout), parfait = c && Number.isFinite(c.cout) && c.cout > 0 ? { cout: c.cout, pas: c.pas.filter(x => x.p).map(x => ({ de: x.de, vers: x.vers, i: passer(x.p), ...memo[passer(x.p)] })) } : null;
  const tc = b.p.findIndex(p => p.t === 'tc'), budget = parfait && Math.ceil(Math.max(parfait.cout * 1.6, parfait.cout + 2000) / 100) * 100;
  const P = {
    b, a, sac, tarif, parfait, tc, budget, casse: [], drones: 0,
    depense: () => a.soufre() + P.drones * DRONE, reste: () => budget - P.depense(),
    // Les pièces de la maison où le raideur peut aller, « dehors » compris. Une pièce de la maison = "c1@0".
    ouvert() {
      const n = b.p.map((_, i) => i).filter(i => !a.tombees.has(i)), A = graphe(lisible({ ...b, p: n.map(i => b.p[i]) })), vus = new Set(['dehors']), file = ['dehors'];
      for (const u of file) for (const { v, c } of A.get(u) || []) if (!c.length && !vus.has(v)) { vus.add(v); file.push(v); }
      return { vus, est: s => !A.has(s) || vus.has(s) };
    },
    // Une vraie pièce a un plafond : le dessus d'un toit n'en est pas une.
    couverte: s => { const [n, h] = s.split('@'); return b.p.some(p => p.niv === +h + 1 && ['sol', 'trappe'].includes(p.t) && p.r === n); },
    // On ne casse que ce qu'on touche : un des deux côtés doit être dehors ou dans une pièce déjà ouverte.
    aPortee(i, o = P.ouvert()) {
      const p = b.p[i]; if (!dur[i] || !a.S[i] || a.tombees.has(i)) return false;
      const [n, k] = [p.r].flat(), w = estCote(p.t) && V.de(n, k);
      return (estCote(p.t) ? [`${n}@${p.niv}`, w ? `${w[0]}@${p.niv}` : 'dehors'] : [`${n}@${p.niv}`, `${n}@${p.niv - 1}`]).some(o.est);
    },
    // Ce qui ne se dessine pas quand on regarde l'étage niv (null = la base entière) : tout ce qui est plus haut, et les toits ('tous', 'ouverts' ou 'aucun').
    caches(niv, toits = 'ouverts') {
      const c = new Set(a.tombees); if (niv === null) return c;
      const { vus } = P.ouvert();
      b.p.forEach((p, i) => { if (p.niv > niv && !(p.niv === niv + 1 && ['sol', 'trappe', 'echelle'].includes(p.t) && toits !== 'tous' && (toits === 'aucun' || !vus.has(`${p.r}@${niv}`)))) c.add(i); });
      return c;
    },
    gagne: () => a.tombees.has(tc) || P.ouvert().vus.has(`${b.p[tc].r[0]}@${b.p[tc].niv}`),
    perdu: () => { const o = P.ouvert(), r = P.reste(); return !b.p.some((_, i) => P.aPortee(i, o) && memo[i].cout <= r); },
    etoiles: () => !P.gagne() ? 0 : P.depense() <= parfait.cout * 1.05 ? 3 : P.depense() <= parfait.cout * 1.3 ? 2 : 1,
  };
  return P;
}
