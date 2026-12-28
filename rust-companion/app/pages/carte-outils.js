// Panneaux d'analyse de la carte : où construire, itinéraire, ce qu'on voit d'un point.
import { html, useMemo, useRef, useState, Icone, Btn, Case, Champ, Chercher, Choix, Lien, Plier, duree, nb } from '../ui.js';
import { D } from '../donnees.js';
import { grille } from '../calculs.js';
import { assise, emprise } from '../construire.js';
import { useEtat } from '../etat.js';
import { BIOMES, champDeVision, N, STYLES } from '../terrain.js';

const peindre = fn => new Promise(ok => { const t = document.createElement('canvas'), g = t.getContext('2d'), im = new ImageData(N, N); t.width = t.height = N; for (let k = 0; k < N * N; k++) { const c = fn(k); if (c) im.data.set(c, ((N - 1 - (k / N | 0)) * N + k % N) * 4); } g.putImageData(im, 0, 0);
  // Agrandi et adouci : de près, on ne voit pas les cases du calcul.
  const d = document.createElement('canvas'), f = d.getContext('2d'); d.width = d.height = N * 2; f.imageSmoothingQuality = 'high'; f.filter = 'blur(1.6px)'; f.drawImage(t, 0, 0, N * 2, N * 2); d.toBlob(ok); });
export function imageChaleur(note) {
  const v = note.filter(x => x >= 0).sort(), bas = v[v.length * .55 | 0] ?? 0, haut = v[v.length - 1] ?? 1;
  return peindre(k => note[k] > bas ? [185, 243, 74, 215 * ((note[k] - bas) / (haut - bas || 1)) ** 1.3] : note[k] < 0 ? [6, 9, 7, 90] : null);
}
export const imageVision = vu => peindre(k => vu[k] === 2 ? [185, 243, 74, 130] : vu[k] ? [6, 9, 7, 165] : null);

const TAILLES = [[6, '2 × 2'], [12, '4 × 4'], [24, '8 × 8']];
export const HAUTEURS = [[1.6, 'Au sol'], [6, '2 étages'], [12, '4 étages'], [21, '7 étages']];
const Entete = ({ titre, sous, fermer }) => html`<header><div><h2>${titre}</h2>${sous && html`<small>${sous}</small>`}</div><button type="button" class="fav" aria-label="Fermer" onClick=${fermer}><${Icone} n="croix" /></button></header>`;
const metres = d => Number.isFinite(d) ? `${nb(d < 100 ? Math.round(d / 5) * 5 : Math.round(d / 10) * 10)} m` : 'Aucune';
const vuDe = v => v === 0 ? 'invisible' : v < .12 ? 'presque invisible' : v < .35 ? 'peu visible' : v < .6 ? 'visible' : 'très visible';

export const Raisons = ({ o, court }) => {
  const r = [`Sol plat à ${nb(o.dh, 1)} m près`, o.routesPres ? `${vuDe(o.visible)} des routes` : 'aucune route à moins de 400 m', o.foret > .5 && 'en pleine forêt'].filter(Boolean);
  return html`<span>${(court ? r.slice(0, 2) : r).join(', ')}</span>`;
};

