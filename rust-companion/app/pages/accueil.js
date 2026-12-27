import { html, Icone, Objet, Bloc, dans, nb } from '../ui.js';
import { serveurActif, useEtat } from '../etat.js';
import { wipeForce } from '../calculs.js';
import { Minuteries } from './evenements.js';

const image = n => new URL(`../images/${n}.webp`, import.meta.url);
const CHOIX = [['carte', 'Voir la carte', "L'île en 3D, les monuments, et où construire.", 'ile'], ['raid', 'Calculer un raid', 'Dis ce que tu casses, lis combien de soufre il faut.', 'raid'], ['atelier', 'Dessiner ma base', 'Pose tes murs en 3D et regarde si elle tient.', 'atelier'], ['wiki', 'Chercher un objet', "Sa recette, où il se trouve, ce qu'il rend.", null]];
const OBJETS = ['rifle.ak', 'explosive.timed', 'metal.facemask', 'rocket.launcher', 'syringe.medical', 'smg.mp5'];

export default function Accueil() {
  const e = useEtat(), s = serveurActif();
  return html`<div class="page accueil"><h1>Que veux-tu faire ?</h1>
    <div class="liens"><a class="mon-serveur" href="#/serveurs">${s ? html`<span class=${`point ${s.statut === 'online' ? 'on' : s.manuel ? '' : 'off'}`}></span><b>${s.nom}</b>${s.places > 0 && html`<span>${nb(s.joueurs)} / ${nb(s.places)} joueurs</span>`}<span>wipe ${dans(s.prochainWipe || wipeForce())}</span>` : html`<${Icone} n="serveur" /><b>Ajoute ton serveur</b><span>pour voir sa vraie carte</span>`}<${Icone} n="chevron" t="16" /></a>
    <a class="mon-serveur" href="#/escouade"><${Icone} n="escouade" /><b>${e.escouade.code ? 'Mon escouade' : 'Joue avec ton équipe'}</b><${Icone} n="chevron" t="16" /></a>
    <a class="mon-serveur" href="/raid-du-jour"><${Icone} n="raid" /><b>Raid du jour</b><span>une base à raider en 3D, la même pour tous</span><${Icone} n="chevron" t="16" /></a></div>
    <nav class="grands" aria-label="Que veux-tu faire">${CHOIX.map(([id, t, x, i]) => html`<a key=${id} href=${`#/${id}`}>${i ? html`<img src=${image(i)} width="720" height="420" alt="" />` : html`<span class="vrac" aria-hidden="true">${OBJETS.map(o => html`<${Objet} id=${o} t="96" />`)}</span>`}<b>${t}</b><small>${x}</small></a>`)}</nav>
    ${e.minuteries.length > 0 && html`<${Bloc} titre="En cours"><${Minuteries} /><//>`}</div>`;
}
