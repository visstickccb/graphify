// Recherche et suivi des serveurs, via le petit relais /api de l'appli.
import { etat, maj } from './etat.js';

export const prendre = (u, o) => fetch(u, o).catch(() => { throw new Error('Pas de connexion. Réessaie quand le réseau revient.'); });
const appel = async chemin => {
  const r = await prendre(chemin, { headers: { accept: 'application/json' } });
  const j = await r.json().catch(() => ({}));
  if (!r.ok) throw Object.assign(new Error(j.erreur || 'Le service des serveurs ne répond pas. Réessaie dans une minute.'), { statut: r.status });
  return j;
};
export const trouver = q => appel(`/api/serveurs?q=${encodeURIComponent(q)}`).then(j => j.serveurs);
export const lireServeur = id => appel(`/api/serveurs/${encodeURIComponent(id)}`).then(j => j.serveur);
export const carteRustMaps = (taille, graine) => appel(`/api/carte?taille=${taille}&graine=${graine}`);
export const versionJeu = () => appel('/api/version');

// Les taux saisis à la main par le joueur passent avant ceux annoncés par le serveur. Une info absente n'efface pas celle qu'on a.
const connu = o => Object.fromEntries(Object.entries(o).filter(([, v]) => v != null));
export function fusion(ancien, neuf) {
  // Nouveau wipe : la taille, la graine et le fichier d'avant décrivent l'ancienne carte.
  const a = ancien?.wipe && neuf.wipe && ancien.wipe !== neuf.wipe ? { ...ancien, taille: null, graine: null, carte: null } : ancien;
  return { ...a, ...connu(neuf), taux: { ...neuf.taux, ...a?.tauxPerso }, tauxPerso: a?.tauxPerso };
}
export const ajouter = s => maj(e => { const i = e.serveurs.findIndex(x => x.id === s.id); i < 0 ? e.serveurs.unshift(fusion(null, s)) : e.serveurs[i] = fusion(e.serveurs[i], s); e.actif = s.id; });
export const retirer = id => maj(e => { e.serveurs = e.serveurs.filter(s => s.id !== id); if (e.actif === id) e.actif = e.serveurs[0]?.id || null; });
export async function rafraichir(id) {
  const s = etat().serveurs.find(x => x.id === id);
  if (!s || s.manuel) return s;
  const n = await lireServeur(id);
  maj(e => { const i = e.serveurs.findIndex(x => x.id === id); if (i >= 0) e.serveurs[i] = fusion(e.serveurs[i], n); });
  return n;
}
