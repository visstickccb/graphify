import { html, useState, Icone, Objet, Page, Bloc, Btn, Pas, Choix, Champ, Quantites, Vide, duree, entier, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { maj, taux, useEtat } from '../etat.js';
import { autonomie, entretien, fois, plafond } from '../calculs.js';
import { ajouterAuFarm, lancerMinuterie, lignesEntretien } from '../suivi.js';

const PERIODES = [[1 / 24, 'Heure'], [1, 'Jour'], [7, 'Semaine']];

export default function Entretien() {
  const e = useEtat(), { plan, joueurs, stock } = e.base, M = D.jeu.materiaux;
  const [mat, setMat] = useState('pierre'), [periode, setPeriode] = useState(1), [jours, setJours] = useState(1), [etats, setEtats] = useState({});
  const modif = fn => maj(x => fn(x.base)), poser = (k, n) => modif(b => { n ? b.plan[k] = n : delete b.plan[k]; });
  const r = entretien(lignesEntretien(plan), { joueurs, echelle: taux().entretien }), vide = !Object.keys(plan).length, tenue = autonomie(r.jour, stock);
  const compte = m => Object.entries(plan).filter(([k]) => k.endsWith(':' + m)).reduce((s, [, n]) => s + n, 0);
  return html`<${Page} titre="Entretien et decay" texte="Décris ta base, ou pars d'un build. Tu sais ce que l'armoire mange, et combien de temps tu peux partir." source="entretien"
    actions=${html`<select aria-label="Partir d'un build" onChange=${x => { const b = D.builds.find(y => y.id === x.target.value); x.target.value = ''; b && modif(z => { z.plan = { ...b.compte }; }); }} style="width:auto"><option value="">Partir d'un build…</option>${D.builds.map(b => html`<option value=${b.id}>${b.nom}</option>`)}</select>${!vide && html`<${Btn} k="n" i="corbeille" onClick=${() => modif(b => { b.plan = {}; })}>Vider<//>`}`}>
    <div class="deux"><div>
      <${Bloc} titre="Ta base"><${Choix} label="Matériau" v=${mat} set=${setMat} options=${M.map(m => [m.id, compte(m.id) ? `${m.nom} · ${compte(m.id)}` : m.nom])} />
        <div class="blocs">${D.jeu.blocs.filter(b => b.cout[mat]).map(b => html`<div key=${b.id}><svg class=${`forme ${mat}`} viewBox="0 0 32 32" aria-hidden="true"><path d=${b.forme} /></svg><span class="mil"><b>${b.nom}</b><small>${Object.entries(b.cout[mat]).map(([k, q]) => `${nb(q)} ${nomObjet(k).toLowerCase()}`).join(', ')}</small></span><${Pas} label=${`${b.nom} en ${mat}`} v=${plan[`${b.id}:${mat}`] || 0} max=${2000} set=${n => poser(`${b.id}:${mat}`, n)} /></div>`)}</div><//>
      <${Bloc} titre="Portes et murs extérieurs"><div class="blocs">${D.jeu.entretenus.map(id => html`<div key=${id}><${Objet} id=${id} t="36" /><span class="mil"><b>${nomObjet(id)}</b></span><${Pas} label=${nomObjet(id)} v=${plan[id] || 0} max=${2000} set=${n => poser(id, n)} /></div>`)}</div><//>
    </div><div class="colle"><div class="boite pile">
      ${vide ? html`<p class="doux">Ajoute des murs, des sols ou des portes pour voir ce que coûte ta base.</p>` : html`
        <div class="rangee ecart"><h3>À payer par</h3><${Choix} label="Période" v=${periode} set=${setPeriode} options=${PERIODES} /></div><${Quantites} tas=${fois(r.jour, periode)} d=${periode < 1 ? 1 : 0} />
        <p class="petit doux">${nb(r.blocs)} blocs, taxés à ${nb(r.fraction * 100, 1)} % de leur prix par jour.</p>`}
      <div class="rangee ecart"><span>Joueurs autorisés</span><${Pas} label="Joueurs autorisés" v=${joueurs} min=${1} max=${500} set=${n => modif(b => { b.joueurs = n; })} /></div>
      <p class="petit doux">${r.taxe ? `Taxe de groupe : +${nb(r.taxe * 100)} %.` : "Pas de taxe de groupe jusqu'à 4 joueurs."} Compte aussi les invités des serrures à code.</p>
      ${!vide && html`<hr /><h3>Dans ton armoire</h3><div class="stock">${Object.keys(r.jour).map(k => html`<label key=${k}><${Objet} id=${k} t="28" /><span class="mil">${nomObjet(k)}</span><input inputmode="numeric" value=${stock[k] || ''} placeholder="0" onChange=${x => modif(b => { b.stock[k] = entier(x.target.value); })} /></label>`)}</div>
        ${Object.values(stock).some(Boolean) && html`<div><div class="gros">${tenue.heures ? duree(tenue.heures * 3600) : '0 h'}</div><p class="doux">${tenue.heures ? `avant que ${nomObjet(tenue.limite).toLowerCase()} manque` : `Il manque : ${nomObjet(tenue.limite).toLowerCase()}`}</p></div>${tenue.heures > 0 && html`<${Btn} i="temps" onClick=${() => lancerMinuterie("Remplir l'armoire", tenue.heures * 3600)}>Me prévenir à temps<//>`}`}
        <hr /><div class="rangee ecart"><h3>Pour tenir</h3><span class="rangee"><${Pas} label="Jours à tenir" v=${jours} min=${1} max=${30} set=${setJours} />jour${jours > 1 ? 's' : ''}</span></div><${Quantites} tas=${Object.fromEntries(Object.entries(fois(r.jour, jours)).map(([k, q]) => [k, plafond(q)]))} /><${Btn} k="p" i="farm" onClick=${() => ajouterAuFarm(fois(r.jour, jours))}>Ajouter au farm<//>`}
    </div></div></div>
    <${Bloc} titre="Sans entretien, ta base tombe en"><div class="defile"><table class="tab"><thead><tr><th>Matériau</th><th>État actuel</th><th class="d">Temps restant</th><th><span class="cache">Minuterie</span></th></tr></thead><tbody>${M.map(m => { const v = etats[m.id] ?? 100, t = m.decay * v / 100 / taux().decay; return html`<tr key=${m.id}><td><span class="qte"><span class=${`mat ${m.id}`} style="width:26px;height:26px"></span><span>${m.nom}</span></span></td><td><label class="reglette"><input type="range" min="1" max="100" value=${v} aria-label=${`État : ${m.nom}`} onInput=${x => setEtats({ ...etats, [m.id]: +x.target.value })} /><span>${v} %</span></label></td><td class="d"><b>${duree(t)}</b></td><td class="d"><${Btn} k="n s i" i="temps" aria-label=${`Lancer une minuterie pour ${m.nom}`} title="Lancer une minuterie" onClick=${() => lancerMinuterie(`${m.nom} détruit par le decay`, t)} /></td></tr>`; })}</tbody></table></div>
      ${taux().decay !== 1 && html`<p class="petit doux">Calculé avec le decay de ton serveur : ×${nb(taux().decay, 2)}.</p>`}<//><//>`;
}
