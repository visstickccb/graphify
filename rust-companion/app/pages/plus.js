import { html, Icone, Page } from '../ui.js';
import { OUTILS, PRINCIPAL } from '../app.js';

const GROUPES = [['Ton serveur, ton équipe', ['serveurs', 'escouade', 'checklist']], ['Calculer', ['fabrication', 'recyclage', 'entretien', 'farm', 'electricite', 'comparer']], ['Apprendre', ['monuments', 'evenements', 'commandes']]];

export default function Plus() {
  return html`<${Page} titre="Plus d'outils">${GROUPES.map(([g, ids]) => html`<section class="bloc" key=${g}><h2>${g}</h2><div class="outils">${ids.map(id => OUTILS.find(o => o.id === id)).map(o => html`<a key=${o.id} href=${`#/${o.id}`}><${Icone} n=${o.ic} t="24" /><span><b>${o.nom}</b><small>${o.dit}</small></span></a>`)}</div></section>`)}
    <a class="doux petit souligne" href="#/sources">D'où viennent les chiffres, et ta sauvegarde</a><//>`;
}
