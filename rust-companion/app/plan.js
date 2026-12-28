// Plans de base : géométrie, comptage des pièces et chemin de raid le moins cher. Sans affichage, testé dans tests/builds.mjs.
// cellules = { nom: [[x, y], …] } en mètres, sens inverse des aiguilles d'une montre ; le côté i va du sommet i au suivant.
// Une pièce = [type, matériau, niveau, références] ; référence = "a" (cellule), ["a", 2] (côté) ou ["a", u, v] (objet posé).

export const H = 3;   // hauteur d'un étage
export const BLOC = { fondation: ['foundation', 'foundation.triangle'], sol: ['floor', 'floor.triangle'], trappe: ['floor.frame', 'floor.triangle.frame'], mur: 'wall', porte: 'wall.doorway', fenetre: 'wall.window', cadre: 'wall.frame', demi: 'wall.half', muret: 'wall.low' };
export const OBJET = { tole: 'door.hinged.metal', boisee: 'door.hinged.wood', blindee: 'door.hinged.toptier', garage: 'wall.frame.garagedoor', echelle: 'floor.ladder.hatch', barreaux: 'wall.window.bars.metal', tc: 'cupboard.tool', coffre: 'box.wooden.large', four: 'furnace', sac: 'sleepingbag', lit: 'bed', etabli1: 'workbench1', etabli2: 'workbench2', etabli3: 'workbench3', tourelle: 'autoturret', rempart: 'wall.external.high.stone', portail: 'gates.external.high.stone' };
const COTES = new Set(['mur', 'porte', 'fenetre', 'cadre', 'demi', 'muret', 'tole', 'boisee', 'blindee', 'garage', 'barreaux', 'rempart', 'portail']);
export const estCote = t => COTES.has(t);

export const cote = (pts, i) => [pts[i], pts[(i + 1) % pts.length]];
const cle = ([a, b]) => [Math.round((a[0] + b[0]) * 50), Math.round((a[1] + b[1]) * 50)].join();
// Pour chaque côté, la cellule voisine (ou rien = dehors).
export function voisins(cellules) {
  const m = new Map();
  for (const [n, p] of Object.entries(cellules)) p.forEach((_, i) => { const k = cle(cote(p, i)); m.set(k, [...m.get(k) || [], [n, i]]); });
  return { de: (n, i) => (m.get(cle(cote(cellules[n], i))) || []).find(x => x[0] !== n) || null, cle: (n, i) => cle(cote(cellules[n], i)), tous: m };
}
export const pieces = b => b.etapes.flatMap((e, i) => e.p.flatMap(([t, mat, niv, refs]) => refs.map(r => ({ t, mat, niv, r, etape: i })))).map((p, i) => ({ ...p, i }));

export function compter(b) {
  const n = {};
  for (const { t, mat, r } of pieces(b)) {
    const c = BLOC[t], id = c ? (Array.isArray(c) ? c[b.cellules[Array.isArray(r) ? r[0] : r].length === 4 ? 0 : 1] : c) + ':' + mat : OBJET[t];
    n[id] = (n[id] || 0) + 1;
  }
  return n;
}

/* Graphe des pièces de la maison : un sommet par (cellule, niveau), plus « dehors ».
   Chaque passage a la liste de ce qu'il faut casser ; [] = ouvert. */
export function graphe(b) {
  const V = voisins(b.cellules), P = pieces(b), haut = Math.max(...P.map(p => p.niv)) + 1, murs = new Map(), sols = new Map();
  for (const p of P) {
    if (COTES.has(p.t)) { const k = `${V.cle(...p.r)}@${p.niv}`; murs.set(k, [...murs.get(k) || [], p]); }
    else if (['fondation', 'sol', 'trappe', 'echelle'].includes(p.t)) { const k = `${p.r}@${p.niv}`; sols.set(k, [...sols.get(k) || [], p]); }
  }
  const casse = l => {
    const [p, id] = obstacle(l); return id ? Object.assign([id], { p }) : [];
  }, obstacle = l => {
    if (!l?.length) return [];
    const v = l.find(p => ['tole', 'boisee', 'blindee', 'garage', 'echelle', 'barreaux'].includes(p.t));
    if (v) return [v, OBJET[v.t]];
    const p = l[0];
    return ['mur', 'demi', 'sol', 'fondation'].includes(p.t) ? [p, `${p.t === 'sol' || p.t === 'fondation' ? 'sol' : 'mur'}.${p.mat}`] : [];   // cadre, porte sans vantail, fenêtre sans barreaux, muret : on passe
  };
  const A = new Map(), lier = (x, y, c) => { for (const [u, v] of [[x, y], [y, x]]) A.set(u, [...A.get(u) || [], { v, c }]); };
  // Au-dessus d'un toit ou à côté d'une tour, il n'y a que de l'air : c'est dehors.
  const existe = (n, h) => h < haut && (!h || sols.has(`${n}@${h}`) || sols.has(`${n}@${h - 1}`) || b.cellules[n].some((_, i) => murs.has(`${V.cle(n, i)}@${h}`)));
  for (const n of Object.keys(b.cellules)) for (let h = 0; h < haut; h++) {
    if (!existe(n, h)) continue;
    const s = `${n}@${h}`;
    b.cellules[n].forEach((_, i) => { const w = V.de(n, i), v = w && existe(w[0], h); if (v && n > w[0]) return; lier(s, v ? `${w[0]}@${h}` : 'dehors', casse(murs.get(`${V.cle(n, i)}@${h}`))); });
    lier(s, existe(n, h + 1) ? `${n}@${h + 1}` : 'dehors', casse(sols.get(`${n}@${h + 1}`)));
  }
  return A;
}
// Chemin le moins cher de dehors jusqu'à l'armoire. prix(structure) = coût pour la casser.
// pas = pièces traversées dans l'ordre : { de, vers, p } avec p la pièce à casser, s'il y en a une.
export function chemin(b, prix, depart = 'dehors') {
  const A = graphe(b), tc = pieces(b).find(p => p.t === 'tc'); if (!tc) return null;
  const but = `${tc.r[0]}@${tc.niv}`, D = new Map([[depart, 0]]), par = new Map(), reste = new Set([depart]);
  while (reste.size) {
    let u = null;
    for (const x of reste) if (u === null || D.get(x) < D.get(u)) u = x;
    reste.delete(u);
    if (u === but) break;
    for (const { v, c } of A.get(u) || []) { const d = D.get(u) + c.reduce((s, x) => s + prix(x, c.p), 0); if (d < (D.get(v) ?? Infinity)) { D.set(v, d); par.set(v, { u, c }); reste.add(v); } }
  }
  if (!D.has(but)) return null;
  const pas = [];
  for (let x = but; x !== depart; x = par.get(x).u) pas.unshift({ de: par.get(x).u, vers: x, p: par.get(x).c.p, id: par.get(x).c[0] });
  return { cout: D.get(but), casse: pas.filter(x => x.id).map(x => x.id), pas, tc };
}
