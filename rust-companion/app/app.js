import { html, render, useEffect, useMemo, useRef, useState, Icone, Objet, Annonces, Btn, annoncer } from './ui.js';
import { charger, chercher, D } from './donnees.js';
import { reprendre, serveurActif, useEtat, vu } from './etat.js';
import { rafraichir } from './serveur.js';
import { surveiller } from './suivi.js';
import { brancher, COULEURS, ecouter, joueur, liste, S, useEscouade } from './escouade.js';
import { son } from './son.js';

export const MENU = [
  ['Jouer', [{ id: '', nom: 'Accueil', ic: 'accueil' }, { id: 'carte', nom: 'Carte', ic: 'carte', alias: 'map distance trajet marqueur 3d relief métro où construire itinéraire' }, { id: 'atelier', nom: 'Atelier', ic: 'atelier', alias: 'construire base 3d créateur plan simuler raid fondation' }, { id: 'escouade', nom: 'Escouade', ic: 'escouade', alias: 'équipe amis clan code partager direct coéquipiers signaler' }, { id: 'serveurs', nom: 'Serveurs', ic: 'serveur', alias: 'wipe favoris battlemetrics' }]],
  ['Calculer', [
    { id: 'raid', nom: 'Raid', ic: 'raid', alias: 'c4 roquette satchel explosif coût' }, { id: 'fabrication', nom: 'Fabrication', ic: 'fabrication', alias: 'craft temps composants' },
    { id: 'recyclage', nom: 'Recyclage', ic: 'recyclage', alias: 'recycleur scrap ferraille' }, { id: 'entretien', nom: 'Entretien et decay', ic: 'entretien', alias: 'upkeep tc armoire dégradation tool cupboard' },
    { id: 'farm', nom: 'Farm et soufre', ic: 'farm', alias: 'sulfur minerai objectif four' }, { id: 'electricite', nom: 'Électricité', ic: 'electricite', alias: 'batterie panneau solaire tourelle' },
    { id: 'comparer', nom: 'Comparateur', ic: 'comparer', alias: 'armes armures dps' }]],
  ['Apprendre', [
    { id: 'builds', nom: 'Builds', ic: 'builds', alias: 'base bunker plan' }, { id: 'wiki', nom: 'Wiki', ic: 'wiki', alias: 'objets encyclopédie' }, { id: 'monuments', nom: 'Monuments', ic: 'monuments', alias: 'énigme puzzle carte verte bleue rouge' },
    { id: 'evenements', nom: 'Événements', ic: 'evenements', alias: 'cargo hélico minuterie' }, { id: 'commandes', nom: 'Commandes', ic: 'commandes', alias: 'console bind f1' }]],
  ['Préparer', [{ id: 'checklist', nom: 'Checklist de raid', ic: 'checklist' }]],
];
export const OUTILS = MENU.flatMap(m => m[1]);
const TOUS = [...OUTILS, { id: 'sources', nom: 'Sources des données', ic: 'sources' }];

