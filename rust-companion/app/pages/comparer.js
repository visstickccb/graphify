import { html, useState, Objet, Page, Btn, Choix, Chercher, Vide, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';

// Sens : +1 = plus c'est haut mieux c'est, -1 = plus c'est bas mieux c'est, 0 = simple information.
const ARMES = [['degats', 'Dégâts par balle', 1], ['cadence', 'Coups par minute', 1], ['dps', 'Dégâts par seconde', 1], ['chargeur', 'Chargeur', 1], ['recharge', 'Rechargement (s)', -1], ['portee', 'Portée efficace (m)', 1], ['vitesse', 'Vitesse de la balle (m/s)', 1], ['precision', 'Dispersion au viseur', -1], ['modules', 'Emplacements', 1], ['munition', 'Munition', 0]];
const ARMURES = [['balles', 'Balles', 1], ['melee', 'Corps à corps', 1], ['fleches', 'Flèches', 1], ['morsure', 'Morsures', 1], ['radiation', 'Radiation', 1], ['froid', 'Froid', 1], ['explosion', 'Explosion', 1], ['zones', 'Zones couvertes', 0]];

export default function Comparer({ id }) {
  const depart = D.armures.some(x => x.id === id) ? 'armures' : 'armes', [type, setType] = useState(depart), [choix, setChoix] = useState({ armes: depart === 'armes' && id ? [id] : [], armures: depart === 'armures' && id ? [id] : [] });
  const liste = D[type], l = choix[type].map(i => liste.find(x => x.id === i)).filter(Boolean), lignes = (type === 'armes' ? ARMES : ARMURES).filter(([k]) => l.some(x => x[k] != null));
  const poser = v => setChoix({ ...choix, [type]: v }), unite = type === 'armures' ? ' %' : '';
  return html`<${Page} titre="Comparateur" texte="Mets jusqu'à quatre objets côte à côte. La meilleure valeur de chaque ligne est en vert." source=${type} actions=${html`<${Choix} label="Comparer" v=${type} set=${setType} options=${[['armes', 'Armes'], ['armures', 'Armures']]} />`}>
    ${l.length < 4 && html`<div class="bloc" style="max-width:520px"><${Chercher} label="Ajouter au comparateur" placeholder=${type === 'armes' ? 'Ajouter une arme' : 'Ajouter une pièce d’armure'} liste=${liste.filter(x => !choix[type].includes(x.id)).map(x => ({ id: x.id, nom: nomObjet(x.id), sous: D.objets.get(x.id)?.en }))} onChoix=${i => poser([...choix[type], i])} /></div>`}
    ${!l.length ? html`<${Vide} i="comparer" titre="Rien à comparer pour l'instant">Ajoute deux ${type === 'armes' ? 'armes' : 'pièces'} pour voir la différence.<//>` : html`<div class="defile"><table class="tab duel"><thead><tr><th></th>${l.map(x => html`<th key=${x.id}><a href=${`#/wiki/${x.id}`}><${Objet} id=${x.id} t="72" /><b>${nomObjet(x.id)}</b></a><${Btn} k="n s" onClick=${() => poser(choix[type].filter(y => y !== x.id))}>Retirer<//></th>`)}</tr></thead>
      <tbody>${lignes.map(([k, nom, sens]) => { const v = l.map(x => x[k]).filter(Number.isFinite), top = sens > 0 ? Math.max(...v) : Math.min(...v), fond = Math.max(...v, 1); return html`<tr key=${k}><th scope="row">${nom}</th>${l.map(x => { const n = x[k], num = Number.isFinite(n), mieux = num && sens && v.length > 1 && n === top && v.some(y => y !== top); return html`<td class=${mieux ? 'mieux' : ''}><b>${num ? nb(n, 1) + (k === 'zones' ? '' : unite) : n ?? '—'}</b>${num && sens !== 0 && html`<span class="jauge"><i style=${`width:${n / fond * 100}%`}></i></span>`}</td>`; })}</tr>`; })}</tbody></table></div>`}<//>`;
}
