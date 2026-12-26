import { html, render, useEffect, useMemo, useRef, useState, Icone, Objet, Annonces, Btn, annoncer } from './ui.js';
import { charger, chercher, D } from './donnees.js';
import { reprendre, serveurActif, useEtat } from './etat.js';
import { rafraichir } from './serveur.js';
import { surveiller } from './suivi.js';
import { brancher, COULEURS, ecouter, joueur, liste, S, useEscouade } from './escouade.js';
import { son } from './son.js';

// Cinq entrées et rien d'autre : le reste des outils vit dans « Plus », avec une phrase qui dit à quoi il sert.
export const PRINCIPAL = [
  { id: 'carte', nom: 'Carte', ic: 'carte', alias: 'map distance trajet marqueur 3d relief métro où construire itinéraire' }, { id: 'raid', nom: 'Raid', ic: 'raid', alias: 'c4 roquette satchel explosif coût' },
  { id: 'atelier', nom: 'Bases', ic: 'atelier', alias: 'atelier construire base 3d créateur plan build bunker simuler raid fondation' }, { id: 'wiki', nom: 'Objets', ic: 'wiki', alias: 'wiki objets encyclopédie recette' }, { id: 'plus', nom: 'Plus', ic: 'menu' }];
export const OUTILS = [{ id: '', nom: 'Accueil', ic: 'accueil' }, ...PRINCIPAL,
  { id: 'serveurs', nom: 'Mon serveur', ic: 'serveur', dit: 'Son adresse, son wipe et ses réglages.', alias: 'serveurs wipe favoris battlemetrics' }, { id: 'escouade', nom: 'Escouade', ic: 'escouade', dit: 'Toute ton équipe sur la même carte, en direct.', alias: 'équipe amis clan code partager direct coéquipiers signaler' },
  { id: 'checklist', nom: 'Checklist de raid', ic: 'checklist', dit: 'À cocher avant de partir.' }, { id: 'fabrication', nom: 'Fabrication', ic: 'fabrication', dit: 'Ce qu’il faut pour fabriquer un objet.', alias: 'craft temps composants' },
  { id: 'recyclage', nom: 'Recyclage', ic: 'recyclage', dit: 'Ce que le recycleur te rend.', alias: 'recycleur scrap ferraille' }, { id: 'entretien', nom: 'Entretien', ic: 'entretien', dit: 'Quoi mettre dans l’armoire pour que ta base tienne.', alias: 'decay upkeep tc armoire dégradation tool cupboard' },
  { id: 'farm', nom: 'Liste de farm', ic: 'farm', dit: 'Ce qu’il te reste à ramener.', alias: 'soufre sulfur minerai objectif four' }, { id: 'electricite', nom: 'Électricité', ic: 'electricite', dit: 'Combien de panneaux et de batteries poser.', alias: 'batterie panneau solaire tourelle' },
  { id: 'comparer', nom: 'Comparateur', ic: 'comparer', dit: 'Deux armes ou deux armures côte à côte.', alias: 'armes armures dps' }, { id: 'monuments', nom: 'Monuments', ic: 'monuments', dit: 'Les énigmes pas à pas, et le butin.', alias: 'énigme puzzle carte verte bleue rouge' },
  { id: 'evenements', nom: 'Événements', ic: 'evenements', dit: 'Cargo, hélico, caisses : quand et comment.', alias: 'cargo hélico minuterie' }, { id: 'commandes', nom: 'Commandes', ic: 'commandes', dit: 'Les commandes utiles, à coller dans F1.', alias: 'console bind f1' }];
const TOUS = [...OUTILS, { id: 'builds', nom: 'Bases', ic: 'builds' }, { id: 'sources', nom: 'Sources des données', ic: 'sources' }];
const onglet = p => PRINCIPAL.some(o => o.id === p) ? p : p === 'builds' ? 'atelier' : p && p !== 'serveurs' ? 'plus' : '';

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
  const [r, setR] = useState(route()), [vue, setVue] = useState(null), garde = useRef(''), [cherche, setCherche] = useState(false), [erreur, setErreur] = useState(null);
  const s = serveurActif();
  useEffect(() => {
    const f = () => { setR(route()); setCherche(false); };
    const k = e => { if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k' || e.key === '/' && !/INPUT|TEXTAREA|SELECT/.test(document.activeElement.tagName)) { e.preventDefault(); setCherche(true); } };
    addEventListener('hashchange', f); addEventListener('keydown', k);
    return () => { removeEventListener('hashchange', f); removeEventListener('keydown', k); };
  }, []);
  useEffect(() => {
    const p = TOUS.some(o => o.id === r.p) ? r.p : '';
    setErreur(null);
    let vivant = true;
    chargerPage(p).then(m => { if (!vivant) return; setVue({ V: m.default, p: r.p }); document.title = `${p ? TOUS.find(o => o.id === p).nom + ' · ' : ''}VX Roam`; }, () => vivant && setErreur(p));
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
  const ici = onglet(r.p), lien = t => o => html`<a key=${o.id} href=${`#/${o.id}`} aria-current=${ici === o.id ? 'page' : null}><${Icone} n=${o.ic} t=${t} />${o.nom}</a>`;
  return html`<div class="app">
    <header class="haut"><a class="marque" href="#/" aria-label="VX Roam, accueil"><img src=${new URL('./logo.svg', import.meta.url)} alt="" /><span>VX Roam</span></a>
      <nav class="menu" aria-label="Navigation">${PRINCIPAL.map(lien(18))}</nav>
      <${Btn} k="n i" i="recherche" aria-label="Rechercher partout" title="Rechercher (Ctrl K)" onClick=${() => setCherche(true)} />${e.escouade.code && html`<${Presents} />`}
      <a class="puce-serveur" href="#/serveurs"><span class=${`point ${s ? (s.statut === 'online' ? 'on' : s.manuel ? '' : 'off') : ''}`}></span><span>${s ? s.nom : 'Mon serveur'}</span></a></header>
    <main id="contenu" tabindex="-1">${erreur !== null ? html`<div class="page"><div class="vide"><${Icone} n="alerte" t="28" /><b>Cette page n'a pas pu se charger</b><div>Vérifie ta connexion, puis réessaie.</div><${Btn} onClick=${() => location.reload()}>Recharger<//></div></div>` : vue && html`<${vue.V} key=${vue.p} id=${garde.current} />`}</main>
    <nav class="basse" aria-label="Navigation">${PRINCIPAL.map(lien(22))}</nav>
    ${cherche && html`<${Palette} fermer=${() => setCherche(false)} />`}<${Annonces} />
  </div>`;
}

reprendre();
const racine = document.getElementById('app');
charger(OUTILS.filter(o => o.id)).then(() => { racine.textContent = ''; render(html`<${Appli} />`, racine); }, e => { racine.innerHTML = '<div class="demarrage"><div class="vide"><b>Les données n\'ont pas pu se charger</b><div>Vérifie ta connexion, puis recharge la page.</div></div></div>'; console.error(e); });
if ('serviceWorker' in navigator && location.protocol === 'https:') navigator.serviceWorker.register('/sw.js').catch(() => {});
addEventListener('unhandledrejection', e => { if (e.reason?.message) annoncer(e.reason.message, 'ko'); });
