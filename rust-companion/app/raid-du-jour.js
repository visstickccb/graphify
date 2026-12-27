// Raid du jour : l'écran de jeu. Les règles et les bases sont dans raid-regles.js.
import { depuisLien, lisible, milieu } from './construire.js';
import { voisins } from './plan.js';
import { creerVue, piloter } from './plan3d.js';
import { base, baseDuJour, creerPartie, DRONE, numero, SOUFRE } from './raid-regles.js';
import { son } from './son.js';
import { duPointeur, poste, tirer } from './tir.js';

const EN = document.documentElement.lang === 'en', $ = s => document.querySelector(s), nb = n => Math.round(n).toLocaleString(EN ? 'en-GB' : 'fr-FR').replace(/ /g, ' ');
const LIEN = 'vx.visstickcb.workers.dev/base', VERT = [.73, .95, .29], ROUGE = [1, .25, .18], CLE = 'raid-du-jour';
const T = EN ? {
  jour: n => `Daily raid no. ${n}`, hasard: 'Random base', defi: x => x || 'A friend’s base', soufre: 'sulfur', reste: 'sulfur left',
  touche: 'Tap a door, a wall or the roof to see what it costs.', loin: 'You can’t reach that from here.', inutile: 'No need to break that.', trop: 'Not enough sulfur', rien: 'No effect',
  drone: 'Memorise the way to the tool cupboard', niveau: n => n ? `Upstairs` : 'Ground floor', dehors: 'Outside', dedans: 'Inside', etage: n => n ? `Floor ${n}` : 'Ground', toits: 'Ceilings',
  gagne: ['', 'Raid done', 'Clean raid', 'Perfect raid'], perdu: 'Out of sulfur', depense: 'You spent', parfait: 'The perfect raid', mieux: 'Cheaper than our best plan. Well played.', prochaine: x => `Next base in ${x}`, serie: n => n > 1 ? `${n} days in a row` : '', deja: 'You’ve already raided today’s base. This one won’t count.',
  bande: (n, d) => `Your gang: ${n} played${d ? `, best raid ${d} sulfur` : ''}`, anonyme: 'A raider', moi: 'you', sec: 'ran out',
  copie: 'Copied, paste it anywhere', partage: (x, c, e, s) => `💥 ${x}: ${c} sulfur ${e}\n${s}\nBeat me: `, rate: (x, s) => `💥 ${x}: I ran out of sulfur\n${s}\nCan you do it? `, joue: 'The perfect raid', casse: 'This link is damaged. Here is today’s base instead.', sans3d: 'Your browser is blocking 3D. Turn on hardware acceleration in its settings, then reload.', impossible: 'This base has no tool cupboard to reach. Here is today’s base instead.', rate2: 'The base didn’t load. Check your connection and reload.',
  noms: { 'explosive.timed': 'C4', 'ammo.rocket.basic': 'Rocket', 'explosive.satchel': 'Satchel', 'grenade.beancan': 'Beancan', 'ammo.rocket.fire': 'Incendiary' },
  pieces: { tole: 'Sheet metal door', boisee: 'Wooden door', blindee: 'Armored door', garage: 'Garage door', echelle: 'Ladder hatch', barreaux: 'Metal window bars' }, mats: { paille: 'twig', bois: 'wooden', pierre: 'stone', metal: 'metal', blinde: 'armored' }, mur: m => `${m[0].toUpperCase() + m.slice(1)} wall`, sol: m => `${m[0].toUpperCase() + m.slice(1)} roof`,
} : {
  jour: n => `Raid du jour n° ${n}`, hasard: 'Base au hasard', defi: x => x || 'La base d’un pote', soufre: 'soufre', reste: 'soufre restant',
  touche: 'Touche une porte, un mur ou le toit pour voir ce qu’il coûte.', loin: 'Tu ne peux pas l’atteindre d’ici.', inutile: 'Pas besoin de casser ça.', trop: 'Pas assez de soufre', rien: 'Aucun effet',
  drone: 'Retiens le chemin jusqu’à l’armoire', niveau: n => n ? 'À l’étage' : 'Rez-de-chaussée', dehors: 'Dehors', dedans: 'Dedans', etage: n => n ? `Étage ${n}` : 'Rez', toits: 'Plafonds',
  gagne: ['', 'Raid réussi', 'Raid propre', 'Raid parfait'], perdu: 'Plus de soufre', depense: 'Tu as dépensé', parfait: 'Le raid parfait', mieux: 'Moins cher que notre meilleur plan. Bien joué.', prochaine: x => `Prochaine base dans ${x}`, serie: n => n > 1 ? `${n} jours de suite` : '', deja: 'Tu as déjà raidé la base du jour. Cette partie ne compte pas.',
  bande: (n, d) => `Ta bande : ${n} ${n > 1 ? 'ont' : 'a'} joué${d ? `, meilleur raid ${d} soufre` : ''}`, anonyme: 'Un raideur', moi: 'toi', sec: 'plus de soufre',
  copie: 'Copié, colle-le où tu veux', partage: (x, c, e, s) => `💥 ${x} : ${c} de soufre ${e}\n${s}\nFais mieux : `, rate: (x, s) => `💥 ${x} : plus de soufre\n${s}\nTu y arrives, toi ? `, joue: 'Le raid parfait', casse: 'Ce lien est abîmé. Voici la base du jour.', sans3d: 'Ton navigateur bloque la 3D. Active l’accélération graphique dans ses réglages, puis recharge.', impossible: 'Cette base n’a pas d’armoire à atteindre. Voici la base du jour.', rate2: 'La base ne s’est pas chargée. Vérifie ta connexion et recharge.',
  noms: { 'explosive.timed': 'C4', 'ammo.rocket.basic': 'Roquette', 'explosive.satchel': 'Sac', 'grenade.beancan': 'Grenade', 'ammo.rocket.fire': 'Incendiaire' },
  pieces: { tole: 'Porte en tôle', boisee: 'Porte en bois', blindee: 'Porte blindée', garage: 'Porte de garage', echelle: 'Trappe à échelle', barreaux: 'Barreaux en métal' }, mats: { paille: 'en paille', bois: 'en bois', pierre: 'en pierre', metal: 'en métal', blinde: 'blindé' }, mur: m => `Mur ${m}`, sol: m => `Toit ${m}`,
};
const EMOJI = p => ({ tole: '🚪', boisee: '🚪', blindee: '🚪', garage: '🚪', echelle: '🪜', barreaux: '🪟', sol: '🏠', trappe: '🏠' })[p.t] || '🧱', ENGIN = { 'explosive.timed': '💣', 'ammo.rocket.basic': '🚀', 'explosive.satchel': '🎒', 'grenade.beancan': '🥫', 'ammo.rocket.fire': '🔥' };
const nomPiece = p => T.pieces[p.t] || T[['sol', 'trappe'].includes(p.t) ? 'sol' : 'mur'](T.mats[p.mat]), image = x => `https://files.facepunch.com/rust/item/${x}_64.png`;
const dire = t => { $('#dit').textContent = t; }, pause = ms => new Promise(ok => setTimeout(ok, ms)), lireScores = () => { try { return JSON.parse(localStorage.getItem(CLE)) || {}; } catch { return {}; } };
const calme = matchMedia('(prefers-reduced-motion: reduce)').matches;

