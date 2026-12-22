import { html, useState, Icone, Objet, Page, Bloc, Btn, Lien, Champ, Chercher, Plier, annoncer, copier, duree, entier, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { maj, serveurActif, useEtat } from '../etat.js';
import { ajouter } from '../serveur.js';
import { COULEURS, creer, joli, lireCode, liste, mettre, plus, quitter, rejoindre, seNommer, useEscouade } from '../escouade.js';
import { Minuteries } from './evenements.js';

const NOMS = ['Vert', 'Bleu', 'Orange', 'Rose', 'Turquoise', 'Rouge', 'Violet', 'Jaune'];
export const Pastille = ({ g, t = 30 }) => html`<span class="pastille" style=${`--c:${COULEURS[g.c]};--t:${t}px`} title=${g.nom} aria-hidden="true">${[...g.nom][0]?.toUpperCase()}</span>`;
const Identite = ({ v, set }) => html`<div class="identite"><${Champ} label="Ton pseudo"><input type="text" maxlength="20" autocomplete="nickname" value=${v.nom} placeholder="Joueur" onInput=${x => set({ nom: x.target.value })} /><//>
  <fieldset class="teintes"><legend>Ta couleur</legend>${COULEURS.map((k, i) => html`<button type="button" aria-label=${NOMS[i]} title=${NOMS[i]} aria-pressed=${v.c === i} style=${`--c:${k}`} onClick=${() => set({ c: i })}></button>`)}</fieldset></div>`;
const partage = ({ id, manuel, nom, adresse, taille, graine, carte, taux }) => ({ id, manuel, nom, adresse, taille, graine, carte, taux });

export default function Escouade({ id }) {
  const e = useEtat(), q = useEscouade(), moi = e.escouade, invite = lireCode(id || ''), autre = invite && invite !== moi.code ? invite : null, [code, setCode] = useState('');
  const set = v => moi.code ? seNommer(v.nom ?? moi.nom, v.c ?? moi.c) : maj(x => { Object.assign(x.escouade, v); });
  const entrer = t => { const c = lireCode(t); if (!c) return annoncer('Un code fait 8 lettres et chiffres, comme ABCD-2345', 'ko'); rejoindre(c, moi.nom, moi.c); location.hash = '#/escouade'; };
  const lancer = () => { creer(moi.nom, moi.c); const s = serveurActif(); if (s) mettre('s:1', partage(s)); };
  if (!moi.code || autre) return html`<${Page} k="seule" titre="Joue avec ton équipe" texte="Un code, et vous voyez tous la même carte en direct.">
    ${q.erreur && html`<div class="note att bloc" role="alert"><${Icone} n="alerte" /><span>${q.erreur}</span></div>`}
    <${Identite} v=${moi} set=${set} />
    ${autre ? html`<div class="invitation"><div><small>Tu es invité dans l'escouade</small><b class="gros">${joli(autre)}</b></div><${Btn} k="p" i="joueurs" onClick=${() => entrer(autre)}>Rejoindre<//>${moi.code && html`<p class="petit doux">Tu quitteras l'escouade ${joli(moi.code)}.</p>`}</div>`
      : html`<div class="entrees"><section><h2>Crée la tienne</h2><p>Tu reçois un code à envoyer à tes coéquipiers, jusqu'à 12 joueurs.</p><${Btn} k="p" i="plus" onClick=${lancer}>Créer une escouade<//></section>
        <section><h2>Rejoins ton équipe</h2><p>Colle le code ou le lien qu'on t'a envoyé.</p><form class="rangee" onSubmit=${x => { x.preventDefault(); entrer(code); }}><input class="code" type="text" aria-label="Code de l'escouade" placeholder="ABCD-2345" autocapitalize="characters" autocomplete="off" spellcheck="false" value=${code} onInput=${x => setCode(x.target.value)} /><${Btn} type="submit">Rejoindre<//></form></section></div>`}<//>`;
  return html`<${Tableau} e=${e} q=${q} moi=${moi} set=${set} />`;
}