const route = () => { const [p = '', ...r] = decodeURIComponent(location.hash.replace(/^#\/?/, '').split('?')[0]).split('/'); return { p, id: r.join('/') }; };
const modules = {};
const chargerPage = p => modules[p] ??= import(`./pages/${p || 'accueil'}.js`).catch(e => { delete modules[p]; throw e; });

function Palette({ fermer }) {
  const [q, setQ] = useState(''), [i, setI] = useState(0), d = useRef();
  const r = useMemo(() => q.trim() ? chercher(q, D.index).slice(0, 30) : D.index.filter(x => x.type === 'Page'), [q]);
  useEffect(() => { d.current.showModal(); }, []);
  useEffect(() => { d.current.querySelector('[aria-selected=true]')?.scrollIntoView({ block: 'nearest' }); }, [i]);
  const touche = e => {
    if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); setI((i + (e.key === 'ArrowDown' ? 1 : r.length - 1)) % Math.max(1, r.length)); }
    else if (e.key === 'Enter' && r[i]) { location.hash = r[i].lien.slice(1); fermer(); }
  };
  return html`<dialog class="palette" ref=${d} onClose=${fermer} onClick=${e => e.target === d.current && fermer()} aria-label="Recherche">
    <input type="text" role="combobox" aria-expanded="true" aria-label="Rechercher partout" placeholder="Une arme, un monument, un outil…" autofocus value=${q} onInput=${e => { setQ(e.target.value); setI(0); }} onKeyDown=${touche} />
    <ul role="listbox">${r.map((x, k) => html`<li role="option" key=${x.type + x.id} aria-selected=${k === i} onPointerMove=${() => k !== i && setI(k)}><a href=${x.lien} tabindex="-1" onClick=${fermer}><span class="cadre">${x.objet ? html`<${Objet} id=${x.id} t="32" />` : html`<${Icone} n=${x.ic} />`}</span>${x.nom}<small>${x.type}</small></a></li>`)}${!r.length && html`<li class="doux" style="padding:14px">Aucun résultat pour « ${q} »</li>`}</ul></dialog>`;
}

// Qui est là, en direct, sur toutes les pages.
function Presents() {
  const { gens, lien } = useEscouade();
  return html`<a class=${`presents ${lien}`} href="#/escouade" aria-label=${lien === 'direct' ? `Escouade : ${gens.map(g => g.nom).join(', ')}` : 'Escouade, connexion en cours'}>${gens.slice(0, 4).map(g => html`<span key=${g.id} style=${`--c:${COULEURS[g.c]}`}>${[...g.nom][0]?.toUpperCase()}</span>`)}${gens.length > 4 && html`<b>+${gens.length - 4}</b>`}${lien !== 'direct' && html`<i></i>`}</a>`;
}

function Appli() {
  const e = useEtat(); useEscouade();
  const [r, setR] = useState(route()), [vue, setVue] = useState(null), garde = useRef(''), [menu, setMenu] = useState(false), [cherche, setCherche] = useState(false), [erreur, setErreur] = useState(null);
  const s = serveurActif();
  useEffect(() => {
    const f = () => { setR(route()); setMenu(false); setCherche(false); };
    const k = e => { if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k' || e.key === '/' && !/INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName)) { e.preventDefault(); setCherche(true); } else if (e.key === 'Escape') setMenu(false); };
    addEventListener('hashchange', f); addEventListener('keydown', k);
    return () => { removeEventListener('hashchange', f); removeEventListener('keydown', k); };
  }, []);
  useEffect(() => {
    const p = TOUS.some(o => o.id === r.p) ? r.p : '';
    setErreur(null);
    let vivant = true;
    chargerPage(p).then(m => { if (!vivant) return; setVue({ V: m.default, p: r.p }); document.title = `${p ? TOUS.find(o => o.id === p).nom + ' · ' : ''}VX Roam`; if (p && p !== 'sources') vu('outil', p); }, () => vivant && setErreur(p));
    return () => { vivant = false; };
  }, [r.p]);
  useEffect(() => { scrollTo(0, 0); }, [r.p, r.id]);
  // Le serveur choisi est relu à l'ouverture puis chaque minute, seulement quand l'appli est visible.
  useEffect(() => {
    if (!s || s.manuel) return;
    const f = () => document.hidden || rafraichir(s.id).catch(() => {});
    f(); const t = setInterval(f, 60000);
    return () => clearInterval(t);
  }, [s?.id]);
  useEffect(() => { surveiller(); const f = () => document.hidden || surveiller(); document.addEventListener('visibilitychange', f); return () => document.removeEventListener('visibilitychange', f); }, [[...e.minuteries, ...liste('t')].map(m => m.fin).join()]);
  useEffect(() => { brancher(); return ecouter(m => { if (m.t !== 'ping' || m.q === S.moi) return; son.signal(); annoncer(`${joueur(m.q).nom} signale ${m.n ? `la case ${m.n}` : 'un endroit'} sur la carte`); }); }, []);
  // La page affichée garde son adresse tant que la suivante n'est pas chargée.
  if (vue?.p === r.p) garde.current = r.id;
  const lien = o => html`<a class="nav" key=${o.id} href=${`#/${o.id}`} aria-current=${r.p === o.id ? 'page' : null}><${Icone} n=${o.ic} />${o.nom}</a>`;
  return html`<div class="app">
    ${menu && html`<div class="voile" onClick=${() => setMenu(false)}></div>`}
    <nav class=${`cote ${menu ? 'ouvert' : ''}`} aria-label="Navigation"><a class="marque" href="#/"><img src=${new URL('./logo.svg', import.meta.url)} alt="" />VX Roam</a>
      ${MENU.map(([g, l]) => html`<h2>${g}</h2>${l.map(lien)}`)}<div style="flex:1;min-height:14px"></div>${lien(TOUS.at(-1))}</nav>
    <div class="corps">
      <header class="haut"><button type="button" class="ouvrir-recherche" onClick=${() => setCherche(true)}><${Icone} n="recherche" t="18" /><span>Rechercher</span><kbd>Ctrl K</kbd></button>${e.escouade.code && html`<${Presents} />`}
        <a class="puce-serveur" href="#/serveurs"><span class=${`point ${s ? (s.statut === 'online' ? 'on' : s.manuel ? '' : 'off') : ''}`}></span><span>${s ? s.nom : 'Choisir un serveur'}</span></a></header>
      <main id="contenu" tabindex="-1">${erreur !== null ? html`<div class="page"><div class="vide"><${Icone} n="alerte" t="28" /><b>Cette page n'a pas pu se charger</b><div>Vérifie ta connexion, puis réessaie.</div><${Btn} onClick=${() => location.reload()}>Recharger<//></div></div>` : vue && html`<${vue.V} key=${vue.p} id=${garde.current} />`}</main>
    </div>
    <nav class="basse" aria-label="Raccourcis">${['', 'carte', 'escouade', 'wiki'].map(id => OUTILS.find(o => o.id === id)).map(o => html`<a href=${`#/${o.id}`} aria-current=${r.p === o.id ? 'page' : null}><${Icone} n=${o.ic} t="22" />${o.nom}</a>`)}<button type="button" onClick=${() => setMenu(true)}><${Icone} n="menu" t="22" />Menu</button></nav>
    ${cherche && html`<${Palette} fermer=${() => setCherche(false)} />`}<${Annonces} />
  </div>`;
}

reprendre();
const racine = document.getElementById('app');
charger(OUTILS.filter(o => o.id)).then(() => { racine.textContent = ''; render(html`<${Appli} />`, racine); }, e => { racine.innerHTML = '<div class="demarrage"><div class="vide"><b>Les données n\'ont pas pu se charger</b><div>Vérifie ta connexion, puis recharge la page.</div></div></div>'; console.error(e); });
if ('serviceWorker' in navigator && location.protocol === 'https:') navigator.serviceWorker.register('/sw.js').catch(() => {});
addEventListener('unhandledrejection', e => { if (e.reason?.message) annoncer(e.reason.message, 'ko'); });