let W, structures, P, plan, V, jeu, niv = null, cible = null, toits = false, demo = false, tour = 0, etat = 'attente';   // etat : attente, drone, jeu, tir, fin

/* ---------- Ce qu'on voit ---------- */
const montrer = (toitsVus = toits ? 'aucun' : 'ouverts') => W.charger(plan, { cadrer: false, sans: P.caches(niv, toitsVus) });
const large = () => innerWidth > innerHeight ? 1.3 : 1;   // un écran large laisse de la place autour de la base
function regarder(n, piece) {
  niv = n; viser(null); montrer();
  if (n === null) { W.v.x = W.v.y = W.v.z = 0; W.v.zoom = large(); W.v.haut = .55; }
  else { const g = piece ? milieu(P.b.cellules[piece]) : null; W.cadrer(g ? [g[0], n * 3 + 1, -g[1]] : [W.v.x, n * 3 + 1, W.v.z], 23); W.v.haut = 1.02; }
  W.demander(); vues();
}
function vues() {
  const vus = [...P.ouvert().vus].filter(P.couverte), l = [...new Set(vus.map(s => +s.split('@')[1]))].sort();
  $('#vues').replaceChildren(...(l.length ? [null, ...l] : []).map(n => { const o = document.createElement('button'); o.type = 'button'; o.textContent = n === null ? T.dehors : l.length > 1 ? T.etage(n) : T.dedans; o.setAttribute('aria-pressed', n === niv); o.onclick = () => etat === 'jeu' && regarder(n, vus.filter(s => s.endsWith('@' + n)).at(-1)?.split('@')[0]); return o; }));
  // Dans une base dessinée par un joueur, l'armoire peut être plus haut : il faut alors pouvoir viser un plafond.
  if (l.length && P.b.p[P.tc].niv) { const o = document.createElement('button'); o.type = 'button'; o.textContent = T.toits; o.setAttribute('aria-pressed', toits); o.onclick = () => { toits = !toits; montrer(); vues(); }; $('#vues').append(o); }
}
// Les outils et l'aide ne servent que pendant qu'on joue.
function mode(e) { etat = e; $('.outils').hidden = demo || !['jeu', 'tir'].includes(e); $('#aide').hidden = e !== 'jeu' || !!cible; jauge(); }
function jauge() { const r = Math.max(0, P.reste()); $('#reste').textContent = nb(r); $('#jauge').style.transform = `scaleX(${r / P.budget})`; $('#jauge').className = r < P.budget * .2 ? 'bas' : ''; $('#revoir').disabled = etat !== 'jeu' || r <= DRONE; }