export function PanneauOu({ ou, setOu, spots, choisi, choisir, taille, fermer }) {
  const m = (k, v) => setOu({ ...ou, [k]: v });
  return html`<aside class="volet gauche"><${Entete} titre="Où construire" sous="Calculé sur le relief de ta carte" fermer=${fermer} />
    <h3>Ta façon de jouer</h3><div class="puces">${Object.entries(STYLES).map(([k, s]) => html`<button type="button" key=${k} aria-pressed=${ou.style === k} onClick=${() => m('style', k)}>${s.nom}</button>`)}</div><p class="petit doux">${STYLES[ou.style].aide}.</p>
    <${Plier} titre="Taille de la base et biome"><div class="duo"><${Champ} label="Fondations"><select onChange=${e => m('cote', +e.target.value)}>${TAILLES.map(([k, t]) => html`<option value=${k} selected=${ou.cote === k}>${t}</option>`)}</select><//><${Champ} label="Biome"><select onChange=${e => m('biome', e.target.value === '' ? null : +e.target.value)}>${[['', 'Tous'], ...BIOMES.map((b, i) => [i, b])].map(([k, t]) => html`<option value=${k} selected=${(ou.biome ?? '') === k}>${t}</option>`)}</select><//></div><//>
    <h3>${spots ? spots.lieux.length ? 'Les meilleurs endroits' : 'Aucun endroit' : 'Calcul en cours…'}</h3>
    ${spots && (spots.lieux.length ? html`<ol class="spots">${spots.lieux.map((o, i) => html`<li key=${i}><button type="button" aria-pressed=${choisi === i} onClick=${() => choisir(i)}><i>${i + 1}</i><div><b>${grille(o.x, o.z, taille)}<small>${BIOMES[o.biome]}</small></b><${Raisons} o=${o} court /></div></button></li>`)}</ol>` : html`<p class="petit doux">Rien d'assez plat avec ces choix. Prends une base plus petite ou un autre biome.</p>`)}
    <p class="petit doux">Le jeu refuse de construire sur les routes et trop près de certains monuments : vérifie sur place avant de farmer.</p></aside>`;
}

export function PanneauTrajet({ tr, setTr, itin, liste, taille, suivre, suit, survol, fermer }) {
  const m = v => setTr({ ...tr, ...v }), nom = p => p && (p.nom || 'Point sur la carte');
  const ligne = (k, titre) => html`<div class="etape"><span>${titre}</span>${tr[k] ? html`<b>${nom(tr[k])}<small>${grille(tr[k].x, tr[k].z, taille)}</small></b><button type="button" class="fav" aria-label=${`Changer : ${titre}`} onClick=${() => m({ [k]: null })}><${Icone} n="croix" t="18" /></button>` : html`<${Chercher} label=${titre} placeholder=${k === 'a' || tr.a ? 'Clique la carte ou cherche' : 'Choisis un lieu'} liste=${liste} onChoix=${id => { const o = liste.find(x => x.id === id); m({ [k]: { x: o.x, z: o.z, nom: o.nom } }); }} image=${() => html`<${Icone} n="cible" t="18" />`} />`}</div>`;
  return html`<aside class="volet gauche"><${Entete} titre="Itinéraire" sous="Évite l'eau et les pentes trop raides" fermer=${fermer} />
    <div class="etapes">${ligne('a', 'Départ')}${ligne('b', 'Arrivée')}${tr.a && tr.b && html`<${Btn} k="n s" i="inverser" onClick=${() => m({ a: tr.b, b: tr.a })}>Inverser<//>`}</div>
    <${Plier} titre="Routes et monuments"><${Choix} label="Les routes" v=${tr.routes} set=${v => m({ routes: v, vehicule: v === 'suivre' && tr.vehicule })} options=${[['libre', 'Peu importe'], ['suivre', 'Suivre'], ['eviter', 'Éviter']]} />
    <${Case} v=${tr.monuments} set=${v => m({ monuments: v })}>Contourner les monuments<//>${tr.routes === 'suivre' && html`<${Case} v=${tr.vehicule} set=${v => m({ vehicule: v })}>En véhicule, sans traverser l'eau<//>`}<//>
    ${itin === null && html`<p class="att petit">Aucun passage à pied entre ces deux points : il faut un bateau ou un minicoptère.</p>`}
    ${itin && html`<b class="gros">${nb(itin.longueur)}<small>m</small></b><${Profil} pts=${itin.trajet} survol=${survol} />${suivre && html`<${Btn} k="p" i=${suit ? 'arret' : 'lecture'} onClick=${suivre}>${suit ? 'Arrêter le survol' : 'Survoler le trajet'}<//>`}
      <ul class="resume">${D.jeu.vitesses.filter(v => v.id !== 'mini' && (!tr.vehicule || v.id !== 'marche')).map(v => html`<li key=${v.id}><span>${v.nom}</span><b>${duree(itin.longueur / v.ms)}</b></li>`)}<li><span>Montée totale</span><b>${nb(itin.montee)} m</b></li>${itin.nage > 20 && html`<li><span>À la nage</span><b class="att">${nb(itin.nage)} m</b></li>`}<li><span>Sur une route</span><b>${nb(itin.route / itin.longueur * 100)} %</b></li></ul>`}</aside>`;
}

// Altitude le long du trajet. Survoler le graphique montre l'endroit sur la carte.
function Profil({ pts, survol }) {
  const [i, setI] = useState(null), boite = useRef(), bout = pts.at(-1)[3];
  const { ligne, bas, haut, y } = useMemo(() => { const v = pts.map(p => p[1]), bas = Math.min(...v), haut = Math.max(bas + 20, ...v), y = a => 58 - (a - bas) / (haut - bas) * 52; return { bas, haut, y, ligne: pts.map(p => `${(p[3] / bout * 260).toFixed(1)} ${y(p[1]).toFixed(1)}`).join('L') }; }, [pts]);
  const viser = x => { const r = boite.current.getBoundingClientRect(), d = Math.min(1, Math.max(0, (x - r.left) / r.width)) * bout; let k = pts.findIndex(p => p[3] >= d); if (k < 0) k = pts.length - 1; setI(k); survol(pts[k]); }, fin = () => { setI(null); survol(null); };
  const touche = e => { const p = { ArrowRight: 6, ArrowLeft: -6 }[e.key]; if (!p) return; e.preventDefault(); const k = Math.min(pts.length - 1, Math.max(0, (i ?? 0) + p)); setI(k); survol(pts[k]); };
  return html`<figure class="profil"><figcaption>${i === null ? html`<span>Altitude</span><span>${nb(bas)} à ${nb(Math.max(...pts.map(p => p[1])))} m</span>` : html`<b>${nb(pts[i][1])} m</b><span>à ${nb(pts[i][3])} m du départ</span>`}</figcaption>
    <div ref=${boite} tabindex="0" role="img" aria-label=${`Altitude du trajet, de ${nb(bas)} à ${nb(haut)} mètres`} onPointerMove=${e => viser(e.clientX)} onPointerDown=${e => viser(e.clientX)} onPointerLeave=${fin} onKeyDown=${touche} onBlur=${fin}><svg viewBox="0 0 260 60" preserveAspectRatio="none"><path class="aire" d=${`M0 60L${ligne}L260 60Z`} /><path class="trace" d=${`M${ligne}`} vector-effect="non-scaling-stroke" /></svg>${i !== null && html`<i style=${`left:${pts[i][3] / bout * 100}%;top:${y(pts[i][1]) / 60 * 100}%`}></i>`}</div></figure>`;
}

// Qui voit ce point, et que voit-on de là ? Les deux se répondent : si tu le vois, il te voit.
export function Vision({ T, x, z, vis, setVis }) {
  const ici = vis && vis.x === x && vis.z === z ? vis : null;
  return html`<${Plier} k="vision" titre="Que voit-on d'ici ?"><div class="puces">${HAUTEURS.map(([h, t]) => html`<button type="button" key=${h} aria-pressed=${ici?.h === h} onClick=${() => setVis(ici?.h === h ? null : { x, z, h, ...champDeVision(T, x, z, h, 500) })}>${t}</button>`)}</div>
    ${ici && html`<p class="petit">En vert, ce que tu vois à 500 m à la ronde : <b>${nb(ici.part * 100)} %</b> du terrain.${ici.routes !== null && html` Et <b>${nb(ici.routes * 100)} %</b> des routes proches te voient.`}</p><p class="petit doux">Relief seulement : arbres, rochers et bâtiments cachent encore plus.</p>`}<//>`;
}

export function FichePoint({ T, p, taille, base, vis, setVis, actions, fermer }) {
  const y = T.alt(p.x, p.z), eau = T.profondeur(p.x, p.z), s = T.pente(p.x, p.z) * 100, k = T.cle(p.x, p.z), d = T.d();
  return html`<aside class="volet droite"><${Entete} titre=${`Case ${grille(p.x, p.z, taille) || 'hors carte'}`} sous=${`${BIOMES[T.biome(p.x, p.z)]}, ${eau > .3 ? `sous ${nb(eau, 1)} m d'eau` : `${nb(y)} m d'altitude`}`} fermer=${fermer} />
    <ul class="resume">${eau <= .3 && html`<li><span>Pente</span><b>${nb(s)} %${s > 60 ? ', très raide' : s > 25 ? ', raide' : s < 6 ? ', plat' : ''}</b></li>`}<li><span>Route la plus proche</span><b>${metres(d.route[k])}</b></li><li><span>Eau douce</span><b>${metres(d.douce[k])}</b></li>${base && html`<li><span>${base.b.n || 'Ta base'}</span><b>${metres(base.d)}</b></li>`}</ul>
    ${actions}<${Vision} T=${T} x=${p.x} z=${p.z} vis=${vis} setVis=${setVis} /></aside>`;
}

export function FicheSpot({ T, o, rang, taille, vis, setVis, actions, fermer }) {
  const li = (t, x) => x && html`<li><span>${t}</span><b>${x.nom}, ${metres(x.d)}</b></li>`;
  return html`<aside class="volet droite"><${Entete} titre=${`Endroit ${rang}, case ${grille(o.x, o.z, taille)}`} sous=${`${BIOMES[o.biome]}, ${nb(o.alt)} m d'altitude`} fermer=${fermer} />
    <p><b>${o.note} sur 100.</b> <${Raisons} o=${o} />.</p>
    ${actions}<${Vision} T=${T} x=${o.x} z=${o.z} vis=${vis} setVis=${setVis} />
    <ul class="resume"><li><span>Route</span><b>${metres(o.route)}</b></li><li><span>Eau douce</span><b>${metres(o.douce)}</b></li>${li('Recycleur', o.recycleur)}${li('Monument', o.grand)}${li('Zone sûre', o.sur)}</ul></aside>`;
}

// Une base de l'atelier posée sur ce marqueur, tournée et comparée au terrain.
// plan : la base posée, à moi ou reçue de l'escouade (dans ce cas o.b est son code).
export function PlanPose({ o, plan: b, alt, trois, set, voir }) {
  const { bases } = useEtat(), recu = o.equipe && !!o.b, a = b && emprise(b) && alt && assise(b, alt, o.x, o.z, (o.r || 0) * Math.PI / 180), h = a && a.haut - a.bas;
  return html`<${Champ} label="Ma base en 3D"><select value=${b || recu ? o.b : ''} onChange=${e => e.target.value !== o.b && set({ b: e.target.value || undefined })}><option value="" selected=${!b && !recu}>Aucun</option>${recu && html`<option value=${o.b} selected>${b ? b.nom : 'Plan reçu'}</option>`}${bases.map(x => html`<option value=${x.id} key=${x.id} selected=${x.id === o.b}>${x.nom}</option>`)}</select><//>
    ${b && html`<${Champ} label=${`Orientation : ${o.r || 0}°`}><input type="range" min="0" max="345" step="15" value=${o.r || 0} onInput=${e => set({ r: +e.target.value })} /><//>
      ${a && html`<ul class="resume"><li><span>Dénivelé sous la base</span><b class=${h > 2.5 ? 'att' : ''}>${nb(h, 1)} m${h < .8 ? ', presque plat' : h > 2.5 ? ', trop en pente' : ''}</b></li></ul>`}
      <div class="actions-fiche">${trois && html`<${Btn} k="s" i="oeil" onClick=${voir}>Voir de près<//>`}<${Lien} k="s" i="atelier" href=${recu ? `#/atelier/lien?b=${o.b}` : `#/atelier/${b.id}`}>${recu ? 'Copier dans mes bases' : 'Modifier'}<//></div>`}`;
}
