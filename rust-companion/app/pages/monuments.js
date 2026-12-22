import { html, useEffect, useMemo, useState, Icone, Objet, Page, Bloc, Lien, Btn, Tag, Acces, Vide, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { lireCarteGardee, serveurActif, useEtat, vu } from '../etat.js';
import { grille } from '../calculs.js';
import { FAMILLES, ResumeMonument } from './carte.js';
import { lancerMinuterie } from '../suivi.js';

const FILTRES = [['', 'Tous'], ['cartes', "Cartes d'accès"], ['verte', 'Carte verte'], ['bleue', 'Carte bleue'], ['rouge', 'Carte rouge'], ['recycleur', 'Recycleur'], ['calme', 'Sans radiation'], ['sur', 'Zone sûre']];
const garde = (m, f) => !f || (f === 'recycleur' ? m.recycleur : f === 'calme' ? m.radiation === '' : f === 'sur' ? m.famille === 'sur' : m.cartes?.includes(f));
let filtre = '';

export default function Monuments({ id }) { return id ? html`<${Fiche} key=${id} id=${id} />` : html`<${Liste} />`; }

function Liste() {
  const [f, setF] = useState(filtre), tous = [...D.monuments.values()], l = tous.filter(m => garde(m, f));
  useEffect(() => { filtre = f; }, [f]);
  return html`<${Page} titre="Monuments" texte="Ce qu'il faut emporter, où brancher les fusibles, et ce que tu y gagnes." source="monuments">
    <div class="puces filtres" role="group" aria-label="Filtrer">${FILTRES.map(([k, t]) => html`<button type="button" aria-pressed=${f === k} onClick=${() => setF(k)}>${t}</button>`)}</div>
    ${f === 'cartes' ? html`<${Cartes} />` : Object.entries(FAMILLES).map(([k, [nom]]) => { const x = l.filter(m => m.famille === k); return x.length > 0 && html`<${Bloc} titre=${nom}><div class="liste double">${x.map(m => html`<a key=${m.id} href=${`#/monuments/${m.id}`}><span class=${`embleme ${k}`}><${Icone} n=${m.ic || FAMILLES[k][1]} t="22" /></span><span class="mil"><b>${m.nom}</b><small>${m.resume || m.en}</small></span><span class="rangee">${m.cartes?.map(c => html`<${Acces} c=${c} />`)}${m.recycleur && html`<${Icone} n="recycleur" t="18" />`}${m.radiation && html`<${Icone} n="radiation" t="18" />`}</span></a>`)}</div><//>`; })}
    ${!l.length && f !== 'cartes' && html`<${Vide} i="monuments" titre="Aucun monument ne correspond" />`}<//>`;
}

function Cartes() {
  const tous = [...D.monuments.values()];
  return html`<div>${D.jeu.cartesAcces.map(c => html`<${Bloc} key=${c.id}><div class="carte-acces"><${Acces} c=${c.id} /><h2>Carte ${c.id}</h2></div><div class="deux"><div><h3>Où la trouver</h3><ul class="puce">${c.trouver.map(t => html`<li>${t}</li>`)}</ul></div><div><h3>Portes qu'elle ouvre</h3><div class="puces">${tous.filter(m => m.cartes?.includes(c.id)).map(m => html`<a href=${`#/monuments/${m.id}`}>${m.nom}</a>`)}</div></div></div><//>`)}<div class="note"><${Icone} n="info" /><span>${D.jeu.regleEnigmes}</span></div></div>`;
}

function Fiche({ id }) {
  useEtat();
  const m = D.monuments.get(id), s = serveurActif(), [lieux, setLieux] = useState(null);
  useEffect(() => { if (!m) return; vu('monument', id); document.title = `${m.nom} · Rust Companion`; lireCarteGardee(s?.id || 'libre').then(c => setLieux(c && c.lieux.filter(([p]) => (typeof p === 'string' ? p : D.prefabs[p]?.[0]) === id).map(([, x, z]) => grille(x, z, c.taille)))); }, [id, s?.id]);
  if (!m) return html`<${Page} titre="Monument introuvable"><${Lien} href="#/monuments">Retour aux monuments<//><//>`;
  return html`<div class="page fiche"><a class="retour" href="#/monuments"><${Icone} n="chevron" t="18" />Monuments</a>
    <header class="tete"><div><h1>${m.nom}</h1><p>${m.en !== m.nom ? `${m.en}. ` : ''}${m.resume || ''}</p></div><div class="actions">${lieux?.length > 0 && html`<${Lien} i="carte" href="#/carte">${lieux.length > 1 ? `${lieux.length} sur ta carte : ` : 'Sur ta carte : '}${lieux.slice(0, 4).join(', ')}<//>`}</div></header>
    <div class="deux"><div>
      ${m.enigmes?.map(p => html`<${Bloc} key=${p.titre} titre=${p.titre}><div class="rangee" style="margin-bottom:14px">${p.cartes?.map(c => html`<${Acces} c=${c} />`)}${p.fusibles > 0 && html`<a class="qte" href="#/wiki/fuse"><${Objet} id="fuse" t="28" /><b>${p.fusibles}</b><span>fusible${p.fusibles > 1 ? 's' : ''}</span></a>`}${p.gain && html`<${Tag} k="vif">${p.gain}<//>`}</div><ol class="etapes">${p.etapes.map(t => html`<li>${t}</li>`)}</ol><//>`)}
      ${m.famille === 'sur' ? html`<${Vide} i="info" titre="Zone sûre">Range ton arme : les gardes tirent sur ceux qui la sortent.<//>` : !m.enigmes?.length && m.caisses && html`<${Vide} i="info" titre="Pas d'énigme ici">Tu peux le vider sans carte ni fusible.<//>`}
      ${m.conseils?.length > 0 && html`<${Bloc} titre="Pour bien le farmer"><ul class="puce">${m.conseils.map(t => html`<li>${t}</li>`)}</ul><//>`}
    </div><div class="colle"><div class="boite pile"><${ResumeMonument} m=${m} />
      ${m.caisses && html`<h3>Caisses et barils</h3><table class="tab"><tbody>${Object.entries(m.caisses).map(([k, n]) => html`<tr><td>${k}</td><td class="d"><b>${n}</b></td></tr>`)}</tbody></table>`}
      ${m.enigmes?.length > 0 && html`<${Btn} i="temps" onClick=${() => lancerMinuterie(`Énigme : ${m.nom}`, D.jeu.resetEnigme)}>Je viens de l'ouvrir<//><p class="petit doux">${D.jeu.regleEnigmes}</p>`}
      ${m.page && html`<a class="source" href=${m.page} target="_blank" rel="noopener"><span class="orig">Source</span>Guide complet</a>`}</div></div></div></div>`;
}