/* ---------- Viser et casser ---------- */
function viser(o) {
  cible = o; W.marquer(o ? o.i : null, ROUGE, .38); $('#cible').hidden = !o; $('#aide').hidden = !!o; if (!o) return;
  const p = P.b.p[o.i], reste = P.reste(), t = P.tarif(o.i); $('#quoi').textContent = nomPiece(p); $('#pv').textContent = `${nb(P.a.S[o.i].pv)} ${EN ? 'HP' : 'PV'}`;
  $('#sac').replaceChildren(...P.sac.map(x => {
    const c = t.find(q => q.x === x), b = document.createElement('button'), i = new Image(), n = document.createElement('b'), s = document.createElement('small'); b.type = 'button'; i.src = image(x); i.alt = ''; i.width = i.height = 44;
    n.textContent = c ? `${c.n} × ${T.noms[x]}` : T.noms[x]; s.textContent = !c ? T.rien : `${nb(c.cout)} ${T.soufre}`; b.append(i, n, s); b.disabled = !c || c.cout > reste; if (c && c.cout > reste) b.title = T.trop; b.onclick = async () => { if (await casser(o.i, c, duPointeur(W, 0, 0, o.p), o.p)) surveiller(); }; return b;
  }));
}
function clic(x, y, bouton) {
  if (etat !== 'jeu' || bouton) return; const o = W.viser(x, y); if (!o) return viser(null);
  const p = P.b.p[o.i]; if (P.aPortee(o.i)) { dire(''); return viser(o); }
  viser(null); dire(P.tarif(o.i).length ? T.loin : T.inutile);
}
// Au clavier : la pièce suivante parmi celles qu'on voit et qu'on peut casser.
function suivante() { if (etat !== 'jeu') return; const o = P.ouvert(), caches = P.caches(niv), l = P.b.p.map((_, i) => i).filter(i => !caches.has(i) && P.aPortee(i, o)); if (l.length) { const i = l[(l.indexOf(cible?.i) + 1) % l.length]; viser({ i, p: W.milieu(i) }); dire(nomPiece(P.b.p[i])); } }

// Fait sauter la pièce i en entier. Les gros tas partent par paquets : six tirs au plus.
async function casser(i, c, de, vers, vite = 2) {
  const j = tour, avant = P.ouvert().vus; viser(null); mode('tir');
  const fois = Math.ceil(c.n / 6); W.marquer(i, ROUGE, .3);
  while (!P.a.tombees.has(i)) { const h = c.n > 1 ? .5 : 0, o = await tirer(W, P.a, { i, x: c.x, de, vers: vers.map((q, k) => q + (Math.random() - .5) * h * (k === 1 ? 1.5 : 1)), fois, vite: () => vite, vivant: () => j === tour }); if (!o) return false; if (o.r?.tombe.length) W.marquer(null); jauge(); if (!P.a.tombees.has(i)) await pause(110); if (j !== tour) return false; }
  P.casse.push({ i, x: c.x }); montrer(); await pause(420); if (j !== tour) return false;
  const neuf = [...P.ouvert().vus].filter(s => !avant.has(s) && P.couverte(s)); mode('jeu');
  if (P.gagne()) { await armoire(); return true; }
  if (neuf.length) { const [n, h] = neuf[0].split('@'); regarder(+h, n); } else vues();
  return true;
}
async function armoire() {
  const j = tour, p = P.b.p[P.tc], g = milieu(P.b.cellules[p.r[0]]); niv = p.niv; montrer(); mode('fin');
  if (!P.a.tombees.has(P.tc)) { const c = W.milieu(P.tc); W.marquer(P.tc, VERT, .5); W.cadrer([g[0], p.niv * 3 + 1, -g[1]], 13); W.v.haut = .95; son.signal(); for (let k = 0; k < 40; k++) W.fumer(c, { v: [Math.random() * 4 - 2, 3 + Math.random() * 3, Math.random() * 4 - 2], vie: 1.4, t0: .1, t1: .03, a: 1, c: [1.4, 2.6, .5], feu: 1, monte: -4 }); }
  await pause(1500); return j === tour;
}

