import { html, useMemo, useState, Objet, Page, Bloc, Btn, Pas, Chercher, Quantites, Vide, duree, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { recycler, somme } from '../calculs.js';

export default function Recyclage({ id }) {
  const T = D.jeu.recycleurs, [l, setL] = useState(() => D.objets.get(id)?.rec ? [{ id, n: 1 }] : []), [type, setType] = useState(T[0].id);
  const rec = T.find(x => x.id === type);
  const poser = i => setL(v => v.some(x => x.id === i) ? v.map(x => x.id === i ? { ...x, n: x.n + 1 } : x) : [...v, { id: i, n: 1 }]);
  const lignes = useMemo(() => l.map(x => ({ ...x, r: recycler(D.objets.get(x.id), x.n, rec.taux) })), [l, type]);
  const total = somme(...lignes.map(x => x.r)), cout = somme(...l.map(x => { const f = D.objets.get(x.id).fab; return f ? Object.fromEntries(Object.entries(f.i).map(([k, q]) => [k, q * x.n / f.n])) : {}; })), perte = Object.fromEntries(Object.entries(cout).map(([k, q]) => [k, q - (total[k] || 0)]).filter(([, q]) => q > .01));
  // Le recycleur avale 10 % de la pile maximale à chaque tour.
  const tours = l.reduce((s, x) => s + Math.ceil(x.n / Math.max(1, Math.ceil(D.objets.get(x.id).pile * .1))), 0);
  return html`<${Page} titre="Recyclage" texte="Vide ton sac ici : tu sauras ce que le recycleur rend, et ce que tu perds, avant de faire le trajet." source="recyclage" actions=${l.length > 0 && html`<${Btn} k="n" i="corbeille" onClick=${() => setL([])}>Vider<//>`}>
    <div class="recycleurs" role="radiogroup" aria-label="Recycleur">${T.map(x => html`<button type="button" role="radio" key=${x.id} aria-checked=${type === x.id} onClick=${() => setType(x.id)}><i style=${`background:${x.coul}`}></i><b>${Math.round(x.taux * 100)} %</b><span>${x.nom}</span><small>${x.ou}</small></button>`)}</div>
    <div class="deux"><div><${Bloc}><${Chercher} label="Objet à recycler" placeholder="Ajouter un objet à recycler" liste=${D.recyclables} onChoix=${poser} /><//>
      ${l.length ? html`<div class="liste">${lignes.map(x => html`<div key=${x.id}><${Objet} id=${x.id} t="44" /><div class="mil"><a href=${`#/wiki/${x.id}`}><b>${nomObjet(x.id)}</b></a><small>${Object.entries(x.r).map(([k, q]) => `${nb(q, 1)} ${nomObjet(k).toLowerCase()}`).join(', ')}</small></div><${Pas} label=${nomObjet(x.id)} v=${x.n} set=${n => setL(n ? l.map(y => y.id === x.id ? { ...y, n } : y) : l.filter(y => y.id !== x.id))} /></div>`)}</div>` : html`<${Vide} i="recyclage" titre="Ton sac est vide">Ajoute des composants, des armes ou des vêtements.<//>`}</div>
      <div class="colle"><div class="boite pile"><h2 class="h3">Tu récupères</h2><${Quantites} tas=${total} d=${1} vide="Ajoute un objet pour voir le résultat." />
        ${l.length > 0 && html`<p class="petit doux">Une décimale est une chance : 2,5 donne 2 ou 3.${rec.t ? ` Environ ${duree(tours * rec.t)} de recyclage.` : ''}</p>`}
        ${Object.keys(perte).length > 0 && html`<hr /><h2 class="h3">Tu perds</h2><p class="petit doux">Par rapport au coût de fabrication.</p><${Quantites} tas=${perte} d=${1} />`}</div></div></div><//>`;
}
