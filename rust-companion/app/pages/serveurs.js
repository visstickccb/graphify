import { html, useState, Icone, Page, Bloc, Btn, Lien, Tag, Champ, Case, Vide, annoncer, copier, dans, entier, ilya, jour, nb } from '../ui.js';
import { D } from '../donnees.js';
import { maj, oublierCarte, serveurActif, useEtat } from '../etat.js';
import { ajouter, retirer, trouver } from '../serveur.js';

const TAUX = [['recolte', 'Récolte', 'Ressources données par les rochers et les arbres'], ['fabrication', 'Vitesse de fabrication', '2 = deux fois plus vite'], ['entretien', 'Entretien', '0,5 = armoire deux fois moins gourmande'], ['decay', 'Decay', '0 = la base ne tombe jamais']];
const nombre = v => { const n = Number(String(v).replace(',', '.')); return Number.isFinite(n) && n >= 0 && n <= 1000 ? n : null; };

export default function Serveurs() {
  const e = useEtat(), s = serveurActif(), [q, setQ] = useState(''), [r, setR] = useState(null), [attente, setAttente] = useState(false), [erreur, setErreur] = useState(''), [manuel, setManuel] = useState(false);
  const chercher = async ev => {
    ev.preventDefault();
    if (!q.trim()) return;
    setAttente(true); setErreur(''); setR(null);
    try { const l = await trouver(q.trim()); if (l.length === 1) { ajouter(l[0]); setQ(''); annoncer(`${l[0].nom} ajouté`); } else setR(l); } catch (x) { setErreur(x.message); } finally { setAttente(false); }
  };
  return html`<${Page} titre="Serveurs" texte="Entre l'adresse ou le nom de ton serveur. Il devient ton environnement : carte, taux et marqueurs." source="serveurs">
    <form class="ajout" onSubmit=${chercher}><div class="chercher"><${Icone} n="recherche" t="20" /><input type="search" aria-label="Adresse ou nom du serveur" placeholder="51.77.12.34:28015, ou un nom" value=${q} onInput=${x => setQ(x.target.value)} /></div><${Btn} k="p" type="submit" disabled=${attente}>${attente ? 'Recherche…' : 'Trouver'}<//></form>
    ${erreur && html`<div class="note att bloc" role="alert"><${Icone} n="alerte" /><span>${erreur} Tu peux aussi <button type="button" class="souligne" onClick=${() => setManuel(true)}>l'ajouter à la main</button>.</span></div>`}
    ${r && html`<${Bloc} titre=${r.length ? 'Lequel ?' : 'Aucun serveur trouvé'}>${r.length ? html`<div class="liste">${r.map(x => html`<button type="button" key=${x.id} onClick=${() => { ajouter(x); setR(null); setQ(''); }}><span class=${`point ${x.statut === 'online' ? 'on' : 'off'}`}></span><span class="mil"><b>${x.nom}</b><small>${x.adresse}${x.taille ? `, carte ${nb(x.taille)} m` : ''}</small></span><span>${nb(x.joueurs)} / ${nb(x.places)}</span></button>`)}</div>` : html`<p class="doux">Vérifie l'orthographe, ou <button type="button" class="souligne" onClick=${() => setManuel(true)}>ajoute-le à la main</button>.</p>`}<//>`}
    ${manuel && html`<${Manuel} q=${q.trim()} fermer=${() => setManuel(false)} />`}
    ${e.serveurs.length ? html`<div class="deux"><div><${Bloc} titre="Mes serveurs" actions=${!manuel && html`<${Btn} k="n s" i="plus" onClick=${() => setManuel(true)}>À la main<//>`}><div class="liste">${e.serveurs.map(x => html`<button type="button" key=${x.id} aria-pressed=${x.id === e.actif} class=${x.id === e.actif ? 'actif' : ''} onClick=${() => maj(y => { y.actif = x.id; })}><span class=${`point ${x.manuel ? '' : x.statut === 'online' ? 'on' : 'off'}`}></span><span class="mil"><b>${x.nom}</b><small>${x.adresse || 'Ajouté à la main'}</small></span>${x.id === e.actif ? html`<${Tag} k="vif">Actif<//>` : x.places ? html`<span class="doux">${nb(x.joueurs)} / ${nb(x.places)}</span>` : ''}</button>`)}</div><//></div>
      ${s && html`<div class="colle"><${Detail} key=${s.id} s=${s} /></div>`}</div>` : !manuel && !r && html`<${Vide} i="serveur" titre="Aucun serveur pour l'instant">Son adresse ressemble à <b>51.77.12.34:28015</b>. Elle est sur le site ou le Discord du serveur, souvent après « client.connect ».<//>`}<//>`;
}

function Detail({ s }) {
  const [sur, setSur] = useState(false), t = { recolte: 1, fabrication: 1, entretien: 1, decay: 1, ...s.taux };
  const regler = (k, v) => { const n = nombre(v); if (n == null) return annoncer('Entre un nombre, par exemple 1,5', 'ko'); maj(e => { const x = e.serveurs.find(y => y.id === s.id); x.tauxPerso = { ...x.tauxPerso, [k]: n }; x.taux = { ...x.taux, [k]: n }; }); };
  const carte = (k, v, min, max) => maj(e => { e.serveurs.find(y => y.id === s.id)[k] = v.trim() ? entier(v, min, max) : null; });
  const faits = [['Joueurs', s.places && `${nb(s.joueurs)} / ${nb(s.places)}${s.file ? `, ${nb(s.file)} en file` : ''}`], ['Carte', s.taille && `${s.typeCarte || 'Procedural Map'}, ${nb(s.taille)} m`], ['Graine', s.graine], ['Dernier wipe', s.wipe && `${jour(s.wipe)}, ${ilya(s.wipe)}`], ['Prochain wipe', s.prochainWipe && `${jour(s.prochainWipe)}, ${dans(s.prochainWipe)}`], ['Équipe', s.groupe && `${s.groupe} joueurs au maximum`], ['Mode', s.mode]].filter(x => x[1]);
  return html`<div class="boite pile"><div class="rangee ecart"><h2>${s.nom}</h2>${!s.manuel && html`<${Tag} k=${s.statut === 'online' ? 'vif' : 'mal'}>${s.statut === 'online' ? 'En ligne' : 'Hors ligne'}<//>`}</div>
    ${faits.length > 0 && html`<table class="tab"><tbody>${faits.map(([k, v]) => html`<tr><td class="doux">${k}</td><td class="d"><b>${v}</b></td></tr>`)}</tbody></table>`}
    <div class="actions"><${Lien} k="p" i="carte" href="#/carte">Voir la carte<//>${s.adresse && html`<${Btn} i="copier" onClick=${() => copier(`client.connect ${s.adresse}`, 'Commande copiée : colle-la dans la console (F1)')}>Se connecter<//>`}</div>
    ${!s.carte && html`<hr /><h3>Sa carte</h3><p class="petit doux">En jeu, ouvre la console (F1) et tape server.worldsize, puis server.seed.</p><div class="taux"><${Champ} label="Taille"><input inputmode="numeric" value=${s.taille || ''} placeholder="4500" onChange=${x => carte('taille', x.target.value, 1000, 6000)} /><//><${Champ} label="Graine"><input inputmode="numeric" value=${s.graine ?? ''} onChange=${x => carte('graine', x.target.value, 0, 2147483647)} /><//></div>`}
    <hr /><h3>Taux du serveur</h3><p class="petit doux">Tous les calculs en tiennent compte. ${Object.keys(s.tauxPerso || {}).length ? 'Tes valeurs passent avant celles du serveur.' : s.taux && Object.keys(s.taux).length ? 'Annoncés par le serveur.' : 'Ce serveur ne les annonce pas : complète-les si tu les connais.'}</p>
    <div class="taux">${TAUX.map(([k, nom, aide]) => html`<label key=${k} title=${aide}><span>${nom}</span><span class="rangee">×<input inputmode="decimal" value=${String(t[k]).replace('.', ',')} onChange=${x => regler(k, x.target.value)} /></span></label>`)}</div>
    ${s.description && html`<details><summary>Description du serveur</summary><p class="doux descr">${s.description}</p></details>`}
    <hr />${sur ? html`<div class="rangee"><span>Ses marqueurs seront effacés aussi.</span><${Btn} k="danger s" onClick=${() => { retirer(s.id); oublierCarte(s.id); maj(e => { delete e.marqueurs[s.id]; }); }}>Retirer<//><${Btn} k="n s" onClick=${() => setSur(false)}>Garder<//></div>` : html`<${Btn} k="n s" i="corbeille" onClick=${() => setSur(true)}>Retirer ce serveur<//>`}</div>`;
}

// On reprend ce que le joueur vient de taper : une adresse, sinon un nom.
function Manuel({ q, fermer }) {
  const adresse = /^[\w.-]+:\d+$/.test(q), [v, setV] = useState({ nom: adresse ? '' : q, adresse: adresse ? q : '', taille: '', graine: '' }), ch = k => x => setV({ ...v, [k]: x.target.value });
  const valider = ev => {
    ev.preventDefault();
    if (!v.nom.trim()) return annoncer('Donne un nom à ce serveur', 'ko');
    ajouter({ id: 'manuel-' + crypto.randomUUID(), manuel: true, nom: v.nom.trim().slice(0, 100), adresse: v.adresse.trim().slice(0, 80), taille: v.taille ? entier(v.taille, 1000, 6000) : null, graine: v.graine ? entier(v.graine, 0, 2147483647) : null, taux: {} });
    fermer();
  };
  return html`<form class="boite pile bloc" onSubmit=${valider}><h2>Ajouter à la main</h2><p class="doux">Utile pour un serveur privé. La taille et la graine se lisent en jeu : F1, puis la commande server.worldsize et server.seed.</p>
    <div class="grille4"><${Champ} label="Nom"><input type="text" value=${v.nom} onInput=${ch('nom')} autofocus /><//><${Champ} label="Adresse (facultatif)"><input type="text" value=${v.adresse} placeholder="ip:port" onInput=${ch('adresse')} /><//><${Champ} label="Taille de la carte"><input inputmode="numeric" value=${v.taille} placeholder="4500" onInput=${ch('taille')} /><//><${Champ} label="Graine"><input inputmode="numeric" value=${v.graine} onInput=${ch('graine')} /><//></div>
    <div class="rangee"><${Btn} k="p" type="submit">Ajouter<//><${Btn} k="n" onClick=${fermer}>Annuler<//></div></form>`;
}