/* ---------- La bande : ceux qui jouent par le même lien ---------- */
const API = 'https://visstick-communaute.visstickcb.workers.dev/visxeur/api/base', hasard = (n, l) => Array.from(crypto.getRandomValues(new Uint8Array(n)), b => l[b % l.length]).join('');
const bande = (() => { let o; try { o = JSON.parse(localStorage.getItem('raid-bande')); } catch { /* illisible */ } return { qui: hasard(16, 'abcdefghijkmnpqrstuvwxyz23456789'), nom: '', g: '', ...o }; })();
const garder = () => { try { localStorage.setItem('raid-bande', JSON.stringify(bande)); } catch { /* navigation privée */ } };
// Envoie mon premier score du jour s'il existe, et rend le classement (null si le réseau manque : le jeu s'en passe).
async function classer() {
  if (!bande.g) return null; const n = numero(), s = lireScores()[n];
  try { const r = await fetch(API, { method: 'POST', body: JSON.stringify({ ...bande, jour: n, ...s }) }); return r.ok ? (await r.json()).joueurs : null; } catch { return null; }
}
async function montrerBande() {
  const l = jeu.type === 'jour' && await classer(); $('#bande').hidden = !l; if (!l) return; if (document.activeElement !== $('#pseudo')) $('#pseudo').value = bande.nom;
  $('#classement').replaceChildren(...l.map(j => { const i = document.createElement('li'), n = document.createElement('b'), d = document.createElement('span'); i.className = j.moi ? 'moi' : ''; n.textContent = (j.nom || T.anonyme) + (j.moi ? ` (${T.moi})` : ''); d.textContent = j.e ? nb(j.d) : T.sec; i.append(n, d); return i; }));
}

/* ---------- Le drone ---------- */
async function drone() {
  const j = ++tour, haut = Math.max(...P.b.p.filter(p => p.t !== 'sol').map(p => p.niv)); viser(null); mode('drone'); dire(''); $('#drone').hidden = false; marges(); W.calmer();
  const [, ox, oy] = P.b.p[P.tc].r; W.v.tour = proche(W.v.tour, Math.atan2(-ox, oy));   // du côté dégagé de l'armoire, jamais cachée par son mur
  W.v.x = W.v.y = W.v.z = 0; W.v.zoom = large() + .1; W.v.haut = 1.08;
  for (let n = haut; n >= 0; n--) {
    W.charger(plan, { cadrer: false, sans: P.caches(n, 'tous') }); const la = P.b.p[P.tc].niv === n; $('#etage').textContent = haut ? T.niveau(n) : ''; son.bip();
    const fin = performance.now() + (la ? 5000 : 2500); for (let t; (t = fin - performance.now()) > 0;) { $('#sec').textContent = (t / 1000).toFixed(1).replace('.', EN ? '.' : ','); W.marquer(la && t % 700 > 250 ? P.tc : null, VERT, .75); await pause(50); if (j !== tour) return; }
  }
  W.marquer(null); $('#drone').hidden = true; mode('jeu'); marges(); regarder(null);
}

