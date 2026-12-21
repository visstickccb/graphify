import { html, useEffect, useMemo, useRef, useState, Icone, Objet, Page, Bloc, Btn, Lien, Tag, Choix, Quantites, Favori, Vide, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { maj, taux, useEtat, vu } from '../etat.js';
import { decomposer, entretien, melange, plafond } from '../calculs.js';
import { chemin, pieces } from '../plan.js';
import { creerVue } from '../plan3d.js';
import { ajouterAuFarm, coutPlan, lignesEntretien } from '../suivi.js';

const TAGS = ['Solo', 'Duo', 'Trio', '4 à 8 joueurs', 'Compact', 'Économique', 'Anti-offline', 'Raid', 'Défense', 'Bunker'];
const joueurs = b => `${b.joueurs[0]} à ${b.joueurs[1]} joueurs`;
const hauteur = b => Math.max(...pieces(b).filter(p => p.t !== 'sol').map(p => p.niv));

/* Prix en soufre pour casser une pièce du plan, avec les données de raid de l'appli. */
const structure = id => D.structures.find(x => x.id === id || x.objet === id);
function cheminsRaid(b) {
  const soufre = Object.fromEntries(D.explosifs.map(x => [x.id, decomposer(D.objets, { [x.id]: 1 }).base.sulfur || Infinity])), memo = {};
  const prix = id => memo[id] ??= (structure(id) && melange(structure(id), D.explosifs.map(x => x.id), x => soufre[x])?.cout) ?? Infinity;
  return { tout: chemin(b, prix), portes: chemin(b, id => structure(id)?.objet ? prix(id) : Infinity) };
}
const nomPiece = id => (structure(id)?.nom || nomObjet(id)).toLowerCase();

let atelier;
const vignettes = {};
function vignette(b) {
  if (vignettes[b.id]) return vignettes[b.id];
  atelier ??= creerVue(document.createElement('canvas'), { photo: [640, 420] }) || false;
  if (!atelier) return null;
  atelier.charger(b); Object.assign(atelier.v, { niv: hauteur(b), tour: .6, haut: .68 }); atelier.dessiner();
  return vignettes[b.id] = atelier.canvas.toDataURL('image/webp', .9);
}

export default function Builds({ id }) { return id ? html`<${Fiche} key=${id} id=${id} />` : html`<${Liste} />`; }

let filtre = '';
function Liste() {
  const e = useEtat(), [f, setF] = useState(filtre), l = D.builds.filter(b => !f || (f === 'favoris' ? e.favoris.builds.includes(b.id) : b.tags.includes(f)));
  useEffect(() => { filtre = f; }, [f]);
  return html`<${Page} titre="Builds" texte="Des plans à suivre étape par étape, en 3D. Le coût, l'entretien et le prix du raid sont recalculés avec les données du jeu." source="builds">
    <div class="puces filtres" role="group" aria-label="Filtrer">${[['', 'Tous'], ['favoris', 'Enregistrés'], ...TAGS.map(t => [t, t])].map(([k, t]) => html`<button type="button" aria-pressed=${f === k} onClick=${() => setF(k)}>${t}</button>`)}</div>
    ${l.length ? html`<div class="plans">${l.map(b => html`<${Vignette} key=${b.id} b=${b} />`)}</div>` : html`<${Vide} i="etoile" titre="Aucun build enregistré">Touche l'étoile sur un plan pour le retrouver ici et sur ton accueil.<//>`}<//>`;
}
function Vignette({ b }) {
  const c = coutPlan(b.compte), img = useMemo(() => vignette(b), [b.id]);
  return html`<a class="plan-carte" href=${`#/builds/${b.id}`}><div class="vue">${img ? html`<img src=${img} alt="" width="640" height="420" />` : html`<${Icone} n="builds" t="48" />`}<${Favori} type="builds" id=${b.id} /></div>
    <h2>${b.nom}</h2><p>${b.resume}</p><div class="rangee petit"><span class="rangee" style="gap:6px"><${Icone} n="joueurs" t="17" />${joueurs(b)}</span>${['stones', 'metal.fragments', 'metal.refined'].filter(k => c[k]).slice(0, 2).map(k => html`<span class="rangee" style="gap:6px"><${Objet} id=${k} t="20" />${nb(c[k])}</span>`)}</div></a>`;
}

function Fiche({ id }) {
  useEtat();
  const b = D.builds.find(x => x.id === id), [etape, setEtape] = useState(b ? b.etapes.length - 1 : 0), [guide, setGuide] = useState(false);
  useEffect(() => { if (b) { vu('build', id); document.title = `${b.nom} · Rust Companion`; } }, [id]);
  const infos = useMemo(() => b && ({ cout: coutPlan(b.compte), ...cheminsRaid(b) }), [id]);
  if (!b) return html`<${Page} titre="Plan introuvable"><${Lien} href="#/builds">Retour aux builds<//><//>`;
  const { tout, portes, cout } = infos, upk = entretien(lignesEntretien(b.compte), { joueurs: b.joueurs[1], echelle: taux().entretien });
  const aller = i => { setEtape(i); setGuide(true); };
  const compter = c => Object.entries(c.casse.reduce((r, p) => (r[p] = (r[p] || 0) + 1, r), {})).map(([p, n]) => `${n} × ${nomPiece(p)}`).join(', ');
  const versRaid = c => { maj(x => { x.raid.chemin = []; for (const p of c.casse) { const s = structure(p), l = x.raid.chemin.find(y => y.id === s.id); l ? l.n++ : x.raid.chemin.push({ id: s.id, n: 1 }); } }); location.hash = '#/raid'; };
  const versEntretien = () => { maj(x => { x.base.plan = { ...b.compte }; x.base.joueurs = b.joueurs[1]; }); location.hash = '#/entretien'; };
  const arrondi = t => Object.fromEntries(Object.entries(t).map(([k, q]) => [k, plafond(q)]));
  return html`<div class="page fiche"><a class="retour" href="#/builds"><${Icone} n="chevron" t="18" />Builds</a>
    <header class="tete"><div><div class="rangee"><h1>${b.nom}</h1><${Favori} type="builds" id=${b.id} /></div><p>${b.texte}</p><div class="rangee" style="margin-top:12px"><${Tag} k="vif">${joueurs(b)}<//>${b.tags.map(t => html`<${Tag}>${t}<//>`)}</div></div></header>
    <div class="atelier"><${Vue3D} b=${b} etape=${etape} guide=${guide} /><div class="suivi-etapes"><div class="rangee ecart"><h2>Étape ${etape + 1} sur ${b.etapes.length}</h2><div class="rangee" style="gap:6px"><${Btn} k="i tourne" i="chevron" aria-label="Étape précédente" disabled=${!etape} onClick=${() => aller(etape - 1)} /><${Btn} k="i" i="chevron" aria-label="Étape suivante" disabled=${etape === b.etapes.length - 1} onClick=${() => aller(etape + 1)} /></div></div>
      <ol>${b.etapes.map((x, i) => html`<li key=${i} class=${i === etape ? 'ici' : i < etape ? 'faite' : ''}><button type="button" aria-current=${i === etape ? 'step' : null} onClick=${() => aller(i)}><i>${i + 1}</i><span><b>${x.t}</b>${i === etape && html`<small>${x.d}</small>`}</span></button></li>`)}</ol></div></div>
    <div class="deux"><div>
      <${Bloc} titre="Ce qu'il faut réunir" actions=${html`<${Btn} k="s" i="farm" onClick=${() => ajouterAuFarm(cout)}>Ajouter au farm<//>`}><${Quantites} tas=${arrondi(cout)} /><p class="petit doux" style="margin-top:10px">Pose en paille comprise. Portes, armoire et mobilier au prix de fabrication, sans les serrures.</p><//>
      <div class="grille2 serree"><${Bloc} titre="Points forts"><ul class="puce plus">${b.forces.map(t => html`<li>${t}</li>`)}</ul><//><${Bloc} titre="Points faibles"><ul class="puce moins">${b.faiblesses.map(t => html`<li>${t}</li>`)}</ul><//></div>
      <${Bloc} titre="Pour aller plus loin"><ul class="puce">${b.ameliorations.map(t => html`<li>${t}</li>`)}</ul><//>
      <${Bloc}><details><summary>Liste des pièces</summary><table class="tab"><tbody>${Object.entries(b.compte).map(([k, n]) => { const [i, m] = k.split(':'), x = D.jeu.blocs.find(y => y.id === i); return html`<tr key=${k}><td>${m ? `${x?.nom || i}, ${D.jeu.materiaux.find(y => y.id === m).nom.toLowerCase()}` : html`<a class="qte" href=${`#/wiki/${i}`}><${Objet} id=${i} t="26" /><span>${nomObjet(i)}</span></a>`}</td><td class="d"><b>${n}</b></td></tr>`; })}</tbody></table></details><//>
    </div><div class="colle"><div class="boite pile">
      <h3>Un raid jusqu'à l'armoire coûte</h3>${tout && Number.isFinite(tout.cout) ? html`<div><div class="gros">${nb(tout.cout)}<small>soufre</small></div><p class="petit doux">Au plus court : ${compter(tout)}.</p></div>
        ${portes && Number.isFinite(portes.cout) ? html`<p class="petit">Par les portes : <b>${nb(portes.cout)}</b> de soufre, ${portes.casse.length} à casser.</p>` : html`<p class="petit bien">Aucune porte ne mène à l'armoire.</p>`}<${Btn} k="s" i="raid" onClick=${() => versRaid(tout)}>Voir le détail<//>` : html`<p class="doux">Données de raid indisponibles.</p>`}
      <hr /><h3>Entretien par jour</h3><${Quantites} tas=${arrondi(upk.jour)} /><p class="petit doux">Pour ${b.joueurs[1]} joueurs autorisés.</p><${Btn} k="s" i="entretien" onClick=${versEntretien}>Ajuster dans l'entretien<//>
    </div></div></div><p class="petit doux">Plan dessiné pour l'appli. Essaie-le sur un serveur de construction avant ton wipe : un terrain en pente peut décaler certaines pièces.</p></div>`;
}

function Vue3D({ b, etape, guide }) {
  const c = useRef(), vue = useRef(), haut = hauteur(b), [niv, setNiv] = useState(99), [ko, setKo] = useState(false);
  const borne = v => { v.zoom = Math.min(4, Math.max(.6, v.zoom)); v.haut = Math.min(1.5, Math.max(.05, v.haut)); vue.current.demander(); };
  useEffect(() => {
    const el = c.current, v = vue.current = creerVue(el);
    if (!v) return setKo(true);
    v.charger(b); v.demander();
    const o = new ResizeObserver(v.demander), doigts = new Map(); let ecart = 0;
    o.observe(el);
    const ecoute = {
      pointerdown: e => { el.setPointerCapture(e.pointerId); doigts.set(e.pointerId, [e.clientX, e.clientY]); ecart = 0; },
      pointermove: e => {
        const p = doigts.get(e.pointerId); if (!p) return;
        doigts.set(e.pointerId, [e.clientX, e.clientY]);
        if (doigts.size > 1) { const [x, y] = [...doigts.values()], d = Math.hypot(x[0] - y[0], x[1] - y[1]); if (ecart) v.v.zoom *= d / ecart; ecart = d; }
        else { v.v.tour -= (e.clientX - p[0]) * .008; v.v.haut += (e.clientY - p[1]) * .006; }
        borne(v.v);
      },
      pointerup: e => { doigts.delete(e.pointerId); ecart = 0; }, pointercancel: e => { doigts.delete(e.pointerId); ecart = 0; },
      // La molette ne zoome que si la vue est active, sinon elle fait défiler la page.
      wheel: e => { if (!e.ctrlKey && document.activeElement !== el) return; e.preventDefault(); v.v.zoom *= Math.exp(-e.deltaY * .0012); borne(v.v); },
      keydown: e => { const d = { ArrowLeft: ['tour', .12], ArrowRight: ['tour', -.12], ArrowUp: ['haut', .08], ArrowDown: ['haut', -.08] }[e.key]; if (!d) return; e.preventDefault(); v.v[d[0]] += d[1]; borne(v.v); },
    };
    for (const [k, f] of Object.entries(ecoute)) el.addEventListener(k, f, { passive: false });
    return () => { o.disconnect(); v.detruire(); };
  }, [b.id]);
  useEffect(() => { const v = vue.current; if (v) { Object.assign(v.v, { etape, niv, seul: guide ? 1 : 0 }); v.demander(); } }, [etape, niv, guide]);
  const zoom = k => { vue.current.v.zoom *= k; borne(vue.current.v); };
  if (ko) return html`<div class="vue3d"><${Vide} i="builds" titre="La 3D n'est pas disponible">Ton navigateur bloque WebGL. Les étapes à côté restent complètes.<//></div>`;
  return html`<div class="vue3d"><canvas ref=${c} tabindex="0" role="img" aria-label=${`Plan en 3D : ${b.nom}. Flèches pour tourner.`}></canvas>
    <div class="niveaux"><${Choix} label="Étage visible" v=${niv} set=${setNiv} options=${[[99, 'Tout'], ...[...Array(haut + 1)].map((_, i) => [i, i ? `Étage ${i}` : 'Bas'])]} /></div>
    <div class="zoom"><button type="button" aria-label="Zoomer" onClick=${() => zoom(1.25)}><${Icone} n="plus" /></button><button type="button" aria-label="Dézoomer" onClick=${() => zoom(.8)}><${Icone} n="moins" /></button></div></div>`;
}
