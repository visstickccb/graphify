// Tous les calculs de l'appli. Fonctions pures, testées dans tests/calculs.mjs.
// `objets` : Map identifiant → fiche ; fab = { e: établi, t: secondes, n: quantité produite, i: { ingrédient: quantité } }.

const EPS = 1e-9;
export const plafond = n => Math.ceil(n - EPS);

/* ---------- Raid ---------- */

// Une structure = { pv, d: { explosif: dégâts d'une unité } }.
export const unites = (s, ex) => s.d[ex] > 0 ? plafond(s.pv / s.d[ex]) : Infinity;

// Mélange le moins cher pour détruire une structure. cout(ex) = prix d'une unité (soufre, ferraille…).
export function melange(s, explosifs, cout) {
  const utiles = explosifs.filter(e => s.d[e] > 0 && Number.isFinite(cout(e)));
  if (!utiles.length) return null;
  const pas = 40, pv = plafond(s.pv * pas), best = new Float64Array(pv + 1), choix = new Array(pv + 1);
  for (let h = 1; h <= pv; h++) {
    best[h] = Infinity;
    for (const e of utiles) {
      const reste = Math.max(0, h - Math.floor(s.d[e] * pas + EPS)), c = cout(e) + best[reste];
      if (c < best[h] - EPS) { best[h] = c; choix[h] = e; }
    }
  }
  const r = {};
  for (let h = pv; h > 0;) { const e = choix[h]; r[e] = (r[e] || 0) + 1; h = Math.max(0, h - Math.floor(s.d[e] * pas + EPS)); }
  // L'arrondi peut compter une petite unité de trop : on la retire. À prix égal ou moindre, un seul explosif est plus simple.
  const degats = () => Object.entries(r).reduce((t, [e, n]) => t + s.d[e] * n, 0);
  for (const e of Object.keys(r).sort((a, b) => cout(b) - cout(a))) while (r[e] && degats() - s.d[e] >= s.pv - EPS) if (!--r[e]) delete r[e];
  const total = Object.entries(r).reduce((t, [e, n]) => t + cout(e) * n, 0), [seul, prix] = utiles.map(e => [e, unites(s, e) * cout(e)]).reduce((a, b) => b[1] < a[1] ? b : a);
  return prix <= total ? { unites: { [seul]: unites(s, seul) }, cout: prix } : { unites: r, cout: total };
}

/* ---------- Fabrication ---------- */

// Décompose des besoins en matières de base. Les fabrications communes sont regroupées avant d'arrondir au lot.
export function decomposer(objets, besoins, stop = new Set(), etabli = 0) {
  const ordre = [], vu = new Set(), enCours = new Set();
  const ouvrable = id => objets.get(id)?.fab && !stop.has(id);
  const visite = id => {
    if (vu.has(id) || enCours.has(id)) return;
    enCours.add(id);
    if (ouvrable(id)) for (const i of Object.keys(objets.get(id).fab.i)) visite(i);
    enCours.delete(id); vu.add(id); ordre.push(id);
  };
  Object.keys(besoins).forEach(visite);
  const besoin = { ...besoins }, base = {}, etapes = [];
  let temps = 0;
  for (const id of ordre.reverse()) {
    const n = besoin[id];
    if (!n) continue;
    if (!ouvrable(id)) { base[id] = (base[id] || 0) + n; continue; }
    const f = objets.get(id).fab, lots = plafond(n / (f.n || 1)), t = lots * dureeFab(f, etabli);
    for (const [i, q] of Object.entries(f.i)) besoin[i] = (besoin[i] || 0) + q * lots;
    temps += t; etapes.push({ id, n: lots * (f.n || 1), lots, t });
  }
  return { base, etapes: etapes.reverse(), temps };
}

// Soufre d'une seule unité, compté sur un lot entier : deux balles explosives sortent de la même fabrication.
export function soufreUnite(objets, id) {
  const n = objets.get(id)?.fab?.n || 1;
  return (decomposer(objets, { [id]: n }).base.sulfur || 0) / n;
}

// Un établi au-dessus du niveau demandé divise le temps par 2, deux niveaux par 4. Table de mélange et établi de cuisine (st) : temps fixe.
export function dureeFab(f, etabli = 0) {
  const e = f.st ? 0 : etabli - (f.e || 0);
  return (f.t || 0) * (e >= 2 ? .25 : e === 1 ? .5 : 1);
}

/* ---------- Recyclage ---------- */

