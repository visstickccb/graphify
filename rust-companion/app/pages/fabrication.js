import { html, useMemo, useState, Objet, Page, Bloc, Btn, Pas, Choix, Case, Chercher, Quantites, Favori, Vide, duree, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { taux } from '../etat.js';
import { decomposer, dureeFab } from '../calculs.js';
import { ajouterAuFarm } from '../suivi.js';

// Matières qu'on ramasse plus souvent qu'on ne les fabrique : on s'arrête là, sauf demande contraire.
export const MATIERES = new Set(['lowgradefuel', 'scrap', 'cloth', 'leather', 'charcoal']);

export default function Fabrication({ id }) {
  const [l, setL] = useState(() => D.objets.get(id)?.fab ? [{ id, n: 1 }] : []), [profond, setProfond] = useState(true), [etabli, setEtabli] = useState(0);
  const poser = i => setL(v => v.some(x => x.id === i) ? v.map(x => x.id === i ? { ...x, n: x.n + 1 } : x) : [...v, { id: i, n: 1 }]);
  const r = useMemo(() => {
    const besoins = Object.fromEntries(l.map(x => [x.id, x.n]));
    const stop = profond ? MATIERES : new Set(D.fabricables.map(x => x.id).filter(x => !besoins[x]));
    return decomposer(D.objets, besoins, stop, etabli);
  }, [l, profond, etabli]);
  const min = Math.max(0, ...r.etapes.map(x => D.objets.get(x.id).fab.e || 0)), vitesse = taux().fabrication;
  return html`<${Page} titre="Fabrication" texte="Choisis un ou plusieurs objets : l'appli additionne tout ce qu'il faut réunir et le temps de fabrication." source="objets" actions=${l.length > 0 && html`<${Btn} k="n" i="corbeille" onClick=${() => setL([])}>Vider<//>`}>
    <div class="deux"><div>
      <${Bloc}><${Chercher} label="Objet à fabriquer" placeholder="Ajouter un objet à fabriquer" liste=${D.fabricables} onChoix=${poser} /><//>
      ${l.length ? html`<div class="liste bloc">${l.map(x => html`<div key=${x.id}><${Objet} id=${x.id} t="44" /><a class="mil" href=${`#/wiki/${x.id}`}><b>${nomObjet(x.id)}</b><small>${D.objets.get(x.id).fab.e ? `Établi ${D.objets.get(x.id).fab.e}` : 'Sans établi'}, ${duree(dureeFab(D.objets.get(x.id).fab, etabli) / vitesse)}${D.objets.get(x.id).fab.n > 1 ? ` pour ${D.objets.get(x.id).fab.n}` : ''}</small></a><${Pas} label=${nomObjet(x.id)} v=${x.n} max=${100000} set=${n => setL(n ? l.map(y => y === x ? { ...y, n } : y) : l.filter(y => y !== x))} /></div>`)}</div>` : html`<${Vide} i="fabrication" titre="Rien à fabriquer pour l'instant">Cherche une arme, un explosif, un meuble…<//>`}
      ${r.etapes.length > 1 && html`<${Bloc} titre="Dans l'ordre"><table class="tab"><thead><tr><th>Étape</th><th class="d">Quantité</th><th class="d">Établi</th><th class="d">Temps</th></tr></thead><tbody>${r.etapes.map(x => html`<tr key=${x.id}><td><a class="qte" href=${`#/wiki/${x.id}`}><${Objet} id=${x.id} t="30" /><span>${nomObjet(x.id)}</span></a></td><td class="d"><b>${nb(x.n)}</b></td><td class="d">${D.objets.get(x.id).fab.e || '—'}</td><td class="d">${duree(x.t / vitesse)}</td></tr>`)}</tbody></table><//>`}
    </div><div class="colle"><div class="boite pile">
      <div><h3>Temps total</h3><div class="gros">${l.length ? duree(r.temps / vitesse) : '—'}</div>${min > 0 && html`<p class="doux">Établi ${min} obligatoire</p>`}</div>
      <div class="pile"><span class="petit doux">Établi le plus proche de toi</span><${Choix} label="Établi" v=${etabli} set=${setEtabli} options=${[[0, 'Juste ce qu’il faut'], [1, '1'], [2, '2'], [3, '3']]} /><p class="petit doux">Un établi un niveau au-dessus divise le temps par 2, deux niveaux par 4.</p></div>
      <hr /><h3>À réunir</h3><${Quantites} tas=${r.base} vide="Ajoute un objet pour voir la liste." /><${Case} v=${profond} set=${setProfond}>Décomposer jusqu'aux matières de base<//>
      ${l.length > 0 && html`<${Btn} k="p" i="farm" onClick=${() => ajouterAuFarm(r.base)}>Ajouter au farm<//>`}
    </div></div></div><//>`;
}
