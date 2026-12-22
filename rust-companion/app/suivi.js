// Ce qui circule entre les pages : objectifs de farm, minuteries, liste de pièces d'une base.
import { etat, maj } from './etat.js';
import { annoncer } from './ui.js';
import { D } from './donnees.js';
import { fois, plafond, somme } from './calculs.js';
import { liste, S } from './escouade.js';

export function ajouterAuFarm(tas) {
  maj(e => { for (const [id, n] of Object.entries(tas)) { const l = e.farm.find(x => x.id === id); if (l) l.but += plafond(n); else e.farm.push({ id, but: plafond(n), fait: 0 }); } });
  annoncer('Ajouté à tes objectifs de farm');
}

// Sonne quand une minuterie finit, quelle que soit la page ouverte. On n'attend que la prochaine : rien ne tourne entre-temps.
let attente;
const dites = new Set();
export function surveiller() {
  clearTimeout(attente);
  // Celles de l'escouade : on ne sonne pas pour une minuterie finie pendant que l'appli était fermée.
  const equipe = liste('t').map(m => ({ ...m, fin: m.fin - S.ecart })).filter(m => !dites.has(m.cle + m.fin));
  for (const m of equipe) if (m.fin <= Date.now()) { dites.add(m.cle + m.fin); if (Date.now() - m.fin < 15e3) sonner(m.nom); }
  const finies = etat().minuteries.filter(m => !m.dit && m.fin <= Date.now());
  if (finies.length) { maj(e => { for (const m of e.minuteries) if (m.fin <= Date.now()) m.dit = true; }); for (const m of finies) sonner(m.nom); }
  const l = [...etat().minuteries.filter(m => !m.dit), ...equipe.filter(m => m.fin > Date.now())];
  // setTimeout déborde après 24 jours : on revérifie au plus tard dans l'heure.
  if (l.length) attente = setTimeout(surveiller, Math.min(3600e3, Math.min(...l.map(m => m.fin)) - Date.now() + 50));
}
function sonner(nom) {
  annoncer(`${nom} : c'est terminé`);
  try { const a = new AudioContext(), g = a.createGain(); g.connect(a.destination); g.gain.value = .18; [0, .22, .44].forEach((t, i) => { const o = a.createOscillator(); o.frequency.value = [660, 660, 990][i]; o.connect(g); o.start(a.currentTime + t); o.stop(a.currentTime + t + .14); }); setTimeout(() => a.close(), 1500); } catch { /* pas de sortie audio */ }
  if ('Notification' in self && Notification.permission === 'granted') navigator.serviceWorker?.getRegistration().then(r => r ? r.showNotification('Rust Companion', { body: `${nom} : c'est terminé`, icon: new URL('./logo-192.png', import.meta.url).href }) : new Notification('Rust Companion', { body: `${nom} : c'est terminé` })).catch(() => {});
}

export function lancerMinuterie(nom, secondes) {
  if (!(secondes > 0)) return;
  maj(e => { e.minuteries.push({ id: crypto.randomUUID(), nom, fin: Date.now() + secondes * 1000, duree: secondes }); });
  if ('Notification' in self && Notification.permission === 'default') Notification.requestPermission();
  annoncer(`Minuterie lancée : ${nom}`);
}

/* Une base = { 'wall:pierre': 4, 'door.hinged.metal': 2 } : « bloc:matériau » pour la construction, sinon un objet posé. */
const piece = cle => { const [id, mat] = cle.split(':'); return mat ? { bloc: D.jeu.blocs.find(b => b.id === id), mat } : { objet: D.objets.get(id) }; };
const RESSOURCES = new Set(['wood', 'stones', 'metal.fragments', 'metal.refined']);
// Seules les ressources brutes d'un objet posé demandent de l'entretien, pas ses composants.
export const lignesEntretien = plan => Object.entries(plan).flatMap(([cle, n]) => {
  const { bloc, mat, objet } = piece(cle);
  if (bloc) return bloc.cout[mat] ? [{ cout: bloc.cout[mat], n, bloc: true }] : [];
  if (!objet?.fab || !D.jeu.entretenus.includes(objet.id)) return [];
  return [{ cout: Object.fromEntries(Object.entries(objet.fab.i).filter(([k]) => RESSOURCES.has(k)).map(([k, q]) => [k, q / objet.fab.n])), n, fixe: D.jeu.entretienFixe[objet.id] }];
});
// Construire = poser en paille, puis améliorer. Les objets posés sont comptés à leur prix de fabrication.
export const coutPlan = plan => somme(...Object.entries(plan).map(([cle, n]) => {
  const { bloc, mat, objet } = piece(cle);
  if (bloc) return fois(mat === 'paille' ? bloc.cout.paille : somme(bloc.cout.paille, bloc.cout[mat]), n);
  return objet?.fab ? Object.fromEntries(Object.entries(objet.fab.i).map(([k, q]) => [k, q * n / objet.fab.n])) : {};
}));