function Tableau({ e, q, moi, set }) {
  const s = serveurActif(), ici = liste('s')[0], buts = liste('o'), minutes = liste('t'), taches = liste('f').sort((a, b) => a.fait - b.fait || a.date - b.date), marques = liste('m'), [t, setT] = useState(''), [nom, setNom] = useState(''), [min, setMin] = useState(15);
  const donner = () => { for (const l of e.farm) { const o = buts.find(x => x.id === l.id); mettre(o?.cle || `o:${crypto.randomUUID()}`, { id: l.id, but: (o?.but || 0) + l.but, fait: (o?.fait || 0) + l.fait }); } maj(x => { x.farm = []; }); annoncer("Objectifs passés à l'escouade"); };
  const compte = (n, s) => mettre(`t:${crypto.randomUUID()}`, { nom: n, fin: Date.now() + q.ecart + s * 1000, duree: s });
  return html`<${Page} titre="Escouade" texte=${q.lien === 'direct' ? `${q.gens.length} joueur${q.gens.length > 1 ? 's' : ''} en direct. Tout ce que tu changes ici arrive chez les autres dans la seconde.` : 'Connexion à ton escouade…'} actions=${html`<${Lien} k="p" i="carte" href="#/carte">Ouvrir la carte<//><${Btn} k="n" onClick=${quitter}>Quitter<//>`}>
    ${q.erreur && html`<div class="note att bloc" role="alert"><${Icone} n="alerte" /><span>${q.erreur}</span></div>`}
    <div class="salon"><div class="sesame"><small>Code de l'escouade</small><b class="gros">${joli(moi.code)}</b><${Btn} i="partager" onClick=${() => copier(`${location.origin}/#/escouade/${moi.code}`, 'Invitation copiée : colle-la dans Discord')}>Copier l'invitation<//></div>
      <ul class="gens">${q.gens.map(g => html`<li key=${g.id}><${Pastille} g=${g} /><div class="mil"><b>${g.nom}</b><small>${g.id === q.moi ? 'Toi' : g.k ? 'Regarde la carte' : 'En ligne'}</small></div></li>`)}${q.lien !== 'direct' && html`<li class="doux">Reconnexion…</li>`}</ul></div>
    <div class="outils-equipe">
      <${Bloc} titre="Serveur de l'équipe">${ici ? html`<div class="rangee ecart"><div><b>${ici.nom}</b><div class="petit doux">${[ici.adresse, ici.taille && `${nb(ici.taille)} m`, ici.q && `choisi par ${ici.q}`].filter(Boolean).join(', ')}</div></div>${s?.id !== ici.id ? html`<${Btn} k="p s" onClick=${() => { const { q: _, cle, ...v } = ici; ajouter(v); annoncer('Te voilà sur le serveur de ton équipe'); }}>Passer dessus<//>` : html`<span class="petit bien">C'est aussi le tien</span>`}</div>` : html`<p class="doux">Personne n'a encore choisi le serveur.</p>`}
        ${s && s.id !== ici?.id && html`<${Btn} k="s" i="serveur" onClick=${() => mettre('s:1', partage(s))}>Mettre le mien : ${s.nom.slice(0, 40)}<//>`}${!s && !ici && html`<${Lien} k="s" i="serveur" href="#/serveurs">Choisir un serveur<//>`}
        <p class="petit doux" style="margin-top:12px">${marques.length ? `${marques.length} marqueur${marques.length > 1 ? 's' : ''} partagé${marques.length > 1 ? 's' : ''} sur la carte.` : 'Pose un marqueur sur la carte : toute ton équipe le voit.'} Le bouton Signaler, ou un clic molette, montre un endroit à tout le monde.</p><//>
      <${Plier} titre="Comptes à rebours" n=${minutes.length || null} ouvert=${minutes.length > 0}>${minutes.length ? html`<${Minuteries} liste=${minutes} />` : html`<p class="doux">Un départ de raid, une caisse verrouillée : il sonne chez tout le monde.</p>`}
        <div class="puces" style="margin:12px 0">${D.evenements.flatMap(x => x.minuteries || []).filter((m, i, l) => l.findIndex(n => n.nom === m.nom) === i).slice(0, 4).map(m => html`<button type="button" onClick=${() => compte(m.nom, m.s)}>${m.nom}, ${duree(m.s)}</button>`)}</div>
        <form class="rangee" onSubmit=${x => { x.preventDefault(); compte(nom.trim() || 'Rendez-vous', min * 60); setNom(''); }}><input type="text" maxlength="60" aria-label="Nom du compte à rebours" placeholder="Départ du raid" value=${nom} onInput=${x => setNom(x.target.value)} style="flex:1;min-width:120px" /><input inputmode="numeric" aria-label="Minutes" value=${min} style="width:64px" onChange=${x => setMin(entier(x.target.value, 1, 10080))} /><span class="doux">min</span><${Btn} type="submit" i="temps">Lancer<//></form><//>
      <${Plier} titre="À farmer ensemble" n=${buts.length || null} ouvert=${buts.length > 0}>${e.farm.length > 0 && html`<${Btn} k="s" onClick=${donner}>Donner mes ${e.farm.length} objectifs<//>`}
        <${Chercher} label="Ressource à farmer ensemble" placeholder="Ajouter une ressource" liste=${D.listeObjets} onChoix=${o => buts.some(b => b.id === o) || mettre(`o:${crypto.randomUUID()}`, { id: o, but: 1000, fait: 0 })} />
        <ul class="objectifs">${buts.map(l => html`<li key=${l.cle} class=${l.fait >= l.but ? 'fini' : ''}><${Objet} id=${l.id} t="44" /><div class="mil"><div class="rangee ecart"><b>${nomObjet(l.id)}</b><span class="doux">${l.fait >= l.but ? 'Terminé' : `encore ${nb(l.but - l.fait)}`}</span></div><div class="jauge"><i style=${`width:${Math.min(100, l.fait / l.but * 100)}%`}></i></div>
          <div class="rangee"><form class="rangee" onSubmit=${x => { x.preventDefault(); const c = x.target.elements.n, n = entier(c.value, -1e6); if (n) plus(l.cle, n); c.value = ''; }}><input name="n" inputmode="numeric" aria-label=${`Quantité ramenée : ${nomObjet(l.id)}`} placeholder="Ramené" style="width:90px" /><${Btn} k="s" type="submit">Ajouter<//></form><label class="rangee petit doux">sur <input inputmode="numeric" aria-label=${`Objectif : ${nomObjet(l.id)}`} value=${l.but} style="width:90px" onChange=${x => mettre(l.cle, { ...l, but: entier(x.target.value, 1) })} /></label></div></div><${Btn} k="n s i" i="croix" aria-label=${`Retirer ${nomObjet(l.id)}`} onClick=${() => mettre(l.cle, null)} /></li>`)}</ul><//>
      <${Plier} titre="Qui fait quoi" n=${taches.length || null} ouvert=${taches.length > 0}><ul class="taches">${taches.map(x => html`<li key=${x.cle} class=${x.fait ? 'fini' : ''}><label class="case"><input type="checkbox" checked=${x.fait} onChange=${ev => mettre(x.cle, { ...x, fait: ev.target.checked })} /><span>${x.n}</span></label>${x.qui && x.qui !== moi.nom ? html`<small>${x.qui}</small>` : html`<${Btn} k=${x.qui ? 's on' : 'n s'} aria-pressed=${!!x.qui} onClick=${() => mettre(x.cle, { ...x, qui: x.qui ? '' : moi.nom || 'Joueur' })}>${x.qui ? "Je m'en occupe" : 'Je prends'}<//>`}<${Btn} k="n s i" i="croix" aria-label=${`Retirer ${x.n}`} onClick=${() => mettre(x.cle, null)} /></li>`)}</ul>
        <form class="rangee" onSubmit=${x => { x.preventDefault(); const n = t.trim(); if (n) mettre(`f:${crypto.randomUUID()}`, { n, fait: false, qui: '', date: Date.now() + q.ecart }); setT(''); }}><input type="text" maxlength="160" aria-label="Chose à faire" placeholder="Poser les explosifs, couvrir l'entrée…" value=${t} onInput=${x => setT(x.target.value)} style="flex:1" /><${Btn} type="submit">Ajouter<//></form><//>
      <${Plier} titre="Mon pseudo et ma couleur"><${Identite} v=${moi} set=${set} /><//>
    </div><//>`;
}