/* ---------- Début et fin ---------- */
// La base se centre dans la place laissée libre par les panneaux.
const marges = () => W.marges(0, 0, 70, !$('#drone').hidden ? (innerWidth > innerHeight * 1.25 ? 10 : 140) : $('#debut').open ? Math.min($('#debut').offsetHeight, $('#vue').clientHeight * .6) : $('.bas').offsetHeight + 8);
const titre = () => jeu.type === 'jour' ? T.jour(jeu.n) : jeu.type === 'defi' ? T.defi(P.b.nom) : `${T.hasard} ${jeu.n}`;
async function preparer(j) {
  tour++; jeu = j; if ($('#fin').open) $('#fin').close(); if (j.type === 'defi') { const b = await depuisLien(j.lien); P = creerPartie(b, ['explosive.timed', 'ammo.rocket.basic', 'explosive.satchel'], structures); if (!P.parfait || P.gagne()) throw new Error(T.impossible); }
  else { const o = j.type === 'jour' ? baseDuJour(j.n, structures) : base(j.n, structures); P = creerPartie(o.b, o.sac, structures); }
  plan = lisible(P.b); V = voisins(P.b.cellules); niv = null; toits = demo = false; cible = null; mode('attente'); W.calmer(); W.charger(plan, { cadrer: true }); Object.assign(W.v, { niv: 99, haut: .5, zoom: large() });
  $('#titre').textContent = $('#nom').textContent = titre(); $('#deja').textContent = j.type === 'jour' && lireScores()[j.n] ? T.deja : ''; $('#cible').hidden = $('#drone').hidden = true; dire('');
  $('#debut').showModal(); marges(); const moi = tour; if (j.type === 'jour') classer().then(l => { if (moi === tour && l?.length) $('#deja').textContent = [$('#deja').textContent, T.bande(l.length, l[0].e && nb(l[0].d))].filter(Boolean).join(' '); }); if (!calme) W.animer(dt => { if (moi !== tour) return false; W.v.tour += dt * .16; return true; });
}
const chemin = l => l.map(c => EMOJI(P.b.p[c.i]) + ENGIN[c.x]).join(' ');
function finir() {
  const e = P.etoiles(), d = P.depense(), s = lireScores(), g = e > 0; mode('fin');
  if (jeu.type === 'jour' && !s[jeu.n]) { s[jeu.n] = { d, e }; try { localStorage.setItem(CLE, JSON.stringify(Object.fromEntries(Object.entries(s).slice(-90)))); } catch { /* navigation privée */ } }
  let suite = 0; for (let n = numero(); s[n]?.e; n--) suite++;
  $('#fin h2').textContent = g ? T.gagne[e] : T.perdu; $('#etoiles').replaceChildren(...[1, 2, 3].map(n => { const i = document.createElement('i'); i.className = n <= e ? 'on' : ''; i.style.animationDelay = `${n * .16}s`; i.textContent = '★'; return i; })); $('#etoiles').setAttribute('aria-label', `${e} / 3`);
  $('#depense').textContent = nb(d); $('#parfait').textContent = nb(P.parfait.cout); $('#moi').textContent = chemin(P.casse) + (g ? ' 🗄️' : ' ❌'); $('#ideal').textContent = chemin(P.parfait.pas) + ' 🗄️'; $('#mieux').textContent = g && d < P.parfait.cout ? T.mieux : '';
  const m = new Date(), reste = (new Date(m.getFullYear(), m.getMonth(), m.getDate() + 1) - m) / 6e4; $('#suite').textContent = [jeu.type === 'jour' && T.serie(suite), T.prochaine(`${Math.floor(reste / 60)} h ${String(Math.floor(reste % 60)).padStart(2, '0')}`)].filter(Boolean).join(' · ');
  montrerBande();
  jeu.resultat = () => (g ? T.partage(titre(), nb(d), '⭐'.repeat(e), chemin(P.casse) + ' 🗄️') : T.rate(titre(), chemin(P.casse) + ' ❌')) + (jeu.type === 'jour' ? `https://${LIEN}?g=${bande.g}` : jeu.type === 'hasard' ? `https://${LIEN}?e=${jeu.n}` : `${location.origin}${location.pathname}?b=${jeu.lien}`);
  $('#fin').showModal();
}
// Rejoue le raid le moins cher, puis revient au résultat de la partie.
async function modele() {
  const moi = P, j = ++tour; demo = true; $('#fin').close(); P = creerPartie(moi.b, moi.sac, structures); W.calmer(); regarder(null); mode('tir'); dire(T.joue); await pause(700);
  for (const pas of P.parfait.pas) {
    if (j !== tour) return; const p = P.b.p[pas.i]; if (pas.de !== 'dehors') { const [n, h] = pas.de.split('@'); regarder(+h, n); } mode('tir');
    const c = W.milieu(pas.i), de = poste(P.b, V, pas, c); if (pas.de === 'dehors') { W.cadrer(c, 20); W.v.haut = p.niv && !p.r.map ? .95 : .38; W.v.tour = proche(W.v.tour, Math.atan2(de[0] - c[0], de[2] - c[2]) + .5); W.demander(); }
    await pause(650); if (j !== tour || !await casser(pas.i, pas, de, c, 2.5)) return; mode('tir');
  }
  await pause(500); if (j !== tour) return; P = moi; dire(''); demo = false; mode('fin'); $('#fin').showModal();
}
const proche = (de, a) => a + 2 * Math.PI * Math.round((de - a) / (2 * Math.PI));