// La ferraille propre à l'objet est donnée pour un recycleur à 50 %. Le reste = ingrédients de fabrication × rendement.
// Une partie décimale est une chance d'obtenir une unité de plus : on renvoie la moyenne.
export function recycler(o, qte, rendement, etat = 1) {
  const r = {};
  if (o.rec?.scrap) r.scrap = o.rec.scrap * qte * rendement / .5 * (o.pile === 1 ? etat : 1);
  const base = o.rec?.i || o.fab?.i || {}, lot = o.rec?.i ? 1 : o.fab?.n || 1;
  for (const [i, q] of Object.entries(base)) if (i !== 'scrap') r[i] = (r[i] || 0) + q / lot * rendement * qte * etat;
  return r;
}

/* ---------- Entretien ---------- */

// Tranches du jeu : 15 premiers blocs à 10 %, 50 suivants à 15 %, 125 suivants à 20 %, le reste à 33,3 %.
export const TRANCHES = [[15, .1], [50, .15], [125, .2], [Infinity, .333]];
export function fraction(blocs) {
  if (!blocs) return 0;
  let reste = blocs, s = 0;
  for (const [n, f] of TRANCHES) { const k = Math.min(reste, n); s += k * f; reste -= k; if (!reste) break; }
  return s / blocs;
}
// Taxe de groupe (3 sept. 2026) : 4 joueurs gratuits, 2 % pour chacun des 6 suivants, 4 % au-delà, 300 % au maximum.
export const taxe = joueurs => Math.min(3, Math.max(0, Math.min(joueurs, 10) - 4) * .02 + Math.max(0, joueurs - 10) * .04);

// lignes = [{ cout: { ressource: quantité }, n, bloc: vrai si l'élément compte dans les tranches, fixe: fraction imposée }]
export function entretien(lignes, { joueurs = 1, echelle = 1 } = {}) {
  const blocs = lignes.reduce((s, l) => s + (l.bloc ? l.n : 0), 0), f = fraction(blocs), t = 1 + taxe(joueurs), jour = {};
  for (const l of lignes) for (const [r, q] of Object.entries(l.cout)) jour[r] = (jour[r] || 0) + q * l.n * (l.fixe ?? f) * t * echelle;
  return { blocs, fraction: f, taxe: t - 1, jour };
}
// Autonomie en heures avec un stock donné : la première ressource épuisée décide.
export function autonomie(jour, stock) {
  let h = Infinity, limite = null;
  for (const [r, q] of Object.entries(jour)) if (q > 0) { const x = (stock[r] || 0) / q * 24; if (x < h) { h = x; limite = r; } }
  return { heures: h, limite };
}

/* ---------- Électricité ---------- */

export function circuit(lignes) {
  let produit = 0, consomme = 0, stock = 0, debit = 0;
  for (const { o, n } of lignes) { produit += (o.produit || 0) * n; consomme += (o.consomme || 0) * n; stock += (o.capacite || 0) * n; debit += (o.debit || 0) * n; }
  return { produit, consomme, solde: produit - consomme, stock, debit, minutes: consomme ? stock / consomme : Infinity };
}

/* ---------- Carte ---------- */

// Case de la grille du jeu : 1024 / 7 mètres, colonnes A, B… AA depuis l'ouest, lignes depuis le nord.
export const CASE = 1024 / 7;
export function grille(x, z, taille) {
  const col = Math.floor((x + taille / 2) / CASE), lig = Math.floor((taille / 2 - z) / CASE);
  if (col < 0 || lig < 0 || x > taille / 2 || z < -taille / 2) return '';
  return lettre(col) + lig;
}
export const lettre = n => (n >= 26 ? String.fromCharCode(64 + Math.floor(n / 26)) : '') + String.fromCharCode(65 + n % 26);
export const longueur = pts => pts.slice(1).reduce((s, p, i) => s + Math.hypot(p[0] - pts[i][0], p[1] - pts[i][1]), 0);

/* ---------- Divers ---------- */

// Wipe obligatoire de Facepunch : le premier jeudi du mois, à 19 h de Londres (18 h UTC en heure d'été).
export function wipeForce(t = Date.now()) {
  const d = new Date(t);
  for (let m = 0; ; m++) {
    const p = new Date(Date.UTC(d.getUTCFullYear(), d.getUTCMonth() + m, 1, 19));
    p.setUTCDate(1 + (11 - p.getUTCDay()) % 7);
    p.setUTCHours(38 - Number(new Intl.DateTimeFormat('en-GB', { timeZone: 'Europe/London', hour: 'numeric', hourCycle: 'h23' }).format(p)));
    if (p > t) return p.getTime();
  }
}

export const somme = (...tas) => { const r = {}; for (const t of tas) for (const [k, v] of Object.entries(t)) r[k] = (r[k] || 0) + v; return r; };
export const fois = (t, n) => Object.fromEntries(Object.entries(t).map(([k, v]) => [k, v * n]));
