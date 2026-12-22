// Ce que l'appli retient sur l'appareil : serveurs, marqueurs, favoris, réglages.
import { useEffect, useReducer } from './lib/preact.js';

const CLE = 'vx-roam';
export const BLOCS = ['serveur', 'decouvrir', 'outils', 'minuteries', 'monuments', 'builds', 'recents', 'jeu'];
const DEFAUT = () => ({
  v: 1, serveurs: [], actif: null, marqueurs: {}, favoris: { objets: [], builds: [], outils: [] }, bases: [], escouade: { code: null, nom: '', c: 0 }, recents: [], usage: {},
  accueil: { ordre: BLOCS, caches: [] }, raid: { chemin: [], prix: {}, exclus: ['grenade.beancan'], devise: 'soufre' }, base: { plan: {}, joueurs: 1, stock: {} }, circuit: [], farm: [], checklist: { coches: {}, ajouts: [] }, minuteries: [], carte: { style: 'nuit', caches: ['nature'] },
});

const lire = () => { try { return { ...DEFAUT(), ...JSON.parse(localStorage.getItem(CLE) || '{}') }; } catch { return DEFAUT(); } };
let e = lire();
const abonnes = new Set();
const prevenir = () => abonnes.forEach(f => f());

export const etat = () => e;
export function maj(fn) {
  fn(e);
  try { localStorage.setItem(CLE, JSON.stringify(e)); } catch { /* navigation privée ou stockage plein : on garde en mémoire */ }
  prevenir();
}
export function useEtat() {
  const [, relancer] = useReducer(x => x + 1, 0);
  useEffect(() => { abonnes.add(relancer); return () => abonnes.delete(relancer); }, []);
  return e;
}
addEventListener('storage', ev => { if (ev.key === CLE) { e = lire(); prevenir(); } });

export const serveurActif = () => e.serveurs.find(s => s.id === e.actif) || null;
export const taux = () => ({ recolte: 1, fabrication: 1, decay: 1, entretien: 1, ...serveurActif()?.taux });
export const vu = (type, id) => maj(s => {
  s.recents = [{ type, id }, ...s.recents.filter(r => r.type !== type || r.id !== id)].slice(0, 24);
  if (type === 'outil') s.usage[id] = (s.usage[id] || 0) + 1;
});
export const estFavori = (type, id) => e.favoris[type].includes(id);
export const basculerFavori = (type, id) => maj(s => { const l = s.favoris[type]; s.favoris[type] = l.includes(id) ? l.filter(x => x !== id) : [id, ...l]; });

export const sauvegarde = () => JSON.stringify(e);
export function restaurer(texte) {
  const s = JSON.parse(texte);
  if (!s || s.v !== 1 || !Array.isArray(s.serveurs)) throw new Error("Ce fichier n'est pas une sauvegarde VX Roam");
  maj(() => { e = { ...DEFAUT(), ...s }; });
}

// L'ancienne adresse de l'appli renvoie ici avec les données gardées là-bas. Jamais par-dessus celles d'ici.
export function reprendre() {
  const r = location.hash.match(/^#reprise=([\w-]+)(.*)$/); if (!r) return;
  try { if (document.referrer.startsWith('https://rust-companion.visstickcb.workers.dev/') && !localStorage.getItem(CLE)) restaurer(new TextDecoder().decode(Uint8Array.from(atob(r[1].replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0)))); } catch { /* données illisibles : on repart de zéro */ }
  history.replaceState(null, '', '/#' + r[2].replace(/^#/, ''));
}

/* Les cartes importées pèsent quelques Mo : elles vont dans IndexedDB. */
const base = () => new Promise((ok, ko) => {
  const r = indexedDB.open(CLE, 1);
  r.onupgradeneeded = () => r.result.createObjectStore('cartes');
  r.onsuccess = () => ok(r.result); r.onerror = () => ko(r.error);
});
const tx = async (mode, fn) => { const b = await base(); try { return await new Promise((ok, ko) => { const t = b.transaction('cartes', mode), q = fn(t.objectStore('cartes')); t.oncomplete = () => ok(q?.result); t.onerror = t.onabort = () => ko(t.error); }); } finally { b.close(); } };
export const lireCarteGardee = id => tx('readonly', s => s.get(id)).catch(() => null);
export const garderCarte = (id, c) => tx('readwrite', s => s.put(c, id)).catch(() => {});
export const oublierCarte = id => tx('readwrite', s => { s.delete(id); s.delete(id + ':photo'); }).catch(() => {});
