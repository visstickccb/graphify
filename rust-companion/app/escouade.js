// L'escouade en direct : un code, et toute l'équipe partage marqueurs, bases, objectifs et comptes à rebours. Sans compte.
import { useEffect, useReducer } from './lib/preact.js';
import { etat, maj } from './etat.js';

const ABC = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789', TYPES = ['base', 'ennemi', 'farm', 'danger', 'rdv', 'cachette'];
export const COULEURS = ['#b9f34a', '#6db1f0', '#f0a53a', '#e08bd0', '#5fd6c4', '#f0684f', '#c9a2ff', '#ffe27a'];
const RAISONS = { 4004: 'Aucune escouade ne porte ce code. Vérifie-le, ou crée la tienne.', 4001: 'Cette escouade est complète (12 joueurs).' };
// lien : hors, connexion ou direct. vus : où pointe chaque joueur sur la carte. ecart : avance de l'horloge du serveur sur la nôtre.
export const S = { lien: 'hors', moi: null, gens: [], doc: {}, vus: new Map(), ecart: 0, erreur: '' };
export const lireCode = t => { const c = String(t).toUpperCase().replace(/^.*ESCOUADE\//, '').replace(/[^A-Z\d]/g, ''); return /^[A-HJ-NP-Z2-9]{8}$/.test(c) ? c : null; };
export const joli = c => `${c.slice(0, 4)}-${c.slice(4)}`;

const abonnes = new Set(), oreilles = new Set(), dire = () => abonnes.forEach(f => f());
export function useEscouade() { const [, f] = useReducer(x => x + 1, 0); useEffect(() => { abonnes.add(f); return () => abonnes.delete(f); }, []); return S; }
// Pointeurs et signaux passent à part : ils ne redessinent pas toute l'appli. f({ t: 'vu' | 'ping', q, k, x, z, n }).
export function ecouter(f) { oreilles.add(f); return () => oreilles.delete(f); }
export const joueur = q => S.gens.find(g => g.id === q) || { id: q, nom: 'Un coéquipier', c: 0 };
export const enEscouade = () => !!etat().escouade.code;

/* ---------- Ce qu'on accepte des autres ---------- */
const txt = (v, n) => String(v ?? '').slice(0, n), nbr = (v, a, b) => Number.isFinite(v) ? Math.min(b, Math.max(a, v)) : null;
export function propre(k, v) {
  if (!v || typeof v !== 'object') return null;
  const q = txt(v.q, 20), g = k[0];
  if (g === 'm') return TYPES.includes(v.t) && [v.x, v.z].every(n => Math.abs(n) < 6000) ? { t: v.t, x: v.x, z: v.z, n: txt(v.n, 60), c: txt(v.c, 400), k: txt(v.k, 60), q, r: nbr(v.r, 0, 360) || 0, ...(/^[\w-]{21,4800}$/.test(v.b) && { b: v.b }) } : null;
  if (g === 'o') return /^[\w.-]{1,60}$/.test(v.id) && v.but > 0 && Number.isFinite(v.fait) ? { id: v.id, but: nbr(v.but, 1, 1e9), fait: nbr(v.fait, 0, 1e9), q } : null;
  if (g === 't') return Number.isFinite(v.fin) && v.duree > 0 ? { nom: txt(v.nom, 60) || 'Minuterie', fin: v.fin, duree: nbr(v.duree, 1, 1e6), q } : null;
  if (g === 'f') return txt(v.n, 1) ? { n: txt(v.n, 160), fait: !!v.fait, qui: txt(v.qui, 20), date: nbr(v.date, 0, 1e14) || 0, q } : null;
  if (g === 's') return /^[\w:.-]{1,60}$/.test(v.id) ? { id: v.id, manuel: !!v.manuel, nom: txt(v.nom, 200) || 'Serveur', adresse: txt(v.adresse, 80), taille: nbr(v.taille, 1000, 6000), graine: nbr(v.graine, 0, 2147483647), carte: /^https:\/\/\S{1,400}$/.test(v.carte?.fichier) ? { fichier: v.carte.fichier } : null, taux: Object.fromEntries(Object.entries(v.taux || {}).filter(([c, n]) => ['recolte', 'fabrication', 'entretien', 'decay'].includes(c) && n > 0 && n < 1e4)), q } : null;
  return null;
}
// Valeurs d'un genre : m marqueurs, o objectifs, t minuteries, f à faire, s serveur.
export const liste = g => Object.entries(S.doc).filter(([k]) => k[0] === g).map(([cle, v]) => ({ ...v, cle }));

/* ---------- Connexion ---------- */
let ws, essais = 0, reprise, battement, page = '', depots = [];
const aEnvoyer = new Map();   // écritures pas encore parties : elles survivent à une coupure
const poster = m => { if (ws?.readyState !== 1 || S.lien !== 'direct') return false; ws.send(JSON.stringify(m)); return true; };
const envoyer = k => { const x = aEnvoyer.get(k); if (x && poster({ t: 'met', k, v: x.v })) aEnvoyer.delete(k); };
const sePresenter = () => { const { nom, c } = etat().escouade; poster({ t: 'moi', nom, c, k: page }); };
// Un joueur qui se reconnecte apparaît deux fois le temps que l'ancienne connexion tombe.
const noter = l => { S.gens = l.filter((g, i) => g.id === S.moi || !l.some((h, j) => j > i && h.nom === g.nom && h.c === g.c)); for (const [q, v] of S.vus) if (!l.some(g => g.id === q && g.k === v.k)) S.vus.delete(q); };

export function brancher(neuf) {
  clearTimeout(reprise); clearInterval(battement);
  const { code } = etat().escouade; if (!code) return;
  Object.assign(S, { lien: 'connexion', erreur: '' }); dire();
  const w = ws = new WebSocket(`${location.origin.replace('http', 'ws')}/api/escouade/${code}${neuf ? '?neuf' : ''}`);
  w.onmessage = ev => {
    if (w !== ws || ev.data === 'p') return;
    const m = JSON.parse(ev.data);
    if (m.t === 'tout') {
      essais = 0; neuf = false; Object.assign(S, { lien: 'direct', moi: m.moi, ecart: m.h - Date.now(), vus: new Map(), doc: Object.fromEntries(Object.entries(m.doc).map(([k, v]) => [k, propre(k, v)]).filter(([, v]) => v)) }); noter(m.gens);
      const e = etat().escouade, pris = new Set(m.gens.filter(g => g.id !== m.moi && g.nom !== e.nom).map(g => g.c)), libre = COULEURS.findIndex((_, i) => !pris.has(i));
      if (pris.has(e.c) && libre >= 0) maj(x => { x.escouade.c = libre; });
      sePresenter(); battement = setInterval(() => w.readyState === 1 && w.send('p'), 40000);
      for (const [k, { v }] of aEnvoyer) { if (v) S.doc[k] = v; else delete S.doc[k]; envoyer(k); }
      depots = depots.filter(d => !poster(d));
    } else if (m.t === 'gens') noter(m.gens);
    else if (m.t === 'met') { if (aEnvoyer.has(m.k)) return; const v = propre(m.k, m.v); if (v) S.doc[m.k] = v; else delete S.doc[m.k]; }
    else if (m.t === 'plein') S.erreur = "Le tableau de l'escouade est plein : supprimez d'anciens marqueurs.";
    else { if (m.t === 'vu') S.vus.set(m.q, m); return oreilles.forEach(f => f(m)); }
    dire();
  };
  w.onclose = ev => {
    if (w !== ws) return;
    clearInterval(battement); Object.assign(S, { lien: 'connexion', gens: [], vus: new Map() });
    if (ev.code === 4009) { const e = etat().escouade; return creer(e.nom, e.c); }   // code déjà pris : un autre
    if (RAISONS[ev.code]) { ws = null; Object.assign(S, { lien: 'hors', erreur: RAISONS[ev.code] }); maj(e => { e.escouade.code = null; }); return dire(); }
    // Coupure : on retente, de plus en plus rarement.
    reprise = setTimeout(() => brancher(neuf), Math.min(30000, 1000 * 2 ** essais++)); dire();
  };
}
const vider = () => { aEnvoyer.forEach(x => clearTimeout(x.t)); aEnvoyer.clear(); depots = []; Object.assign(S, { moi: null, gens: [], doc: {}, vus: new Map(), erreur: '' }); };
export function creer(nom, c) { const n = aEnvoyer.get('s:1'); vider(); maj(e => { e.escouade = { code: [...crypto.getRandomValues(new Uint8Array(8))].map(x => ABC[x % 32]).join(''), nom, c }; }); brancher(true); if (n) mettre('s:1', n.v); }
export function rejoindre(code, nom, c) { vider(); maj(e => { e.escouade = { code, nom, c }; }); brancher(); }
export function quitter() { clearTimeout(reprise); clearInterval(battement); const w = ws; ws = null; w?.close(); vider(); S.lien = 'hors'; maj(e => { e.escouade.code = null; }); dire(); }
export function seNommer(nom, c) { maj(e => { Object.assign(e.escouade, { nom, c }); }); sePresenter(); }
const reveiller = () => { if (!document.hidden && enEscouade() && ws?.readyState > 1) { essais = 0; brancher(); } };
addEventListener('online', reveiller); globalThis.document?.addEventListener('visibilitychange', reveiller);

/* ---------- Écrire ---------- */
// L'écran change tout de suite ; un curseur qu'on fait glisser ne part qu'une fois lâché.
export function mettre(k, v) {
  if (v && !(v = propre(k, { ...v, q: v.q || etat().escouade.nom }))) return;
  if (v) S.doc[k] = v; else delete S.doc[k];
  clearTimeout(aEnvoyer.get(k)?.t); aEnvoyer.set(k, { v, t: setTimeout(envoyer, v ? 250 : 0, k) }); dire();
}
export function plus(k, n) { const m = { t: 'plus', k, n }; if (!poster(m)) depots.push(m); }
export const signaler = (k, x, z, n) => poster({ t: 'ping', k, x, z, n });
export function surCarte(k) { page = k; sePresenter(); }
let dernier = [0, 1e9, 1e9];
// Trois fois par seconde au plus, et seulement si quelqu'un regarde la même carte.
export function pointer(k, x, z) { if (Date.now() - dernier[0] < 330 || Math.hypot(x - dernier[1], z - dernier[2]) < 8 || !S.gens.some(g => g.id !== S.moi && g.k === k)) return; dernier = [Date.now(), x, z]; poster({ t: 'vu', k, x, z }); }
