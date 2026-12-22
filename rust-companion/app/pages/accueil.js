import { html, useEffect, useMemo, useState, Icone, Objet, Page, Bloc, Btn, Lien, Case, Vide, annoncer, dans, ilya, jour, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { BLOCS, lireCarteGardee, maj, serveurActif, useEtat } from '../etat.js';
import { versionJeu } from '../serveur.js';
import { wipeForce } from '../calculs.js';
import { OUTILS } from '../app.js';
import { Minuteries } from './evenements.js';
import { FAMILLES } from './carte.js';

const NOMS = { serveur: 'Mon serveur', decouvrir: 'À essayer', outils: 'Outils les plus utilisés', minuteries: 'Minuteries et objectifs', monuments: 'Derniers monuments vus', builds: 'Builds enregistrés', recents: 'Fiches récentes', jeu: 'Dernière mise à jour du jeu' };
const CALCULS = ['raid', 'entretien', 'recyclage', 'fabrication', 'farm', 'electricite', 'comparer', 'carte', 'monuments', 'builds'];

export default function Accueil() {
  const e = useEtat(), [regle, setRegle] = useState(false), { ordre, caches } = e.accueil;
  // Un bloc arrivé après la dernière sauvegarde prend sa place prévue, pas la dernière.
  const l = ordre.filter(b => BLOCS.includes(b)); BLOCS.forEach((b, i) => l.includes(b) || l.splice(i, 0, b));
  const bouger = (i, d) => maj(x => { const o = [...l]; [o[i], o[i + d]] = [o[i + d], o[i]]; x.accueil.ordre = o; });
  const vues = { serveur: Serveur, decouvrir: Decouvrir, outils: Outils, minuteries: Suivi, monuments: MonumentsVus, builds: Builds, recents: Recents, jeu: Jeu };
  return html`<div class="page accueil"><h1 class="cache">Accueil</h1>
    ${regle && html`<div class="boite pile bloc"><div class="rangee ecart"><h2>Ton accueil</h2><${Btn} k="p s" onClick=${() => setRegle(false)}>Terminé<//></div><div class="liste">${l.map((b, i) => html`<div key=${b}><div class="mil"><${Case} v=${!caches.includes(b)} set=${v => maj(x => { x.accueil.caches = v ? caches.filter(y => y !== b) : [...caches, b]; })}>${NOMS[b]}<//></div><${Btn} k="n s i" i="haut" aria-label=${`Monter ${NOMS[b]}`} disabled=${!i} onClick=${() => bouger(i, -1)} /><${Btn} k="n s i" i="bas" aria-label=${`Descendre ${NOMS[b]}`} disabled=${i === l.length - 1} onClick=${() => bouger(i, 1)} /></div>`)}</div></div>`}
    ${l.filter(b => !caches.includes(b)).map(b => html`<${vues[b]} key=${b} e=${e} />`)}
    ${!regle && html`<${Btn} k="n s" i="reglages" onClick=${() => { setRegle(true); scrollTo(0, 0); }}>Personnaliser l'accueil<//>`}</div>`;
}

const image = n => new URL(`../images/${n}.webp`, import.meta.url);
const ESSAIS = [['atelier', 'Dessine ta base', 'Pose fondations, murs et portes en 3D. Le coût et le prix du raid suivent.', '#/atelier'], ['raid', 'Fais-la sauter', 'Le raid le moins cher se joue sous tes yeux, explosif par explosif.', '#/atelier/plan-ruche-2x2?raid'], ['escouade', 'Joue avec ton équipe', 'Un code, et vous voyez tous la même carte en direct.', '#/escouade']];
function Decouvrir() {
  return html`<section class="essais" aria-label="À essayer">${ESSAIS.map(([id, t, x, h]) => html`<a key=${id} href=${h}><img src=${image(id)} width="720" height="420" alt="" loading="lazy" /><b>${t}</b><span>${x}</span></a>`)}</section>`;
}

function Serveur({ e }) {
  const s = serveurActif(), [fond, setFond] = useState(null);
  useEffect(() => { let u; setFond(null); Promise.all(['', ':photo'].map(x => lireCarteGardee((s?.id || 'libre') + x))).then(([c, p]) => { if (c) setFond(u = URL.createObjectURL(p?.date === c.date ? p.image : c.images.nuit)); }); return () => u && URL.revokeObjectURL(u); }, [s?.id]);
  if (!s) return html`<section class="heros grand"><div class="fondu" style=${`background-image:url(${fond || image('ile')})`}></div><h2>Ton île Rust, en vrai relief.</h2><p class="doux" style="max-width:44ch;margin:10px 0 20px">Survole la carte de ton serveur, marche dessus comme en jeu, et trouve le meilleur endroit où construire.</p><div class="actions"><${Lien} k="p" i="serveur" href="#/serveurs">Ajouter mon serveur<//><${Lien} i="carte" href="#/carte">Explorer une île d'exemple<//></div></section>`;
  const n = (e.marqueurs[s.id] || []).length;
  return html`<section class="heros"><div class=${`fondu ${fond ? '' : 'flou'}`} style=${`background-image:url(${fond || image('ile')})`}></div><h2>${s.nom}</h2><dl class="faits">${s.places > 0 && html`<div><dt>Joueurs</dt><dd>${nb(s.joueurs)} / ${nb(s.places)}</dd></div>`}${s.wipe && html`<div><dt>Dernier wipe</dt><dd>${ilya(s.wipe)}</dd></div>`}<div><dt>${s.prochainWipe ? 'Prochain wipe' : 'Wipe mensuel'}</dt><dd>${dans(s.prochainWipe || wipeForce())}</dd></div>${s.taille && html`<div><dt>Carte</dt><dd>${nb(s.taille)} m</dd></div>`}<div><dt>Tes marqueurs</dt><dd>${n}</dd></div></dl><div class="actions"><${Lien} k="p" i="carte" href="#/carte">Ouvrir la carte<//><${Lien} i="serveur" href="#/serveurs">Changer de serveur<//></div></section>`;
}

function Outils({ e }) {
  const l = CALCULS.map(id => OUTILS.find(o => o.id === id)).sort((a, b) => (e.usage[b.id] || 0) - (e.usage[a.id] || 0)).slice(0, 8);
  return html`<${Bloc} titre="Tes outils"><div class="outils">${l.map(o => html`<a key=${o.id} href=${`#/${o.id}`}><${Icone} n=${o.ic} t="22" />${o.nom}</a>`)}</div><//>`;
}
function Suivi({ e }) {
  if (!e.minuteries.length && !e.farm.length) return null;
  const f = e.farm.filter(l => l.fait < l.but);
  return html`<div class="grille2">${e.minuteries.length > 0 && html`<${Bloc} titre="Minuteries"><${Minuteries} /><//>`}${e.farm.length > 0 && html`<${Bloc} titre="À farmer" actions=${html`<a class="souligne petit" href="#/farm">Tout voir</a>`}>${f.length ? html`<ul class="objectifs">${f.slice(0, 4).map(l => html`<li key=${l.id}><${Objet} id=${l.id} t="32" /><div class="mil"><div class="rangee ecart"><span>${nomObjet(l.id)}</span><b>${nb(l.but - l.fait)}</b></div><div class="jauge"><i style=${`width:${l.fait / l.but * 100}%`}></i></div></div></li>`)}</ul>` : html`<p class="doux">Tout est réuni.</p>`}<//>`}</div>`;
}
function MonumentsVus({ e }) {
  const l = e.recents.filter(r => r.type === 'monument').map(r => D.monuments.get(r.id)).filter(Boolean).slice(0, 5);
  return l.length > 0 && html`<${Bloc} titre="Derniers monuments vus"><div class="liste">${l.map(m => html`<a href=${`#/monuments/${m.id}`}><span class="embleme"><${Icone} n=${m.ic || FAMILLES[m.famille]?.[1]} /></span><span class="mil"><b>${m.nom}</b><small>${m.resume || m.en}</small></span><${Icone} n="chevron" t="16" /></a>`)}</div><//>`;
}
function Builds({ e }) {
  const l = e.favoris.builds.map(id => D.builds.find(b => b.id === id)).filter(Boolean);
  return l.length > 0 && html`<${Bloc} titre="Builds enregistrés"><div class="liste">${l.map(b => html`<a href=${`#/builds/${b.id}`}><span class="embleme"><${Icone} n="builds" /></span><span class="mil"><b>${b.nom}</b><small>${b.resume}</small></span><${Icone} n="chevron" t="16" /></a>`)}</div><//>`;
}
function Recents({ e }) {
  const l = e.recents.filter(r => r.type === 'objet' && D.objets.has(r.id)).slice(0, 12);
  return l.length > 0 && html`<${Bloc} titre="Fiches récentes"><ul class="etagere petite">${l.map(r => html`<li><a href=${`#/wiki/${r.id}`}><${Objet} id=${r.id} t="48" /><span>${nomObjet(r.id)}</span></a></li>`)}</ul><//>`;
}
function Jeu() {
  const [v, setV] = useState(null);
  useEffect(() => { versionJeu().then(setV, () => {}); }, []);
  if (!v?.titre) return null;
  const neuf = v.date > D.version.date;
  return html`<${Bloc} titre="Dernière mise à jour du jeu"><a class=${`note ${neuf ? 'att' : ''}`} href=${v.url} target="_blank" rel="noopener"><${Icone} n=${neuf ? 'alerte' : 'info'} /><span><b>${v.titre}</b>, ${jour(v.date)}. ${neuf ? `Plus récente que nos données (${jour(D.version.date)}) : certains chiffres ont pu changer.` : 'Nos données en tiennent compte.'}</span></a><//>`;
}