// Fabrique une vidéo verticale : une autre base que celle du jour pour ne pas la dévoiler, ou celle qu'un joueur a dessinée.
async function filmer() {
  tour++; W.calmer(); $('#debut').close(); if ($('#fin').open) $('#fin').close(); const { ouvrir } = await import('./film-du-jour.js');
  ouvrir({ structures, sienne: jeu.type === 'defi' ? { b: P.b, sac: P.sac } : null, fermer: () => preparer(jeu) });
}

/* ---------- Départ ---------- */
const surveiller = async () => { if (etat === 'jeu' && P.perdu()) { mode('fin'); await pause(500); } if (etat === 'fin' && !$('#fin').open) finir(); };
async function lancer() {
  W = creerVue($('#vue')); if (!W) return dire(T.sans3d);
  if (location.hostname === 'localhost') window.JEU = { W, get P() { return P; }, get etat() { return etat; }, casser: async (i, x) => { if (await casser(i, P.tarif(i).find(o => o.x === x), W.milieu(i).map((q, k) => q + [2, 2, 6][k]), W.milieu(i), 9)) await surveiller(); } };
  piloter(W, { molette: matchMedia('(pointer: fine)').matches, clic, survol(x, y) { if (etat === 'jeu' && !cible) { const o = x === null ? null : W.viser(x, y), oui = o && P.aPortee(o.i); W.marquer(oui ? o.i : null, ROUGE, .2); $('#vue').style.cursor = oui ? 'crosshair' : ''; } } });
  $('#vue').addEventListener('keydown', e => { if (e.key === ' ' || e.key === 'Enter') { e.preventDefault(); suivante(); } });
  const o = new ResizeObserver(marges); o.observe($('.bas')); o.observe($('#debut'));
  $('#partir').onclick = () => { $('#debut').close(); marges(); drone(); }; $('#debut').addEventListener('cancel', e => e.preventDefault()); $('#fin').addEventListener('cancel', e => e.preventDefault());
  $('#revoir').onclick = () => { if (etat !== 'jeu') return; P.drones++; drone().then(surveiller); };
  $('#son').onclick = e => { son.muet = !son.muet; e.currentTarget.setAttribute('aria-pressed', son.muet); };
  $('#modele').onclick = modele; $('#encore').onclick = () => { const n = Math.floor(Math.random() * 99999) + 1; history.replaceState(null, '', `?e=${n}`); preparer({ type: 'hasard', n }); };
  $('#filmer').onclick = filmer;
  $('#pseudo').onchange = e => { bande.nom = e.target.value.trim(); garder(); montrerBande(); };
  $('#partager').onclick = async e => {
    const b = e.currentTarget, t = b.textContent; if (jeu.type === 'jour' && !bande.g) { bande.g = hasard(8, 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789'); garder(); montrerBande(); }
    const x = jeu.resultat(); if (navigator.share && matchMedia('(pointer: coarse)').matches) return navigator.share({ text: x }).catch(() => {}); try { await navigator.clipboard.writeText(x); b.textContent = T.copie; } catch { prompt('', x); } setTimeout(() => { b.textContent = t; }, 2200);
  };
  try { const r = await fetch(new URL('./data/raid.json', import.meta.url)); if (!r.ok) throw 0; structures = (await r.json()).structures; } catch { return dire(T.rate2); }
  const u = new URLSearchParams(location.search), e = Number(u.get('e')), jour = { type: 'jour', n: numero() };
  if (/^[A-Z2-9]{8}$/.test(u.get('g'))) { bande.g = u.get('g'); garder(); }   // shortcut: une seule bande à la fois, la dernière rejointe
  try { await preparer(u.get('b') ? { type: 'defi', lien: u.get('b') } : Number.isInteger(e) && e > 0 && e < 1e6 ? { type: 'hasard', n: e } : jour); } catch (x) { await preparer(jour); $('#deja').textContent = x.message === T.impossible ? T.impossible : T.casse; }
  if (u.has('film')) filmer();
}
lancer();
