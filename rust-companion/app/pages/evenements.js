import { html, useEffect, useState, Icone, Objet, Page, Bloc, Btn, Tag, Champ, duree, entier } from '../ui.js';
import { D } from '../donnees.js';
import { maj, useEtat } from '../etat.js';
import { wipeForce } from '../calculs.js';
import { lancerMinuterie } from '../suivi.js';
import { mettre, S } from '../escouade.js';

// liste : celles de l'escouade, sinon les miennes.
export function Minuteries({ liste }) {
  const e = useEtat(), [, tic] = useState(0), l = liste ? liste.map(m => ({ ...m, id: m.cle, fin: m.fin - S.ecart })) : e.minuteries;
  const relancer = m => liste ? mettre(m.cle, { ...m, fin: Date.now() + S.ecart + m.duree * 1000 }) : maj(x => { const y = x.minuteries.find(z => z.id === m.id); y.fin = Date.now() + y.duree * 1000; y.dit = false; });
  const oter = m => liste ? mettre(m.cle, null) : maj(x => { x.minuteries = x.minuteries.filter(z => z.id !== m.id); });
  useEffect(() => { if (!l.length) return; const t = setInterval(() => tic(x => x + 1), 1000); return () => clearInterval(t); }, [l.length]);
  return html`<ul class="minuteries">${[...l].sort((a, b) => a.fin - b.fin).map(m => { const r = Math.max(0, (m.fin - Date.now()) / 1000); return html`<li key=${m.id} class=${r ? '' : 'finie'}><div class="mil"><span>${m.nom}${liste && m.q && html`<small class="doux"> par ${m.q}</small>`}</span><div class="jauge"><i style=${`width:${100 - r / m.duree * 100}%`}></i></div></div><b class="gros">${r ? chrono(r) : 'Terminé'}</b>${!r && html`<${Btn} k="s" onClick=${() => relancer(m)}>Relancer<//>`}<${Btn} k="n s i" i="croix" aria-label=${`Supprimer la minuterie ${m.nom}`} onClick=${() => oter(m)} /></li>`; })}</ul>`;
}
const chrono = s => { s = Math.ceil(s); const h = Math.floor(s / 3600), z = n => String(n).padStart(2, '0'); return s >= 86400 ? duree(s) : `${h ? h + ':' : ''}${h ? z(Math.floor(s % 3600 / 60)) : Math.floor(s / 60)}:${z(s % 60)}`; };

export default function Evenements() {
  const e = useEtat(), [nom, setNom] = useState(''), [min, setMin] = useState(30);
  return html`<${Page} titre="Événements" texte="Ce qui se passe sur la carte, ce que ça rapporte, et des minuteries pour ne rien rater." source="evenements">
    <${Bloc} titre="Mes minuteries">${e.minuteries.length ? html`<${Minuteries} />` : html`<p class="doux">Lance une minuterie quand un événement commence, ou crée la tienne.</p>`}
      <form class="rangee" style="margin-top:16px;align-items:end" onSubmit=${ev => { ev.preventDefault(); lancerMinuterie(nom.trim() || 'Minuterie', min * 60); setNom(''); }}><${Champ} label="Nom"><input type="text" maxlength="60" value=${nom} placeholder="Four, reset, rendez-vous…" onInput=${x => setNom(x.target.value)} /><//><${Champ} label="Minutes"><input inputmode="numeric" value=${min} style="width:90px" onChange=${x => setMin(entier(x.target.value, 1, 10080))} /><//><${Btn} type="submit" i="temps">Lancer<//></form>
      <p class="petit doux" style="margin-top:10px">Garde l'appli ouverte ou installée : c'est elle qui sonne.</p><//>
    <div class="evenements">${D.evenements.map(x => html`<article key=${x.id}><header><span class="embleme"><${Icone} n=${x.ic || 'evenements'} t="22" /></span><div class="mil"><h2>${x.nom}</h2><small class="doux">${x.en}</small></div>${x.danger && html`<${Tag} k=${x.danger === 'Élevé' ? 'mal' : x.danger === 'Moyen' ? 'att' : ''}>Danger ${x.danger.toLowerCase()}<//>`}</header>
      <p>${x.texte}</p><dl>${Object.entries({ ...(x.id === 'wipe' && { Prochain: new Date(wipeForce()).toLocaleString('fr-FR', { weekday: 'long', day: 'numeric', month: 'long', hour: 'numeric', minute: '2-digit' }) }), ...x.faits }).map(([k, v]) => html`<div><dt>${k}</dt><dd>${v}</dd></div>`)}</dl>
      ${x.minuteries?.length > 0 && html`<div class="actions">${x.minuteries.map(m => html`<${Btn} k="s" i="temps" onClick=${() => lancerMinuterie(m.nom, m.s)}>${m.nom}, ${duree(m.s)}<//>`)}</div>`}</article>`)}</div><//>`;
}
