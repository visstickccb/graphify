import { html, useMemo, useState, Icone, Objet, Page, Bloc, Btn, Plier, Choix, Quantites, copier, duree, entier, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { maj, taux, useEtat } from '../etat.js';
import { decomposer, melange, soufreUnite, unites } from '../calculs.js';
import { ajouterAuFarm } from '../suivi.js';

// Planches, briques ou tôle : on reconnaît le mur sans lire son nom.
const JOINTS = { paille: 'M8 4v24M12 4v24M16 4v24M20 4v24M24 4v24', bois: 'M10 4v24M16 4v24M22 4v24M4 9h24M4 23h24', pierre: 'M4 10h24M4 16h24M4 22h24M12 4v6M20 4v6M8 10v6M16 10v6M24 10v6M12 16v6M20 16v6M8 22v6M16 22v6M24 22v6', metal: 'M7 4v24M10 4v24M13 4v24M16 4v24M19 4v24M22 4v24M25 4v24M4 16h24', blinde: 'M4 12h24M4 20h24M16 4v8M10 12v8M22 12v8M16 20v8M7 7h.01M25 7h.01M7 25h.01M25 25h.01' };
const Structure = ({ s, t = 40 }) => s.objet ? html`<${Objet} id=${s.objet} t=${t} />` : html`<svg class=${`forme ${s.mat}`} style=${`width:${t}px;height:${t}px`} viewBox="0 0 32 32" aria-hidden="true"><path d=${D.jeu.blocs.find(b => b.id === s.bloc)?.forme} />${s.fam === 'Murs' && html`<path class="joints" d=${JOINTS[s.mat]} />`}</svg>`;
// Ce qu'on casse dans presque tous les raids ; le reste s'ouvre à la demande.
const COURANTS = ['objet.door.hinged.metal', 'objet.wall.frame.garagedoor', 'objet.door.hinged.toptier', 'objet.door.double.hinged.metal', 'mur.bois', 'mur.pierre', 'mur.metal', 'mur.blinde'];

export default function Raid() {
  const e = useEtat(), { chemin, prix } = e.raid, exclus = e.raid.exclus || [], devise = e.raid.devise || 'soufre';
  const [tout, setTout] = useState(false), [fam, setFam] = useState(D.structures[0]?.fam), [methode, setMethode] = useState('');
  const S = useMemo(() => new Map(D.structures.map(s => [s.id, s])), []), familles = [...new Set(D.structures.map(s => s.fam))];
  const modif = fn => maj(x => fn(x.raid)), combien = id => chemin.find(l => l.id === id)?.n || 0;
  const mettre = (id, n) => modif(r => { const l = r.chemin.find(x => x.id === id); if (!n) r.chemin = r.chemin.filter(x => x.id !== id); else if (l) l.n = Math.min(99, n); else r.chemin.push({ id, n }); });
  const soufre = useMemo(() => Object.fromEntries(D.explosifs.map(x => [x.id, soufreUnite(D.objets, x.id)])), []);
  const cout = id => devise === 'prix' ? (prix[id] > 0 ? prix[id] : Infinity) : soufre[id] || Infinity;
  const lignes = chemin.filter(l => S.has(l.id)).map(l => ({ ...l, s: S.get(l.id) })), dispo = D.explosifs.filter(x => !exclus.includes(x.id)), avecPrix = Object.values(prix).some(p => p > 0);

  const seuls = dispo.map(x => { const n = lignes.reduce((t, l) => t + unites(l.s, x.id) * l.n, 0); return { x, n, soufre: Number.isFinite(n) ? decomposer(D.objets, { [x.id]: n }).base.sulfur : Infinity, prix: prix[x.id] > 0 ? n * prix[x.id] : null }; }).filter(r => r.n > 0).sort((a, b) => a.soufre - b.soufre);
  const mixte = useMemo(() => {
    const tas = {}; let total = 0;
    for (const l of lignes) { const m = melange(l.s, dispo.map(x => x.id), cout); if (!m) return null; total += m.cout * l.n; for (const [k, v] of Object.entries(m.unites)) tas[k] = (tas[k] || 0) + v * l.n; }
    return lignes.length ? { tas, total } : null;
  }, [JSON.stringify(e.raid)]);
  const choisi = methode && seuls.find(r => r.x.id === methode && Number.isFinite(r.n)) ? { [methode]: seuls.find(r => r.x.id === methode).n } : mixte?.tas;
  const detail = choisi && decomposer(D.objets, choisi, D.matieres), prixTotal = choisi && Object.entries(choisi).reduce((s, [k, n]) => s + (prix[k] > 0 ? prix[k] * n : NaN), 0);

  // Une seule liste : ce qui est courant, ce que tu as déjà choisi, ou toute une famille.
  const montrees = tout ? D.structures.filter(s => s.fam === fam) : [...COURANTS.map(id => S.get(id)).filter(Boolean), ...lignes.map(l => l.s).filter(s => !COURANTS.includes(s.id))];
  const tuile = s => { const n = combien(s.id); return html`<div key=${s.id} class=${`cible ${n ? 'on' : ''}`}><button type="button" onClick=${() => mettre(s.id, n + 1)} aria-label=${`Ajouter : ${s.nom}`}><${Structure} s=${s} t="64" /><b>${s.nom}</b></button>${n > 0 && html`<span class="combien"><button type="button" aria-label=${`Retirer : ${s.nom}`} onClick=${() => mettre(s.id, n - 1)}>−</button><b>${n}</b><button type="button" aria-label=${`Ajouter encore : ${s.nom}`} onClick=${() => mettre(s.id, n + 1)}>+</button></span>`}</div>`; };

  return html`<${Page} titre="Que vas-tu casser ?" texte="Touche chaque porte et chaque mur sur ton chemin." source="raid">
    <div class="deux raid"><div>
      ${tout && html`<${Choix} label="Type de structure" v=${fam} set=${setFam} options=${familles.map(f => [f, f])} />`}
      <div class="cibles">${montrees.map(tuile)}</div>
      <div class="actions"><${Btn} k="n" i=${tout ? 'moins' : 'plus'} onClick=${() => setTout(!tout)}>${tout ? 'Voir seulement les plus courantes' : 'Autre chose à casser'}<//>${lignes.length > 0 && html`<${Btn} k="n" i="corbeille" onClick=${() => modif(r => { r.chemin = []; })}>Tout effacer<//>`}</div>
    </div>
    <div class="colle"><div class="boite pile resultat">
      ${!lignes.length ? html`<p class="doux">Ce qu'il te faut s'affichera ici.</p>` : html`
        <div><h3>${methode ? `Tout en ${D.explosifs.find(x => x.id === methode).nom.toLowerCase()}` : 'Au moins cher'}</h3><div class="gros">${devise === 'prix' && !methode ? nb(mixte?.total ?? NaN) : nb(detail?.base.sulfur || 0)}<small>${devise === 'prix' && !methode ? 'au total' : 'soufre'}</small></div></div>
        ${choisi ? html`<${Quantites} tas=${choisi} />` : html`<p class="att">${devise === 'prix' ? 'Renseigne au moins un prix utile pour ce raid.' : 'Aucun explosif autorisé ne peut casser tout ça.'}</p>`}
        ${methode && html`<${Btn} k="s" onClick=${() => setMethode('')}>Revenir au moins cher<//>`}
        ${detail && html`<${Btn} i="copier" onClick=${() => copier(`Raid : ${lignes.map(l => `${l.n}× ${l.s.nom}`).join(', ')}\n${Object.entries(choisi).map(([k, n]) => `${n}× ${nomObjet(k)}`).join(', ')}\n${nb(detail.base.sulfur)} soufre`, 'Plan de raid copié')}>Copier pour mon équipe<//>
          <${Plier} titre="Les ressources à farmer"><${Quantites} tas=${detail.base} /><p class="petit doux">Fabrication : ${duree(detail.temps / taux().fabrication)} au premier établi qui convient.${Number.isFinite(prixTotal) ? ` Prix d'achat : ${nb(prixTotal)}.` : ''}</p><${Btn} k="s" i="farm" onClick=${() => ajouterAuFarm(detail.base)}>Mettre dans ma liste de farm<//><//>`}
        <${Plier} titre="Avec un seul explosif"><table class="tab"><tbody>${seuls.map(r => html`<tr key=${r.x.id} class=${methode === r.x.id ? 'choisie' : ''}><td><button type="button" class="qte" disabled=${!Number.isFinite(r.n)} onClick=${() => setMethode(methode === r.x.id ? '' : r.x.id)}><${Objet} id=${r.x.id} t="30" /><span>${r.x.nom}</span></button></td><td class="d"><b>${Number.isFinite(r.n) ? nb(r.n) : 'Impossible'}</b></td><td class="d doux">${Number.isFinite(r.n) ? `${nb(r.soufre)} soufre` : ''}</td>${avecPrix && html`<td class="d">${r.prix != null && Number.isFinite(r.n) ? nb(r.prix) : ''}</td>`}</tr>`)}</tbody></table><//>`}
      <${Plier} titre="Mes explosifs et leurs prix"><p class="petit doux">Décoche ce que tu n'as pas.</p><div class="puces">${D.explosifs.map(x => html`<button type="button" aria-pressed=${!exclus.includes(x.id)} onClick=${() => modif(r => { r.exclus = exclus.includes(x.id) ? exclus.filter(y => y !== x.id) : [...exclus, x.id]; })}>${x.court}</button>`)}</div>
        <${Choix} label="Chercher le moins cher en" v=${devise} set=${v => modif(r => { r.devise = v; })} options=${[['soufre', 'En soufre'], ['prix', 'Avec les prix du serveur']]} />
        ${devise === 'prix' && D.explosifs.map(x => html`<label class="rangee ecart" key=${x.id}><span class="qte"><${Objet} id=${x.id} t="26" /><span>${x.nom}</span></span><input inputmode="numeric" style="width:90px" value=${prix[x.id] || ''} placeholder="0" onChange=${v => modif(r => { r.prix[x.id] = entier(v.target.value); })} /></label>`)}<//>
    </div></div></div>${detail && html`<button type="button" class="total" onClick=${() => document.querySelector('.resultat').scrollIntoView({ block: 'center', behavior: 'smooth' })}><b>${nb(detail.base.sulfur || 0)}</b> soufre<span>Voir le détail</span></button>`}<//>`;
}
