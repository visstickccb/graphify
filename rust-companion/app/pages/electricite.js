import { html, Icone, Objet, Page, Bloc, Btn, Pas, Chercher, Vide, duree, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { maj, useEtat } from '../etat.js';
import { circuit } from '../calculs.js';

const role = o => o.produit ? 'produit' : o.capacite ? 'stocke' : 'consomme';
const ROLES = { produit: ['Production', 'electricite'], stocke: ['Batteries', 'calques'], consomme: ['Consommation', 'bas'] };

export default function Electricite() {
  const e = useEtat(), E = D.electricite, l = e.circuit.filter(x => E.some(y => y.id === x.id)).map(x => ({ ...x, o: E.find(y => y.id === x.id) })), c = circuit(l);
  const liste = E.map(x => ({ id: x.id, nom: nomObjet(x.id), sous: x.produit ? `+${x.produit} rW` : x.capacite ? `${nb(x.capacite)} rWm` : `−${x.consomme} rW` }));
  const poser = id => maj(x => { const y = x.circuit.find(z => z.id === id); y ? y.n++ : x.circuit.push({ id, n: 1 }); });
  const max = Math.max(c.produit, c.consomme, 1), nuit = c.consomme && c.stock ? c.stock / c.consomme * 60 : 0, manqueSortie = c.stock && c.consomme > c.debit && c.consomme > c.produit;
  return html`<${Page} titre="Électricité" texte="Ajoute ce que tu branches : tu vois tout de suite si ça tient, et combien de temps la batterie prend le relais." source="electricite" actions=${l.length > 0 && html`<${Btn} k="n" i="corbeille" onClick=${() => maj(x => { x.circuit = []; })}>Vider<//>`}>
    <div class="deux"><div><${Bloc}><${Chercher} label="Appareil électrique" placeholder="Ajouter un panneau, une batterie, une tourelle" liste=${liste} onChoix=${poser} /><//>
      ${!l.length ? html`<${Vide} i="electricite" titre="Ton circuit est vide">Commence par une source : panneau solaire, éolienne ou générateur.<//>` : Object.entries(ROLES).map(([k, [titre]]) => { const x = l.filter(y => role(y.o) === k); return x.length > 0 && html`<${Bloc} titre=${titre}><div class="liste">${x.map(y => html`<div key=${y.id}><${Objet} id=${y.id} t="44" /><div class="mil"><a href=${`#/wiki/${y.id}`}><b>${nomObjet(y.id)}</b></a><small>${y.o.produit ? `${nb(y.o.produit)} rW au mieux${y.o.note ? `, ${y.o.note}` : ''}` : y.o.capacite ? `${nb(y.o.capacite)} rW-minutes, sortie ${nb(y.o.debit)} rW` : `${nb(y.o.consomme)} rW`}</small></div><${Pas} label=${nomObjet(y.id)} v=${y.n} max=${500} set=${n => maj(z => { n ? z.circuit.find(w => w.id === y.id).n = n : z.circuit = z.circuit.filter(w => w.id !== y.id); })} /></div>`)}</div><//>`; })}</div>
      <div class="colle"><div class="boite pile"><div><h2 class="h3">${c.solde >= 0 ? 'Il te reste' : 'Il te manque'}</h2><div class=${`gros ${c.solde < 0 ? 'mal' : ''}`}>${nb(Math.abs(c.solde))}<small>rW</small></div></div>
        <div class="balance"><div><span>Production</span><b>${nb(c.produit)}</b><i style=${`width:${c.produit / max * 100}%`}></i></div><div class="conso"><span>Consommation</span><b>${nb(c.consomme)}</b><i style=${`width:${c.consomme / max * 100}%`}></i></div></div>
        ${c.stock > 0 && html`<hr /><h2 class="h3">Sur batterie seule</h2><div class="gros">${c.consomme ? duree(nuit) : '—'}</div><p class="petit doux">Une nuit dure environ ${duree(D.jeu.nuit)}.${c.consomme && nuit >= D.jeu.nuit ? ' Ça tient.' : c.consomme ? " Ajoute une batterie pour passer la nuit." : ''}</p>`}
        ${manqueSortie && html`<div class="note att"><${Icone} n="alerte" /><span>Tes batteries sortent ${nb(c.debit)} rW au maximum : c'est moins que ta consommation.</span></div>`}
        <p class="petit doux">Un panneau solaire produit moins le matin et le soir, une éolienne dépend du vent et de la hauteur. Garde de la marge.</p></div></div></div><//>`;
}
