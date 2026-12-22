import { html, useMemo, useState, Icone, Objet, Page, Bloc, Btn, Lien, Pas, Choix, Qte, Quantites, Tag, Vide, copier, duree, entier, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { maj, taux, useEtat } from '../etat.js';
import { decomposer, melange, soufreUnite, unites } from '../calculs.js';
import { ajouterAuFarm } from '../suivi.js';

const Structure = ({ s, t = 40 }) => s.objet ? html`<${Objet} id=${s.objet} t=${t} />` : html`<svg class=${`forme ${s.mat}`} style=${`width:${t}px;height:${t}px`} viewBox="0 0 32 32" aria-hidden="true"><path d=${D.jeu.blocs.find(b => b.id === s.bloc)?.forme} /></svg>`;

export default function Raid() {
  const e = useEtat(), { chemin, prix } = e.raid, exclus = e.raid.exclus || [], devise = e.raid.devise || 'soufre';
  const [fam, setFam] = useState(D.structures[0]?.fam), [voirPrix, setVoirPrix] = useState(false), [methode, setMethode] = useState('');
  const S = useMemo(() => new Map(D.structures.map(s => [s.id, s])), []), familles = [...new Set(D.structures.map(s => s.fam))];
  const modif = fn => maj(x => fn(x.raid));
  const ajouter = id => modif(r => { const l = r.chemin.find(x => x.id === id); l ? l.n++ : r.chemin.push({ id, n: 1 }); });
  const soufre = useMemo(() => Object.fromEntries(D.explosifs.map(x => [x.id, soufreUnite(D.objets, x.id)])), []);
  const cout = id => devise === 'prix' ? (prix[id] > 0 ? prix[id] : Infinity) : soufre[id] || Infinity;
  const lignes = chemin.filter(l => S.has(l.id)).map(l => ({ ...l, s: S.get(l.id) })), dispo = D.explosifs.filter(x => !exclus.includes(x.id));

  const seuls = dispo.map(x => { const n = lignes.reduce((t, l) => t + unites(l.s, x.id) * l.n, 0); return { x, n, soufre: Number.isFinite(n) ? decomposer(D.objets, { [x.id]: n }).base.sulfur : Infinity, prix: prix[x.id] > 0 ? n * prix[x.id] : null }; }).filter(r => r.n > 0).sort((a, b) => a.soufre - b.soufre);
  const mixte = useMemo(() => {
    const tas = {}; let total = 0;
    for (const l of lignes) { const m = melange(l.s, dispo.map(x => x.id), cout); if (!m) return null; total += m.cout * l.n; for (const [k, v] of Object.entries(m.unites)) tas[k] = (tas[k] || 0) + v * l.n; }
    return lignes.length ? { tas, total } : null;
  }, [JSON.stringify(e.raid)]);
  const choisi = methode && seuls.find(r => r.x.id === methode && Number.isFinite(r.n)) ? { [methode]: seuls.find(r => r.x.id === methode).n } : mixte?.tas;
  const detail = choisi && decomposer(D.objets, choisi, D.matieres), prixTotal = choisi && Object.entries(choisi).reduce((s, [k, n]) => s + (prix[k] > 0 ? prix[k] * n : NaN), 0);

  return html`<${Page} titre="Calcul de raid" texte="Ajoute ce que tu vas casser, de la porte d'entrée jusqu'à l'armoire. L'appli trouve la façon la moins chère." source="raid"
    actions=${lignes.length > 0 && html`<${Btn} k="n" i="corbeille" onClick=${() => modif(r => { r.chemin = []; })}>Vider<//>`}>
    <div class="deux">
      <div>
        <${Bloc} titre="Structures"><${Choix} label="Type de structure" v=${fam} set=${setFam} options=${familles.map(f => [f, f])} />
          <div class="structures">${D.structures.filter(s => s.fam === fam).map(s => html`<button type="button" key=${s.id} onClick=${() => ajouter(s.id)}><${Structure} s=${s} t="44" /><span><b>${s.nom}</b><small>${nb(s.pv)} PV</small></span><${Icone} n="plus" t="18" /></button>`)}</div><//>
        <${Bloc} titre="Ton chemin">${lignes.length ? html`<ol class="chemin">${lignes.map((l, i) => html`<li key=${l.id}><i>${i + 1}</i><${Structure} s=${l.s} /><div class="mil"><b>${l.s.nom}</b><small>${resume(l.s, dispo)}</small></div><${Pas} label=${l.s.nom} v=${l.n} min=${0} max=${99} set=${n => modif(r => { n ? r.chemin.find(x => x.id === l.id).n = n : r.chemin = r.chemin.filter(x => x.id !== l.id); })} /></li>`)}</ol>` : html`<${Vide} i="raid" titre="Ton chemin est vide">Clique sur une structure ci-dessus pour l'ajouter.<//>`}<//>
        ${lignes.length > 0 && html`<${Bloc} titre="Avec un seul explosif"><div class="defile"><table class="tab"><thead><tr><th>Explosif</th><th class="d">Quantité</th><th class="d">Soufre</th>${Object.values(prix).some(p => p > 0) && html`<th class="d">Prix</th>`}</tr></thead><tbody>
          ${seuls.map((r, i) => html`<tr key=${r.x.id} class=${methode === r.x.id ? 'choisie' : ''}><td><button type="button" class="qte" disabled=${!Number.isFinite(r.n)} onClick=${() => setMethode(methode === r.x.id ? '' : r.x.id)}><${Objet} id=${r.x.id} t="30" /><span>${r.x.nom}</span></button></td><td class="d"><b>${Number.isFinite(r.n) ? nb(r.n) : 'Impossible'}</b></td><td class="d">${Number.isFinite(r.n) ? nb(r.soufre) : ''}</td>${Object.values(prix).some(p => p > 0) && html`<td class="d">${r.prix != null && Number.isFinite(r.n) ? nb(r.prix) : ''}</td>`}</tr>`)}</tbody></table></div><//>`}
      </div>
      <div class="colle"><div class="boite pile">
        ${!lignes.length ? html`<p class="doux">Le coût total s'affichera ici.</p>` : html`
          <div><h3>${methode ? D.explosifs.find(x => x.id === methode).nom : 'La façon la moins chère'}</h3><div class="gros">${devise === 'prix' && !methode ? nb(mixte?.total ?? NaN) : nb(detail?.base.sulfur || 0)}<small>${devise === 'prix' && !methode ? 'au total' : 'soufre'}</small></div></div>
          ${choisi ? html`<${Quantites} tas=${choisi} />` : html`<p class="att">${devise === 'prix' ? 'Renseigne au moins un prix utile pour ce chemin.' : 'Aucun explosif autorisé ne peut casser ce chemin.'}</p>`}
          ${methode && html`<${Btn} k="s" onClick=${() => setMethode('')}>Revenir au moins cher<//>`}
          ${detail && html`<hr /><h3>À réunir</h3><${Quantites} tas=${detail.base} /><p class="petit doux">Fabrication : ${duree(detail.temps / taux().fabrication)} au premier établi qui convient.</p>
          ${Number.isFinite(prixTotal) && html`<p>Prix d'achat : <b>${nb(prixTotal)}</b></p>`}
          <div class="rangee"><${Btn} k="p" i="farm" onClick=${() => ajouterAuFarm(detail.base)}>Ajouter au farm<//><${Btn} i="copier" onClick=${() => copier(`Raid : ${lignes.map(l => `${l.n}× ${l.s.nom}`).join(', ')}\n${Object.entries(choisi).map(([k, n]) => `${n}× ${nomObjet(k)}`).join(', ')}\n${nb(detail.base.sulfur)} soufre`, 'Plan de raid copié')}>Copier<//></div><${Lien} k="n" i="checklist" href="#/checklist">Préparer la checklist<//>`}`}
        <hr /><h3>Explosifs que tu peux utiliser</h3><div class="puces">${D.explosifs.map(x => html`<button type="button" aria-pressed=${!exclus.includes(x.id)} onClick=${() => modif(r => { r.exclus = exclus.includes(x.id) ? exclus.filter(y => y !== x.id) : [...exclus, x.id]; })}>${x.court}</button>`)}</div>
        <${Btn} k="n s" aria-expanded=${voirPrix} onClick=${() => setVoirPrix(!voirPrix)}>${voirPrix ? 'Masquer les prix' : 'Calculer avec les prix de ton serveur'}<//>
        ${voirPrix && html`<div class="pile"><p class="petit doux">Prix d'une unité, dans la monnaie que tu veux (ferraille, HQM…).</p><${Choix} label="Chercher le moins cher en" v=${devise} set=${v => modif(r => { r.devise = v; })} options=${[['soufre', 'En soufre'], ['prix', 'En prix']]} />${D.explosifs.map(x => html`<label class="rangee ecart"><span class="qte"><${Objet} id=${x.id} t="26" /><span>${x.nom}</span></span><input inputmode="numeric" style="width:90px" value=${prix[x.id] || ''} placeholder="0" onChange=${v => modif(r => { r.prix[x.id] = entier(v.target.value); })} /></label>`)}</div>`}
      </div></div>
    </div><//>`;
}
const resume = (s, l) => l.filter(x => Number.isFinite(unites(s, x.id))).map(x => `${unites(s, x.id)} ${x.court}`).join(' · ');
